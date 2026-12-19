#pragma once
#include <JuceHeader.h>
#include <array>
#include "PluginProcessor.h"
#include "PurpleLookAndFeel.h"

class PurpleDelayEditor : public juce::AudioProcessorEditor, private juce::Timer
{
public:
    explicit PurpleDelayEditor (PurpleDelayProcessor&);
    ~PurpleDelayEditor() override;

    void paint (juce::Graphics&) override;
    void resized() override;

private:
    using SliderAtt = juce::AudioProcessorValueTreeState::SliderAttachment;
    using ComboAtt  = juce::AudioProcessorValueTreeState::ComboBoxAttachment;
    using ButtonAtt = juce::AudioProcessorValueTreeState::ButtonAttachment;

    void timerCallback() override;
    void refreshPresetList();
    void selectPresetByName (const juce::String& name);
    void savePresetDialog();
    void drawPanel (juce::Graphics&, juce::Rectangle<int>, const juce::String& title);
    float scale() const { return (float) getWidth() / 780.0f; }
    int S (float v) const { return juce::roundToInt (v * scale()); }

    PurpleDelayProcessor& proc;
    PurpleLookAndFeel lnf;

    juce::Slider timeKnob, mixKnob, fbKnob, lowCutKnob, highCutKnob, duckKnob;
    juce::ToggleButton syncButton { "SYNC" };
    juce::ComboBox divisionBox, modeBox, presetBox;
    juce::TextButton prevButton { "<" }, nextButton { ">" }, saveButton { "SAVE" };

    std::unique_ptr<SliderAtt> timeAtt, mixAtt, fbAtt, lowAtt, highAtt, duckAtt;
    std::unique_ptr<ComboAtt> divAtt, modeAtt;
    std::unique_ptr<ButtonAtt> syncAtt;

    juce::Image background;
    juce::Rectangle<int> titleArea, brandArea, barsArea, panelTime, panelMix, panelFb,
        miniLow, miniHigh, miniDuck, timeInfoArea;

    std::array<float, 24> bars {};
    juce::String infoText;
    bool lastSync = false;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PurpleDelayEditor)
};
