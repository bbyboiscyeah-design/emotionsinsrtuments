cmake_minimum_required(VERSION 3.22)

project(EmotionsInstruments VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.6
    GIT_SHALLOW    ON
)
FetchContent_MakeAvailable(JUCE)

# Add AU on macOS if you want it:  FORMATS VST3 AU Standalone
juce_add_plugin(EmotionsInstruments
    COMPANY_NAME                "Fan Project"
    PRODUCT_NAME                "EMOTIONS Instruments"
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    PLUGIN_MANUFACTURER_CODE    Fanp
    PLUGIN_CODE                 Emo1
    VST3_CATEGORIES             Instrument Synth
    FORMATS                     VST3 Standalone
    COPY_PLUGIN_AFTER_BUILD     FALSE)

target_sources(EmotionsInstruments PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(EmotionsInstruments PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(EmotionsInstruments
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
