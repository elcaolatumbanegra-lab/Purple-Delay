#pragma once
#include <JuceHeader.h>

// Definición central de todos los parámetros automatizables de Purple Delay.
namespace PD
{
namespace ID
{
    inline constexpr const char* time     = "time";
    inline constexpr const char* mix      = "mix";
    inline constexpr const char* feedback = "feedback";
    inline constexpr const char* sync     = "sync";
    inline constexpr const char* division = "division";
    inline constexpr const char* mode     = "mode";
    inline constexpr const char* lowCut   = "lowcut";
    inline constexpr const char* highCut  = "highcut";
    inline constexpr const char* ducking  = "ducking";
}

inline juce::StringArray divisionNames()
{
    return { "1/1",  "1/1 punt.",  "1/1 trip.",
             "1/2",  "1/2 punt.",  "1/2 trip.",
             "1/4",  "1/4 punt.",  "1/4 trip.",
             "1/8",  "1/8 punt.",  "1/8 trip.",
             "1/16", "1/16 punt.", "1/16 trip." };
}

inline juce::StringArray modeNames() { return { "Stereo", "Mono", "Ping Pong" }; }

// Duración de la división en negras (beats). Orden: normal, con puntillo, tresillo.
inline float divisionBeats (int index)
{
    static constexpr float base[] = { 4.0f, 2.0f, 1.0f, 0.5f, 0.25f };
    const int b = juce::jlimit (0, 4, index / 3);
    switch (index % 3)
    {
        case 1:  return base[b] * 1.5f;
        case 2:  return base[b] * (2.0f / 3.0f);
        default: return base[b];
    }
}

inline juce::AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout layout;

    auto pct = [] (float v, int) { return String (roundToInt (v)) + " %"; };
    auto pctParse = [] (const String& t) { return t.getFloatValue(); };

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ID::time, 1 }, "Time",
        NormalisableRange<float> (1.0f, 2000.0f, 0.1f, 0.4f), 350.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return String (v, 1) + " ms"; })
            .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue(); })));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ID::mix, 1 }, "Mix",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 30.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (pct).withValueFromStringFunction (pctParse)));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ID::feedback, 1 }, "Feedback",
        NormalisableRange<float> (0.0f, 95.0f, 1.0f), 35.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (pct).withValueFromStringFunction (pctParse)));

    layout.add (std::make_unique<AudioParameterBool> (ParameterID { ID::sync, 1 }, "Sync", false));

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ID::division, 1 }, "Division", divisionNames(), 6));   // 1/4

    layout.add (std::make_unique<AudioParameterChoice> (
        ParameterID { ID::mode, 1 }, "Mode", modeNames(), 0));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ID::lowCut, 1 }, "Low Cut",
        NormalisableRange<float> (20.0f, 1000.0f, 1.0f, 0.4f), 80.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int) { return String (roundToInt (v)) + " Hz"; })
            .withValueFromStringFunction ([] (const String& t) { return t.getFloatValue(); })));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ID::highCut, 1 }, "High Cut",
        NormalisableRange<float> (1000.0f, 20000.0f, 1.0f, 0.4f), 12000.0f,
        AudioParameterFloatAttributes()
            .withStringFromValueFunction ([] (float v, int)
                { return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (roundToInt (v)) + " Hz"; })
            .withValueFromStringFunction ([] (const String& t)
                { return t.containsIgnoreCase ("k") ? t.getFloatValue() * 1000.0f : t.getFloatValue(); })));

    layout.add (std::make_unique<AudioParameterFloat> (
        ParameterID { ID::ducking, 1 }, "Ducking",
        NormalisableRange<float> (0.0f, 100.0f, 1.0f), 0.0f,
        AudioParameterFloatAttributes().withStringFromValueFunction (pct).withValueFromStringFunction (pctParse)));

    return layout;
}
} // namespace PD
