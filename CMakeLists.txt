cmake_minimum_required(VERSION 3.22)
# macOS: universal binary (Apple Silicon + Intel). Must be set before project().
set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
# 10.15, not 10.13.  JUCE's VST3 manifest helper and the VST3 SDK are C++17 (std::variant / std::optional
# in the JSON code).  Apple's libc++ annotates parts of those as "introduced in macOS 10.14/10.15", so a
# low deployment target can turn them into hard compile errors.  10.15 is also the minimum macOS the
# real Roland JUNO-60 CHORUS plug-in lists, so nothing is lost.
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "")

project(GEM60Chorus VERSION 0.1.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Static MSVC runtime: no vcruntime install needed inside the Wine prefix
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

# ---- Options ---------------------------------------------------------------
# VST2 needs the legacy Steinberg VST2 SDK. Steinberg stopped distributing it
# and it cannot be redistributed, so it is NOT included here. If you hold a
# valid VST2 licence/SDK copy, point JUNO_VST2_SDK_PATH at it.
set(BBD60_VST2_SDK_PATH "${CMAKE_CURRENT_SOURCE_DIR}/third_party/vst2sdk" CACHE PATH "Folder containing the VST2 SDK (pluginterfaces/vst2.x)")
# VST2 is built automatically when the SDK is found in third_party/vst2sdk (or the path you pass)
if(EXISTS "${BBD60_VST2_SDK_PATH}/pluginterfaces/vst2.x/aeffect.h")
    set(_vst2_default ON)
else()
    set(_vst2_default OFF)
endif()
option(BBD60_BUILD_VST2 "Also build a VST2 (needs your own VST2 SDK)" ${_vst2_default})

# ---- JUCE ------------------------------------------------------------------
# JUCE 7.0.12 is pinned on purpose: JUCE 7 is the last line with a VST2 wrapper (removed in JUCE 8).
include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 7.0.12
    GIT_SHALLOW ON)
FetchContent_MakeAvailable(JUCE)

set(BBD60_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND BBD60_FORMATS AU)
endif()
if(BBD60_BUILD_VST2)
    if(NOT BBD60_VST2_SDK_PATH)
        message(FATAL_ERROR "BBD60_BUILD_VST2=ON requires BBD60_VST2_SDK_PATH")
    endif()
    juce_set_vst2_sdk_path(${BBD60_VST2_SDK_PATH})
    list(APPEND BBD60_FORMATS VST)
endif()

juce_add_plugin(GEM60Chorus
    COMPANY_NAME "OpenDSP"
    PLUGIN_MANUFACTURER_CODE Opdp
    PLUGIN_CODE Bbdc
    FORMATS ${BBD60_FORMATS}
    PRODUCT_NAME "GEM 60 CHORUS"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES "Fx Modulation"
    VST2_CATEGORY kPlugCategEffect
    # macOS only (ignored elsewhere).  The Standalone app opens an audio input; without this usage string
    # macOS terminates the app the moment it touches the microphone/line-in.
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "GEM 60 CHORUS needs audio input to process your sound.")

target_sources(GEM60Chorus PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(GEM60Chorus PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_ACCESSIBILITY=0
    JUCE_USE_DIRECTWRITE=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(GEM60Chorus
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# LTO is skipped on macOS: it adds risk to a universal (arm64 + x86_64) build and the DSP is header-only
# and already inlined, so it buys nothing there.
if(NOT APPLE)
    target_link_libraries(GEM60Chorus PUBLIC juce::juce_recommended_lto_flags)
endif()

# Speed: optimise the DSP translation units hard (fast math is fine for this DSP).
if(MSVC)
    target_compile_options(GEM60Chorus PRIVATE /O2 /fp:fast)
else()
    target_compile_options(GEM60Chorus PRIVATE -O3 -ffast-math)
endif()
