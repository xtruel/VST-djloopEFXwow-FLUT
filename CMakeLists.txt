# Cassette404 - JUCE plugin
# Build instructions (Windows):
# 1) Install CMake and Visual Studio (Desktop development with C++).
# 2) From a Developer PowerShell: 
#    cmake -S . -B build -G "Visual Studio 17 2022" -A x64
#    cmake --build build --config Release
#    The VST3 will be in build/Release/.
#
# Build instructions (macOS):
# 1) Install CMake and Xcode.
# 2) In Terminal:
#    cmake -S . -B build -G Xcode
#    cmake --build build --config Release
#    The VST3 and AU will be in the build products folder.

cmake_minimum_required(VERSION 3.18)
project(Cassette404 VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)

# Fetch JUCE 7
FetchContent_Declare(
  juce
  GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
  GIT_TAG 7.0.12
)
FetchContent_MakeAvailable(juce)

# Plugin formats
set(CASSETTE404_FORMATS VST3 Standalone)
if(APPLE)
  list(APPEND CASSETTE404_FORMATS AU)
endif()

juce_add_plugin(Cassette404
    COMPANY_NAME "Cassette404"
    BUNDLE_ID com.example.cassette404
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE C404
    PLUGIN_CODE C404
    FORMATS ${CASSETTE404_FORMATS}
    VST3_CATEGORIES Fx
    AU_MAIN_TYPE kAudioUnitType_Effect
    PRODUCT_NAME "Cassette404"
    MICROPHONE_PERMISSION_ENABLED FALSE
    HARDENED_RUNTIME_ENABLED FALSE
)

# Sources
set(SRC
    Source/PluginProcessor.cpp
    Source/PluginProcessor.h
    Source/PluginEditor.cpp
    Source/PluginEditor.h
    Source/Utilities.cpp
    Source/Utilities.h
    Source/Presets.cpp
    Source/Presets.h
    Source/LookAndFeel.cpp
    Source/LookAndFeel.h
    Source/VUMeter.cpp
    Source/VUMeter.h
)

target_sources(Cassette404 PRIVATE ${SRC})

# JUCE modules
target_link_libraries(Cassette404
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_basics
        juce::juce_audio_devices
        juce::juce_audio_formats
        juce::juce_audio_processors
        juce::juce_core
        juce::juce_data_structures
        juce::juce_events
        juce::juce_graphics
        juce::juce_gui_basics
        juce::juce_gui_extra
        juce::juce_dsp
)

# Recommended warnings and definitions
if(MSVC)
    target_compile_options(Cassette404 PRIVATE /W4 /permissive-)
else()
    target_compile_options(Cassette404 PRIVATE -Wall -Wextra -Wpedantic)
endif()

# Define plugin characteristics
target_compile_definitions(Cassette404 PRIVATE
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_REPORT_APP_USAGE=0
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

# Resources (none external)
juce_generate_juce_header(Cassette404)

source_group(TREE ${CMAKE_CURRENT_SOURCE_DIR}/Source PREFIX "Source" FILES ${SRC})