cmake_minimum_required(VERSION 3.22)
project(BlantoLoud VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Statikus MSVC runtime: nem kell külön Visual C++ csomag a gépre
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

if(DEFINED JUCE_DIR_LOCAL)
    add_subdirectory(${JUCE_DIR_LOCAL} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(BlantoLoud
    PRODUCT_NAME "Blanto Loud"
    COMPANY_NAME "Blanto"
    PLUGIN_MANUFACTURER_CODE Blnt
    PLUGIN_CODE BlLd
    FORMATS VST3 Standalone
    VST3_CATEGORIES Fx Dynamics
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE)

target_sources(BlantoLoud PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(BlantoLoud PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    $<$<BOOL:${BLANTO_TESTS}>:JUCE_MODAL_LOOPS_PERMITTED=1>)

target_link_libraries(BlantoLoud
    PRIVATE juce::juce_audio_utils juce::juce_dsp
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(BLANTO_TESTS "Teszt program" OFF)
if(BLANTO_TESTS)
    add_executable(LoudTest Tests/LoudTest.cpp)
    target_link_libraries(LoudTest PRIVATE BlantoLoud)
    target_include_directories(LoudTest PRIVATE Source $<TARGET_PROPERTY:BlantoLoud,INCLUDE_DIRECTORIES>)
    target_compile_definitions(LoudTest PRIVATE $<TARGET_PROPERTY:BlantoLoud,COMPILE_DEFINITIONS>)
endif()
