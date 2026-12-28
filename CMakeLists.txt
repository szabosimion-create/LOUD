cmake_minimum_required(VERSION 3.22)
project(BlantoTune VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)

if(EXISTS "${CMAKE_SOURCE_DIR}/../JUCE/CMakeLists.txt")
  add_subdirectory(../JUCE JUCE)
else()
  include(FetchContent)
  FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
  FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(BlantoTune
  COMPANY_NAME "Blanto"
  PLUGIN_MANUFACTURER_CODE Blnt
  PLUGIN_CODE Btun
  FORMATS VST3
  EDITOR_WANTS_KEYBOARD_FOCUS TRUE
  PRODUCT_NAME "Blanto Tune")

target_sources(BlantoTune PRIVATE Plugin.cpp Editor.cpp)
target_compile_definitions(BlantoTune PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(BlantoTune PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)

