cmake_minimum_required(VERSION 3.22)

project(PKX_EQ2 VERSION 0.1.0)

include(FetchContent)
FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
)
FetchContent_MakeAvailable(juce)

juce_add_plugin(PKX_EQ2
    COMPANY_NAME "PKX AUDIO"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_REQUIRES_KEYBOARD FALSE
    COPY_PLUGIN_AFTER_BUILD TRUE
    PLUGIN_MANUFACTURER_CODE Pkxa
    PLUGIN_CODE Pkx2
    FORMATS VST3 AU Standalone
    PRODUCT_NAME "PKX-EQ2"
)

juce_generate_juce_header(PKX_EQ2)

juce_add_binary_data(PKXEQ2Assets
    NAMESPACE BinaryData
    SOURCES
        PKX-EQ2.jpg
)

target_sources(PKX_EQ2
    PRIVATE
        PluginProcessor.h
        PluginProcessor.cpp
        PluginEditor.h
        PluginEditor.cpp
)

target_compile_definitions(PKX_EQ2
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(PKX_EQ2
    PRIVATE
        PKXEQ2Assets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
)
