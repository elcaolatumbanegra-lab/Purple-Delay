#include "PluginProcessor.h"
#include "PluginEditor.h"

PurpleDelayProcessor::PurpleDelayProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PURPLE_DELAY_STATE", PD::createLayout()),
      presets (apvts)
{
    pTime     = apvts.getRawParameterValue (PD::ID::time);
    pMix      = apvts.getRawParameterValue (PD::ID::mix);
    pFeedback = apvts.getRawParameterValue (PD::ID::feedback);
    pSync     = apvts.getRawParameterValue (PD::ID::sync);
    pDivision = apvts.getRawParameterValue (PD::ID::division);
    pMode     = apvts.getRawParameterValue (PD::ID::mode);
    pLowCut   = apvts.getRawParameterValue (PD::ID::lowCut);
    pHighCut  = apvts.getRawParameterValue (PD::ID::highCut);
    pDucking  = apvts.getRawParameterValue (PD::ID::ducking);
}

bool PurpleDelayProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto& out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return layouts.getMainInputChannelSet() == out;
}

void PurpleDelayProcessor::updateEngine (double bpm)
{
    float ms = pTime->load();
    if (pSync->load() > 0.5f)
    {
        ms = (float) (PD::divisionBeats ((int) pDivision->load()) * 60000.0 / bpm);
        while (ms > DelayEngine::maxDelayMs) ms *= 0.5f;   // mantiene la división dentro de 2 s
        ms = juce::jmax (1.0f, ms);
    }

    engine.setDelayMs (ms);
    engine.setMix (pMix->load());
    engine.setFeedback (pFeedback->load());
    engine.setDucking (pDucking->load());
    engine.setLowCut (pLowCut->load());
    engine.setHighCut (pHighCut->load());
    engine.setMode ((DelayEngine::Mode) juce::jlimit (0, 2, (int) pMode->load()));

    currentDelayMs.store (ms);
    currentBpm.store ((float) bpm);

    // Cola estimada (hasta -60 dB) para que el DAW no corte las repeticiones
    const float fb = juce::jlimit (0.0f, 0.95f, pFeedback->load() * 0.01f);
    const float repeats = fb < 0.01f ? 1.0f : 1.0f + 6.9f / -std::log (fb);
    tailSeconds.store (juce::jmin (30.0f, ms * 0.001f * repeats));
}

void PurpleDelayProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    engine.prepare (sampleRate, samplesPerBlock);
    updateEngine (lastBpm);
    engine.snapToTargets();
}

void PurpleDelayProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int numSamples = buffer.getNumSamples();
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, numSamples);

    if (auto* ph = getPlayHead())
        if (auto pos = ph->getPosition())
            if (auto bpm = pos->getBpm())
                if (*bpm > 20.0 && *bpm < 999.0)
                    lastBpm = *bpm;

    updateEngine (lastBpm);
    engine.process (buffer);

    float peak = 0.0f;
    for (int ch = 0; ch < juce::jmin (2, buffer.getNumChannels()); ++ch)
        peak = juce::jmax (peak, buffer.getMagnitude (ch, 0, numSamples));

    float cur = meterLevel.load();
    while (peak > cur && ! meterLevel.compare_exchange_weak (cur, peak)) {}
}

juce::AudioProcessorEditor* PurpleDelayProcessor::createEditor() { return new PurpleDelayEditor (*this); }

void PurpleDelayProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    if (auto xml = apvts.copyState().createXml())
        copyXmlToBinary (*xml, destData);
}

void PurpleDelayProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary (data, sizeInBytes))
        if (xml->hasTagName (apvts.state.getType()))
            apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter() { return new PurpleDelayProcessor(); }
