# FA38_R1 5d585125 · TL_R4 1892b2b6 · MOJO_R1 97aa8f69 · colour70s_G0 b14ea21c · V-Strip Colour VST3 (DSP 4b). Khuôn = colourstrip3 bundle70s/plugin.
cmake_minimum_required(VERSION 3.22)
project(VStripColour VERSION 0.1.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(VDL_JUCE_DIR "" CACHE PATH "JUCE source checkout")
if(NOT VDL_JUCE_DIR)
  if(NOT "$ENV{JUCE_PATH}" STREQUAL "")
    set(VDL_JUCE_DIR "$ENV{JUCE_PATH}")
  elseif(CMAKE_HOST_WIN32)
    set(VDL_JUCE_DIR "C:/JUCE")
  endif()
endif()
if(NOT EXISTS "${VDL_JUCE_DIR}/modules/juce_core/juce_core.h")
  message(FATAL_ERROR "Không thấy JUCE ở '${VDL_JUCE_DIR}'")
endif()
add_subdirectory("${VDL_JUCE_DIR}" JUCE)

juce_add_plugin(VStripColour
  COMPANY_NAME "V Doan Audio"
  BUNDLE_ID com.vdoanaudio.vstripcolour
  PLUGIN_MANUFACTURER_CODE Vdoa
  PLUGIN_CODE VsC4
  FORMATS VST3 Standalone
  PRODUCT_NAME "V-Strip Colour"
  VST3_CATEGORIES Fx Distortion
  IS_SYNTH FALSE NEEDS_MIDI_INPUT FALSE NEEDS_MIDI_OUTPUT FALSE IS_MIDI_EFFECT FALSE
  COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(VStripColour PRIVATE Source/PluginProcessor.cpp Source/PluginProcessor.h)
target_include_directories(VStripColour PRIVATE Source "${CMAKE_CURRENT_SOURCE_DIR}/../p4b")
target_compile_definitions(VStripColour PUBLIC NOMINMAX JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
if(MSVC)
  target_compile_options(VStripColour PRIVATE /fp:precise /utf-8)   # = cờ đã null-test (build_cli.bat); nguồn UTF-8
endif()
target_link_libraries(VStripColour PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags juce::juce_recommended_warning_flags)

# GUI: skin v7 3 slot (mặt Palette mkII) từ colourstrip3 70s, kit NebulaSkin (gui/, chép nguyên rc2 0.5.2)
include("${CMAKE_CURRENT_SOURCE_DIR}/gui/vdl_gui.cmake")
vdl_gui_attach(VStripColour SKIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/skin")
