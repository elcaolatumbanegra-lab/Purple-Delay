#pragma once
#include <JuceHeader.h>
#include <cmath>
#include <vector>

// ---------------------------------------------------------------------------
// Línea de retardo circular con interpolación Hermite (4 puntos).
// Sin asignaciones de memoria en el hilo de audio.
// ---------------------------------------------------------------------------
class DelayLine
{
public:
    void prepare (int maxDelaySamples)
    {
        const int size = juce::nextPowerOfTwo (maxDelaySamples + 8);
        buffer.assign ((size_t) size, 0.0f);
        mask = size - 1;
        writePos = 0;
    }

    void clear() { std::fill (buffer.begin(), buffer.end(), 0.0f); writePos = 0; }

    inline void push (float x) noexcept
    {
        buffer[(size_t) writePos] = x;
        writePos = (writePos + 1) & mask;
    }

    // delay en muestras (>= 2). Se llama ANTES de push() en cada muestra.
    inline float read (float delay) const noexcept
    {
        const int   i    = (int) delay;
        const float frac = delay - (float) i;
        const float t    = 1.0f - frac;

        const float ym1 = at (i + 2);
        const float y0  = at (i + 1);
        const float y1  = at (i);
        const float y2  = at (i - 1);

        const float c1 = 0.5f * (y1 - ym1);
        const float c2 = ym1 - 2.5f * y0 + 2.0f * y1 - 0.5f * y2;
        const float c3 = 0.5f * (y2 - ym1) + 1.5f * (y0 - y1);
        return ((c3 * t + c2) * t + c1) * t + y0;
    }

private:
    inline float at (int k) const noexcept { return buffer[(size_t) ((writePos - k) & mask)]; }

    std::vector<float> buffer;
    int mask = 0;
    int writePos = 0;
};

// ---------------------------------------------------------------------------
// Motor de delay: Stereo / Mono / Ping Pong, filtros en la rama de feedback,
// ducking, mezcla y suavizado de todos los parámetros.
// ---------------------------------------------------------------------------
class DelayEngine
{
public:
    enum class Mode { Stereo = 0, Mono = 1, PingPong = 2 };
    static constexpr float maxDelayMs = 2000.0f;

    void prepare (double sampleRate, int maxBlockSize)
    {
        sr = sampleRate;
        maxDelaySamples = (float) std::ceil (maxDelayMs * 0.001 * sr);
        for (auto& l : lines)
            l.prepare ((int) maxDelaySamples + 8);

        juce::dsp::ProcessSpec spec { sr, (juce::uint32) juce::jmax (1, maxBlockSize), 2 };
        highPass.prepare (spec);
        lowPass.prepare (spec);
        highPass.setType (juce::dsp::StateVariableTPTFilterType::highpass);
        lowPass.setType  (juce::dsp::StateVariableTPTFilterType::lowpass);

        delaySmoothed.reset (sr, 0.12);   // glide estilo cinta: sin clics al mover TIME
        mixSmoothed.reset (sr, 0.03);
        feedbackSmoothed.reset (sr, 0.03);
        duckSmoothed.reset (sr, 0.03);
        lowCutSmoothed.reset (sr, 0.03);
        highCutSmoothed.reset (sr, 0.03);
        modeFade.reset (sr, 0.015);

        attackCoeff  = 1.0f - std::exp (-1.0f / (0.005f * (float) sr));
        releaseCoeff = 1.0f - std::exp (-1.0f / (0.200f * (float) sr));
        reset();
    }

    void reset()
    {
        for (auto& l : lines) l.clear();
        highPass.reset();
        lowPass.reset();
        env = 0.0f;
        lastLowCut = lastHighCut = -1.0f;
        modeFade.setCurrentAndTargetValue (1.0f);
        activeMode = requestedMode;
    }

