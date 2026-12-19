#pragma once
#include <JuceHeader.h>
#include <array>
#include "Parameters.h"

struct FactoryPreset
{
    const char* name;
    float time, mix, feedback;
    bool  sync;
    int   division;   // índice en divisionNames()
    int   mode;       // 0 Stereo, 1 Mono, 2 Ping Pong
    float lowCut, highCut, ducking;
};

class PresetManager
{
public:
    explicit PresetManager (juce::AudioProcessorValueTreeState& s) : apvts (s)
    {
        userDir = juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                      .getChildFile ("Flakito Gil Prod").getChildFile ("Purple Delay").getChildFile ("Presets");
    }

    // time, mix, fb, sync, div, mode, lowcut, highcut, ducking
    static const std::array<FactoryPreset, 8>& factory()
    {
        static const std::array<FactoryPreset, 8> presets { {
            { "Clean Delay",   350.0f, 30.0f, 35.0f, false,  6, 0, 100.0f, 12000.0f,  0.0f },
            { "Vocal Delay",   300.0f, 25.0f, 30.0f, true,   9, 0, 250.0f,  6500.0f, 60.0f },
            { "Rap Slap",      110.0f, 22.0f,  8.0f, false,  9, 1, 200.0f,  7000.0f, 20.0f },
            { "Stereo Wide",   300.0f, 28.0f, 30.0f, true,  13, 2, 150.0f, 10000.0f, 15.0f },
            { "Ping Pong",     400.0f, 35.0f, 50.0f, true,  10, 2, 120.0f,  9000.0f,  0.0f },
            { "Long Echo",    1200.0f, 35.0f, 60.0f, false,  3, 0, 150.0f,  5000.0f, 30.0f },
            { "Dembow Delay",  300.0f, 28.0f, 35.0f, true,  10, 0, 200.0f,  8000.0f, 40.0f },
            { "Bachata Space", 450.0f, 30.0f, 45.0f, true,   7, 0, 180.0f,  6000.0f, 35.0f },
        } };
        return presets;
    }

    static int getNumFactory() { return (int) factory().size(); }

    void applyFactory (int index)
    {
        if (index < 0 || index >= getNumFactory()) return;
        const auto& p = factory()[(size_t) index];
        setParam (PD::ID::time, p.time);
        setParam (PD::ID::mix, p.mix);
        setParam (PD::ID::feedback, p.feedback);
        setParam (PD::ID::sync, p.sync ? 1.0f : 0.0f);
        setParam (PD::ID::division, (float) p.division);
        setParam (PD::ID::mode, (float) p.mode);
        setParam (PD::ID::lowCut, p.lowCut);
        setParam (PD::ID::highCut, p.highCut);
        setParam (PD::ID::ducking, p.ducking);
        currentFactory = index;
        setCurrentName (p.name);
    }

    juce::StringArray getUserPresetNames() const
    {
        juce::StringArray names;
        auto files = userDir.findChildFiles (juce::File::findFiles, false, "*.xml");
        files.sort();
        for (auto& f : files) names.add (f.getFileNameWithoutExtension());
        return names;
    }

    bool saveUser (const juce::String& rawName)
    {
        const auto name = rawName.trim();
        if (name.isEmpty() || ! userDir.createDirectory().wasOk()) return false;
        setCurrentName (name);
        auto xml = apvts.copyState().createXml();
        if (xml == nullptr) return false;
        return userDir.getChildFile (juce::File::createLegalFileName (name) + ".xml").replaceWithText (xml->toString());
    }

    bool loadUser (const juce::String& name)
    {
        auto file = userDir.getChildFile (juce::File::createLegalFileName (name) + ".xml");
        if (auto xml = juce::XmlDocument::parse (file))
            if (xml->hasTagName (apvts.state.getType()))
            {
                apvts.replaceState (juce::ValueTree::fromXml (*xml));
                currentFactory = -1;
                setCurrentName (name);
                return true;
            }
        return false;
    }

    int getCurrentFactoryIndex() const { return currentFactory; }
    juce::String getCurrentName() const { return apvts.state.getProperty ("presetName").toString(); }

private:
    void setCurrentName (const juce::String& n) { apvts.state.setProperty ("presetName", n, nullptr); }

    void setParam (const char* id, float realValue)
    {
        if (auto* p = apvts.getParameter (id))
            p->setValueNotifyingHost (p->convertTo0to1 (realValue));
    }

    juce::AudioProcessorValueTreeState& apvts;
    juce::File userDir;
    int currentFactory = 0;
};
