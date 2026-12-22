# DualSense Synth - instrument VST3 / AU / Standalone piloté par une manette PS5
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "Minimum macOS version")
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
cmake_minimum_required(VERSION 3.22)
project(DualSenseSynth VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

include(FetchContent)
FetchContent_Declare(JUCE
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 8.0.4
  GIT_SHALLOW TRUE)
FetchContent_Declare(SDL2
  GIT_REPOSITORY https://github.com/libsdl-org/SDL.git
  GIT_TAG release-2.30.9
  GIT_SHALLOW TRUE)

# SDL2 en statique (lecture manette, gyro/accéléromètre, LED)
set(SDL_SHARED OFF CACHE BOOL "" FORCE)
set(SDL_STATIC ON CACHE BOOL "" FORCE)
set(SDL_TEST OFF CACHE BOOL "" FORCE)
set(SDL_AUDIO OFF CACHE BOOL "" FORCE)
set(SDL_INSTALL OFF CACHE BOOL "" FORCE)
FetchContent_MakeAvailable(JUCE SDL2)

if(APPLE)
  set(DS_FORMATS VST3 AU Standalone)
else()
  set(DS_FORMATS VST3 Standalone)
endif()

juce_add_plugin(DualSenseSynth
  COMPANY_NAME "sh4dxyz"
  PLUGIN_MANUFACTURER_CODE Sh4d
  PLUGIN_CODE Dsyn
  FORMATS ${DS_FORMATS}
  PRODUCT_NAME "DualSense Synth"
  IS_SYNTH TRUE
  NEEDS_MIDI_INPUT TRUE
  NEEDS_MIDI_OUTPUT FALSE
  VST3_CATEGORIES Instrument Synth
  AU_MAIN_TYPE kAudioUnitType_MusicDevice
  COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(DualSenseSynth PRIVATE
  Source/Gamepad.cpp
  Source/PluginProcessor.cpp
  Source/PluginEditor.cpp)

target_compile_definitions(DualSenseSynth PUBLIC
  JUCE_WEB_BROWSER=0
  JUCE_USE_CURL=0
  JUCE_VST3_CAN_REPLACE_VST2=0
  JUCE_DISPLAY_SPLASH_SCREEN=0
  JUCE_REPORT_APP_USAGE=0)

target_link_libraries(DualSenseSynth
  PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    SDL2-static
  PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags)

# Smoke test + editor screenshots (CI)
option(DS_BUILD_CHECK "Build the headless check tool" OFF)
if(DS_BUILD_CHECK)
  add_executable(ds_check tools/Check.cpp)
  target_link_libraries(ds_check PRIVATE DualSenseSynth)
  target_compile_definitions(ds_check PRIVATE $<TARGET_PROPERTY:DualSenseSynth,COMPILE_DEFINITIONS>)
  target_include_directories(ds_check PRIVATE $<TARGET_PROPERTY:DualSenseSynth,INCLUDE_DIRECTORIES>)
endif()
