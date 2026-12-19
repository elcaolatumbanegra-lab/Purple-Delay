#pragma once
#include <JuceHeader.h>
#include "Parameters.h"
#include "PresetManager.h"
#include "DSP/DelayEngine.h"

class PurpleDelayProcessor : public juce::AudioProcessor
{
public:
    PurpleDelayProcessor();
    ~PurpleDelayProcessor() override = default;

    void prepareToPlay (double sampleRate, int samplesPerBlock) override;
    void releaseResources() override {}
    bool isBusesLayoutSupported (const BusesLayout& layouts) const override;
    void processBlock (juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    const juce::String getName() const override { return "Purple Delay"; }
    bool acceptsMidi() const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return (double) tailSeconds.load(); }

    int getNumPrograms() override { return PresetManager::getNumFactory(); }
    int getCurrentProgram() override { return juce::jmax (0, presets.getCurrentFactoryIndex()); }
    void setCurrentProgram (int index) override { presets.applyFactory (index); }
    const juce::String getProgramName (int index) override
    {
        if (index >= 0 && index < PresetManager::getNumFactory()) return PresetManager::factory()[(size_t) index].name;
        return {};
    }
    void changeProgramName (int, const juce::String&) override {}

    void getStateInformation (juce::MemoryBlock& destData) override;
    void setStateInformation (const void* data, int sizeInBytes) override;

    juce::AudioProcessorValueTreeState apvts;
    PresetManager presets;

    // Datos para la interfaz (lectura desde el hilo de mensajes)
    std::atomic<float> meterLevel { 0.0f };
    std::atomic<float> currentDelayMs { 350.0f };
    std::atomic<float> currentBpm { 120.0f };

private:
    void updateEngine (double bpm);

    DelayEngine engine;
    std::atomic<float>* pTime = nullptr;
    std::atomic<float>* pMix = nullptr;
    std::atomic<float>* pFeedback = nullptr;
    std::atomic<float>* pSync = nullptr;
    std::atomic<float>* pDivision = nullptr;
    std::atomic<float>* pMode = nullptr;
    std::atomic<float>* pLowCut = nullptr;
    std::atomic<float>* pHighCut = nullptr;
    std::atomic<float>* pDucking = nullptr;

    double lastBpm = 120.0;
    std::atomic<float> tailSeconds { 2.0f };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PurpleDelayProcessor)
};
