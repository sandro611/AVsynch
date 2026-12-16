cmake_minimum_required(VERSION 3.22)

project(AudioSyncVisualizer VERSION 1.0.0 LANGUAGES CXX)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(JUCE)

juce_add_plugin(AudioSyncVisualizer
    COMPANY_NAME "AudioSyncDSP"
    BUNDLE_ID "com.audiosyncdsp.audiosyncvisualizer"
    PLUGIN_MANUFACTURER_CODE Asyn
    PLUGIN_CODE Asvz
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    FORMATS VST3 Standalone
    PRODUCT_NAME "AudioSyncVisualizer"
)

target_sources(AudioSyncVisualizer PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
)

target_link_libraries(AudioSyncVisualizer PRIVATE
    juce::juce_audio_utils
)
