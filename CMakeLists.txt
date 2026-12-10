cmake_minimum_required(VERSION 3.22)

project(MateoStereoMasteringCompressor VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Static MSVC runtime: plugin does not require Visual C++ Redistributable
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# JUCE: use local copy if JUCE_SOURCE_DIR is set, otherwise fetch it
set(JUCE_SOURCE_DIR "" CACHE PATH "Optional path to local JUCE checkout")
if(JUCE_SOURCE_DIR)
    add_subdirectory(${JUCE_SOURCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.15
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(MateoStereoMasteringCompressor
    COMPANY_NAME "Mateo"
    COMPANY_WEBSITE ""
    PLUGIN_MANUFACTURER_CODE Mteo
    PLUGIN_CODE Msmc
    PRODUCT_NAME "Mateo Stereo Mastering Compressor"
    FORMATS VST3 Standalone
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    VST3_CATEGORIES Fx Dynamics
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(MateoAssets
    SOURCES
        Michroma-Regular.ttf
        SairaSemiCondensed-SemiBold.ttf)

target_sources(MateoStereoMasteringCompressor PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp)

target_include_directories(MateoStereoMasteringCompressor PRIVATE .)

target_compile_definitions(MateoStereoMasteringCompressor PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(MateoStereoMasteringCompressor
    PRIVATE
        MateoAssets
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
