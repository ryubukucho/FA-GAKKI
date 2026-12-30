cmake_minimum_required(VERSION 3.22)
project(FA-gakki VERSION 0.1.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)

FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.8
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

set(BUILD_SHARED_LIBS OFF CACHE BOOL "" FORCE)
set(INTEGER_SAMPLES OFF CACHE BOOL "" FORCE)
FetchContent_Declare(SoundTouch
    GIT_REPOSITORY https://codeberg.org/soundtouch/soundtouch.git
    GIT_TAG master
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(SoundTouch)

juce_add_binary_data(AssetData SOURCES asset/asset.zip)

juce_add_plugin(FA-gakki
    COMPANY_NAME "Sheeb"
    PLUGIN_MANUFACTURER_CODE Sheb
    PLUGIN_CODE Mad1
    FORMATS VST3 Standalone
    PRODUCT_NAME "FA-gakki"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Sampler)

target_sources(FA-gakki PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(FA-gakki PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(FA-gakki PRIVATE
    AssetData
    SoundTouch
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# Offline render test (console): renders a few notes to a WAV and prints levels.
juce_add_console_app(FAGakkiTest PRODUCT_NAME "FAGakkiTest")
target_sources(FAGakkiTest PRIVATE
    Source/TestMain.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)
target_compile_definitions(FAGakkiTest PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0)
target_link_libraries(FAGakkiTest PRIVATE
    AssetData
    SoundTouch
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags)
