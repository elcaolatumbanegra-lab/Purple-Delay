cmake_minimum_required(VERSION 3.22)

project(PurpleDelay VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    ON)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(PurpleDelay
    COMPANY_NAME                "Flakito Gil Prod"
    COMPANY_WEBSITE             ""
    BUNDLE_ID                   com.flakitogilprod.purpledelay
    PLUGIN_MANUFACTURER_CODE    Fgpr
    PLUGIN_CODE                 Pdly
    FORMATS                     VST3 Standalone
    PRODUCT_NAME                "Purple Delay"
    VST3_CATEGORIES             Fx Delay
    IS_SYNTH                    FALSE
    NEEDS_MIDI_INPUT            FALSE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD     FALSE)

juce_generate_juce_header(PurpleDelay)

target_sources(PurpleDelay PRIVATE
    Source/Parameters.h
    Source/PresetManager.h
    Source/DSP/DelayEngine.h
    Source/PluginProcessor.h
    Source/PluginProcessor.cpp
    Source/PurpleLookAndFeel.h
    Source/PluginEditor.h
    Source/PluginEditor.cpp)

target_include_directories(PurpleDelay PRIVATE Source)

target_compile_definitions(PurpleDelay PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(PurpleDelay
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)
