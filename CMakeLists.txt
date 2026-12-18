cmake_minimum_required(VERSION 3.22)

# --- Platform settings (must be set before project()) -------------------------
# macOS: build a universal binary (Apple Silicon + Intel), macOS 11 or later.
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "macOS architectures" FORCE)
endif()

# Windows: link the MSVC runtime statically, so the plug-in does not need the
# Visual C++ Redistributable on the target machine.
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

project(TrimVST VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
    set(CMAKE_BUILD_TYPE Release CACHE STRING "Build type" FORCE)
endif()

# --- Build identification ------------------------------------------------------
# The short commit hash is shown in the plug-in window, so you can check which
# build Cubase has actually loaded. CI passes it explicitly with -DTRIM_GIT_SHA.
if(NOT TRIM_GIT_SHA)
    execute_process(
        COMMAND git rev-parse --short=7 HEAD
        WORKING_DIRECTORY ${CMAKE_CURRENT_SOURCE_DIR}
        OUTPUT_VARIABLE TRIM_GIT_SHA
        OUTPUT_STRIP_TRAILING_WHITESPACE
        ERROR_QUIET)
endif()
if(NOT TRIM_GIT_SHA)
    set(TRIM_GIT_SHA "local")
endif()
string(TIMESTAMP TRIM_BUILD_DATE "%Y-%m-%d" UTC)

# --- JUCE (fetched at configure time, used under the AGPLv3) -------------------
# To use a local checkout instead: -DFETCHCONTENT_SOURCE_DIR_JUCE=/path/to/JUCE
include(FetchContent)
set(FETCHCONTENT_QUIET OFF)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 9.0.7
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

# --- The plug-in ---------------------------------------------------------------
juce_add_plugin(Trim
    PRODUCT_NAME "Trim"
    DESCRIPTION "Precision gain trim with phase invert"
    COMPANY_NAME "Amber Soundwaves"
    COMPANY_WEBSITE "https://github.com/amber-soundwaves/trim-vst"
    COMPANY_COPYRIGHT "Copyright (c) 2026 Amber Soundwaves"
    BUNDLE_ID "com.ambersoundwaves.trim"
    PLUGIN_MANUFACTURER_CODE Ambr
    PLUGIN_CODE Trm1
    FORMATS VST3
    VST3_CATEGORIES Fx Tools
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(Trim
    PRIVATE
        src/PluginProcessor.cpp
        src/PluginEditor.cpp
        src/AmberLookAndFeel.cpp)

target_include_directories(Trim PRIVATE src)

target_compile_definitions(Trim
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        TRIM_VERSION_STRING="${PROJECT_VERSION}"
        TRIM_GIT_SHA="${TRIM_GIT_SHA}"
        TRIM_BUILD_DATE="${TRIM_BUILD_DATE}")

target_link_libraries(Trim
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