    void setDelayMs (float ms)       { delaySmoothed.setTargetValue (juce::jlimit (2.0f, maxDelaySamples, ms * 0.001f * (float) sr)); }
    void setMix (float percent)      { mixSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, percent * 0.01f)); }
    void setFeedback (float percent) { feedbackSmoothed.setTargetValue (juce::jlimit (0.0f, 0.95f, percent * 0.01f)); }
    void setDucking (float percent)  { duckSmoothed.setTargetValue (juce::jlimit (0.0f, 1.0f, percent * 0.01f)); }
    void setLowCut (float hz)        { lowCutSmoothed.setTargetValue (hz); }
    void setHighCut (float hz)       { highCutSmoothed.setTargetValue (hz); }
    void setMode (Mode m)            { requestedMode = m; }

    // Salta los suavizados al valor objetivo (primer arranque / prepareToPlay).
    void snapToTargets()
    {
        delaySmoothed.setCurrentAndTargetValue (delaySmoothed.getTargetValue());
        mixSmoothed.setCurrentAndTargetValue (mixSmoothed.getTargetValue());
        feedbackSmoothed.setCurrentAndTargetValue (feedbackSmoothed.getTargetValue());
        duckSmoothed.setCurrentAndTargetValue (duckSmoothed.getTargetValue());
        lowCutSmoothed.setCurrentAndTargetValue (lowCutSmoothed.getTargetValue());
        highCutSmoothed.setCurrentAndTargetValue (highCutSmoothed.getTargetValue());
        activeMode = requestedMode;
    }

    void process (juce::AudioBuffer<float>& buffer)
    {
        const int numSamples = buffer.getNumSamples();
        if (buffer.getNumChannels() < 1 || numSamples < 1)
            return;

        float* L = buffer.getWritePointer (0);
        float* R = buffer.getNumChannels() > 1 ? buffer.getWritePointer (1) : nullptr;
        const float nyquistLimit = 0.49f * (float) sr;

        for (int i = 0; i < numSamples; ++i)
        {
            const float d    = juce::jlimit (2.0f, maxDelaySamples, delaySmoothed.getNextValue());
            const float mix  = mixSmoothed.getNextValue();
            const float fb   = feedbackSmoothed.getNextValue();
            const float duck = duckSmoothed.getNextValue();
            const float lc   = lowCutSmoothed.getNextValue();
            const float hc   = highCutSmoothed.getNextValue();

            if ((i & 7) == 0)
            {
                if (lc != lastLowCut)  { highPass.setCutoffFrequency (juce::jlimit (10.0f, nyquistLimit, lc)); lastLowCut = lc; }
                if (hc != lastHighCut) { lowPass.setCutoffFrequency  (juce::jlimit (10.0f, nyquistLimit, hc)); lastHighCut = hc; }
            }

            // Cambio de modo sin clics: fundido corto de la señal procesada
            if (requestedMode != activeMode)
            {
                modeFade.setTargetValue (0.0f);
                if (! modeFade.isSmoothing() && modeFade.getCurrentValue() <= 0.0001f)
                {
                    activeMode = requestedMode;
                    modeFade.setTargetValue (1.0f);
                }
            }
            const float modeGain = modeFade.getNextValue();

            const float inL = L[i];
            const float inR = R != nullptr ? R[i] : inL;
            const float inMono = R != nullptr ? 0.5f * (inL + inR) : inL;

            // Seguidor de envolvente para el ducking (señal original)
            const float lvl = juce::jmax (std::abs (inL), std::abs (inR));
            env += (lvl > env ? attackCoeff : releaseCoeff) * (lvl - env);
            float t = juce::jlimit (0.0f, 1.0f, (env - 0.02f) / (0.25f - 0.02f));
            t = t * t * (3.0f - 2.0f * t);
            const float duckGain = 1.0f - duck * t;

            // Lectura + filtros de las repeticiones
            float fL = lines[0].read (d);
            fL = lowPass.processSample (0, highPass.processSample (0, fL));
            float fR = 0.0f;
            if (R != nullptr)
            {
                fR = lines[1].read (d);
                fR = lowPass.processSample (1, highPass.processSample (1, fR));
            }

            float wL, wR, wetL, wetR;
            if (R == nullptr || activeMode == Mode::Mono)
            {
                wL = wR = inMono + fb * softClip (fL);
                wetL = wetR = fL;
            }
            else if (activeMode == Mode::Stereo)
            {
                wL = inL + fb * softClip (fL);
                wR = inR + fb * softClip (fR);
                wetL = fL;
                wetR = fR;
            }
            else // Ping Pong: L -> R -> L ...
            {
                wL = inMono + fb * softClip (fR);
                wR = fb * softClip (fL);
                wetL = fL;
                wetR = fR;
            }

            lines[0].push (sanitize (wL));
            lines[1].push (sanitize (wR));

            const float wetGain = mix * duckGain * modeGain;
            const float dryGain = 1.0f - mix;
            L[i] = inL * dryGain + wetL * wetGain;
            if (R != nullptr)
                R[i] = inR * dryGain + wetR * wetGain;
        }
    }

private:
    // Saturación suave solo por encima de -2 dBFS: mantiene el feedback estable.
    static inline float softClip (float x) noexcept
    {
        const float a = std::abs (x);
        if (a <= 0.8f) return x;
        return std::copysign (0.8f + 0.2f * std::tanh ((a - 0.8f) * 5.0f), x);
    }

    static inline float sanitize (float x) noexcept
    {
        if (! std::isfinite (x) || std::abs (x) < 1.0e-10f) return 0.0f;
        return x;
    }

    double sr = 44100.0;
    float maxDelaySamples = 88200.0f;
    DelayLine lines[2];
    juce::dsp::StateVariableTPTFilter<float> highPass, lowPass;

    juce::SmoothedValue<float, juce::ValueSmoothingTypes::Linear> delaySmoothed { 15000.0f },
        mixSmoothed { 0.3f }, feedbackSmoothed { 0.35f }, duckSmoothed { 0.0f },
        lowCutSmoothed { 80.0f }, highCutSmoothed { 12000.0f }, modeFade { 1.0f };

    Mode activeMode = Mode::Stereo, requestedMode = Mode::Stereo;
    float env = 0.0f, attackCoeff = 0.01f, releaseCoeff = 0.0005f;
    float lastLowCut = -1.0f, lastHighCut = -1.0f;
};
