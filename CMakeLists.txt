cmake_minimum_required(VERSION 3.22)

project(PJES_TUNE VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

if(NOT APPLE AND NOT WIN32)
    message(FATAL_ERROR
        "PJES TUNE supports macOS AU and Windows x64 VST3 only.")
endif()

if(APPLE)
    set(CMAKE_OSX_DEPLOYMENT_TARGET "10.13" CACHE STRING "" FORCE)
    set(CMAKE_OSX_ARCHITECTURES "x86_64" CACHE STRING "" FORCE)
    set(PLUGIN_FORMATS AU)
elseif(WIN32)
    set(PLUGIN_FORMATS VST3)
endif()

include(FetchContent)

FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.6
    GIT_SHALLOW TRUE
)

FetchContent_MakeAvailable(JUCE)

juce_add_plugin(PJES_TUNE
    COMPANY_NAME "PJES Technologies"
    PRODUCT_NAME "PJES TUNE"
    PLUGIN_MANUFACTURER_CODE PjTs
    PLUGIN_CODE PJTN
    BUNDLE_ID "com.pjesmusic.pjestune"
    FORMATS ${PLUGIN_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
)

target_sources(PJES_TUNE PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/DSP/PJESPitchDetector.cpp
    Source/DSP/PJESNoteMapper.cpp
    Source/DSP/PJESCorrectionController.cpp
    Source/DSP/PJESPitchShifter.cpp
)

target_include_directories(PJES_TUNE PRIVATE
    Source
)

target_compile_definitions(PJES_TUNE PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(PJES_TUNE PRIVATE
    juce::juce_audio_utils
    juce::juce_dsp
    PUBLIC
    juce::juce_recommended_config_flags
    juce::juce_recommended_warning_flags
)
