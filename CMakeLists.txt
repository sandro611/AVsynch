cmake_minimum_required(VERSION 3.22)

project(AudioSyncVisualizer VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
)

FetchContent_MakeAvailable(JUCE)

juce_add_plugin(AudioSyncVisualizer
    COMPANY_NAME "AudioSyncDSP"
    BUNDLE_ID "com.audiosyncdsp.audiosyncvisualizer"

    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE

    COPY_PLUGIN_AFTER_BUILD FALSE

    PLUGIN_MANUFACTURER_CODE Asyn
    PLUGIN_CODE Asvz

    FORMATS VST3

    VST3_CATEGORIES Fx

    PRODUCT_NAME "AudioSyncVisualizer"
)

target_sources(AudioSyncVisualizer
    PRIVATE
        Source/AudioAnalyzer.cpp
        Source/EffectControlsPanel.cpp
        Source/GifDecoder.cpp
        Source/MixerPanel.cpp
        Source/MatrixWindow.cpp       
        Source/PluginEditor.cpp
        Source/PluginProcessor.cpp
        Source/VisualizerCanvas.cpp
)

target_link_libraries(AudioSyncVisualizer
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_opengl
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags
)

target_compile_definitions(AudioSyncVisualizer
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

if(MSVC)
    target_compile_options(AudioSyncVisualizer PRIVATE /bigobj)
endif()
