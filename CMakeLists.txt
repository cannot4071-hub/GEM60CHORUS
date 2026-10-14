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

# ---- JUCE ------------------------------------------------------------------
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
    # macOS only (ignored elsewhere).  The Standalone app opens an audio input; without this usage string
    # macOS terminates the app the moment it touches the microphone/line-in.
    MICROPHONE_PERMISSION_ENABLED TRUE
    MICROPHONE_PERMISSION_TEXT "GEM 60 CHORUS needs audio input to process your sound.")

target_sources(GEM60Chorus PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

# 3D theme panel artwork (1x–4x) — by 1987RickJoy
# ---- Lossless theme PNG compression (build-time) -------------------------------
# Recompresses Assets/theme3d → ${CMAKE_BINARY_DIR}/theme3d_compressed with
# maximum zlib effort (bit-identical pixels). Falls back to a copy if no tool.
set(GEM60_THEME_SRC "${CMAKE_CURRENT_SOURCE_DIR}/Assets/theme3d")
set(GEM60_THEME_OUT "${CMAKE_BINARY_DIR}/theme3d_compressed")
file(GLOB GEM60_THEME_PNGS "${GEM60_THEME_SRC}/*.png")
file(MAKE_DIRECTORY "${GEM60_THEME_OUT}")
# Seed at configure-time so juce_add_binary_data can resolve sources
file(COPY "${GEM60_THEME_SRC}/" DESTINATION "${GEM60_THEME_OUT}")

find_program(GEM60_OXIPNG oxipng)
find_program(GEM60_PYTHON python3 python)

set(GEM60_COMPRESSED_PNGS "")
foreach(src ${GEM60_THEME_PNGS})
    get_filename_component(fname "${src}" NAME)
    set(dst "${GEM60_THEME_OUT}/${fname}")
    list(APPEND GEM60_COMPRESSED_PNGS "${dst}")
endforeach()

if(GEM60_OXIPNG)
    add_custom_command(
        OUTPUT ${GEM60_COMPRESSED_PNGS}
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${GEM60_THEME_SRC}" "${GEM60_THEME_OUT}"
        COMMAND ${GEM60_OXIPNG} -o 4 --strip safe --dir "${GEM60_THEME_OUT}"
        DEPENDS ${GEM60_THEME_PNGS}
        COMMENT "Lossless-compressing 3D theme PNGs (oxipng)"
        VERBATIM)
elseif(GEM60_PYTHON)
    add_custom_command(
        OUTPUT ${GEM60_COMPRESSED_PNGS}
        COMMAND ${GEM60_PYTHON} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/compress_theme_pngs.py"
                "${GEM60_THEME_SRC}" "${GEM60_THEME_OUT}"
        DEPENDS ${GEM60_THEME_PNGS} "${CMAKE_CURRENT_SOURCE_DIR}/scripts/compress_theme_pngs.py"
        COMMENT "Lossless-compressing 3D theme PNGs (Python zlib)"
        VERBATIM)
else()
    add_custom_command(
        OUTPUT ${GEM60_COMPRESSED_PNGS}
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${GEM60_THEME_SRC}" "${GEM60_THEME_OUT}"
        DEPENDS ${GEM60_THEME_PNGS}
        COMMENT "Copying theme PNGs (no compressor found)"
        VERBATIM)
endif()

add_custom_target(GEM60ChorusCompressAssets DEPENDS ${GEM60_COMPRESSED_PNGS})

juce_add_binary_data(GEM60ChorusAssets
    HEADER_NAME BinaryData.h
    SOURCES
        ${GEM60_THEME_OUT}/panel_1x.png
        ${GEM60_THEME_OUT}/panel_2x.png
        ${GEM60_THEME_OUT}/panel_3x.png
        ${GEM60_THEME_OUT}/panel_4x.png
        ${GEM60_THEME_OUT}/panel_compact_1x.png
        ${GEM60_THEME_OUT}/panel_compact_2x.png
        ${GEM60_THEME_OUT}/panel_compact_3x.png
        ${GEM60_THEME_OUT}/panel_compact_4x.png
        ${GEM60_THEME_OUT}/led_type_i_1x.png
        ${GEM60_THEME_OUT}/led_type_i_2x.png
        ${GEM60_THEME_OUT}/led_type_i_3x.png
        ${GEM60_THEME_OUT}/led_type_i_4x.png
        ${GEM60_THEME_OUT}/led_type_ii_1x.png
        ${GEM60_THEME_OUT}/led_type_ii_2x.png
        ${GEM60_THEME_OUT}/led_type_ii_3x.png
        ${GEM60_THEME_OUT}/led_type_ii_4x.png
        ${GEM60_THEME_OUT}/led_type_both_1x.png
        ${GEM60_THEME_OUT}/led_type_both_2x.png
        ${GEM60_THEME_OUT}/led_type_both_3x.png
        ${GEM60_THEME_OUT}/led_type_both_4x.png
        ${GEM60_THEME_OUT}/led_type_mono_1x.png
        ${GEM60_THEME_OUT}/led_type_mono_2x.png
        ${GEM60_THEME_OUT}/led_type_mono_3x.png
        ${GEM60_THEME_OUT}/led_type_mono_4x.png
        ${GEM60_THEME_OUT}/led_level_1x.png
        ${GEM60_THEME_OUT}/led_level_2x.png
        ${GEM60_THEME_OUT}/led_level_3x.png
        ${GEM60_THEME_OUT}/led_level_4x.png
        ${GEM60_THEME_OUT}/led_speed_1x.png
        ${GEM60_THEME_OUT}/led_speed_2x.png
        ${GEM60_THEME_OUT}/led_speed_3x.png
        ${GEM60_THEME_OUT}/led_speed_4x.png)

add_dependencies(GEM60ChorusAssets GEM60ChorusCompressAssets)

target_compile_definitions(GEM60Chorus PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_ACCESSIBILITY=0
    JUCE_USE_DIRECTWRITE=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(GEM60Chorus
    PRIVATE
        GEM60ChorusAssets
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
