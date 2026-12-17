cmake_minimum_required(VERSION 3.16)
project(SoundLab96 VERSION 0.1.0 LANGUAGES C CXX)
add_library(soundlab INTERFACE)
target_include_directories(soundlab INTERFACE DSP)
target_compile_features(soundlab INTERFACE cxx_std_17)
add_executable(sl96-render Renderer/main.cpp)
target_link_libraries(sl96-render PRIVATE soundlab)
enable_testing()
add_executable(sl96-test Tests/core.cpp)
target_link_libraries(sl96-test PRIVATE soundlab)
add_test(NAME core COMMAND sl96-test)
option(SOUNDLAB_BUILD_VST3 "Build experimental JUCE adapter" OFF)
if(SOUNDLAB_BUILD_VST3)
  find_package(JUCE 8.0.12 EXACT CONFIG REQUIRED)
  juce_add_plugin(SoundLab96Plugin COMPANY_NAME Lab96 BUNDLE_ID org.lab96.soundlab96 PLUGIN_MANUFACTURER_CODE Lb96 PLUGIN_CODE Sl96 FORMATS VST3 PRODUCT_NAME "Sound Lab 96" IS_SYNTH TRUE NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT FALSE COPY_PLUGIN_AFTER_BUILD FALSE)
  target_sources(SoundLab96Plugin PRIVATE Plugin/Processor.cpp)
  target_link_libraries(SoundLab96Plugin PRIVATE soundlab juce::juce_audio_processors juce::juce_gui_basics)
  target_compile_definitions(SoundLab96Plugin PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
endif()

add_executable(sl96-drumtest Tests/DrumKitTest.cpp)
target_link_libraries(sl96-drumtest PRIVATE soundlab)
add_test(NAME drumkit COMMAND sl96-drumtest)
add_executable(sl96-drum-sample-test Tests/DrumSampleTest.cpp)
target_link_libraries(sl96-drum-sample-test PRIVATE soundlab)
add_test(NAME drum_sample COMMAND sl96-drum-sample-test)

add_executable(sl96-layer-test Tests/layers.cpp)
target_link_libraries(sl96-layer-test PRIVATE soundlab)
add_test(NAME layers COMMAND sl96-layer-test)

add_executable(sl96-transitions-test Tests/transitions.cpp)
target_link_libraries(sl96-transitions-test PRIVATE soundlab)
add_test(NAME transitions COMMAND sl96-transitions-test)

add_executable(sl96-automation-test Tests/automation.cpp)
target_link_libraries(sl96-automation-test PRIVATE soundlab)
add_test(NAME automation COMMAND sl96-automation-test)

add_executable(sl96-expression-test Tests/expression.cpp)
target_link_libraries(sl96-expression-test PRIVATE soundlab)
add_test(NAME expression COMMAND sl96-expression-test)

add_executable(sl96-eq-macros-test Tests/eq_macros.cpp)
target_link_libraries(sl96-eq-macros-test PRIVATE soundlab)
add_test(NAME eq_macros COMMAND sl96-eq-macros-test)

add_executable(sl96-tape-test Tests/tape.cpp)
target_link_libraries(sl96-tape-test PRIVATE soundlab)
add_test(NAME tape COMMAND sl96-tape-test)

add_executable(sl96-gate-test Tests/gate.cpp)
target_link_libraries(sl96-gate-test PRIVATE soundlab)
add_test(NAME gate COMMAND sl96-gate-test)

add_executable(sl96-voice-extension-test Tests/voice_extension.cpp)
target_link_libraries(sl96-voice-extension-test PRIVATE soundlab)
add_test(NAME voice_extension COMMAND sl96-voice-extension-test)

add_executable(sl96-enc96-core-test Tests/enc96_core.cpp)
target_link_libraries(sl96-enc96-core-test PRIVATE soundlab)
add_executable(sl96-enc96-legacy-probe Tests/enc96_legacy.cpp)
target_link_libraries(sl96-enc96-legacy-probe PRIVATE soundlab)

add_executable(sl96-enc96-context Tests/enc96_context.cpp)
target_link_libraries(sl96-enc96-context PRIVATE soundlab)
add_executable(sl96-enc96-phase Tests/enc96_phase.cpp)
target_link_libraries(sl96-enc96-phase PRIVATE soundlab)

add_executable(sl96-acid-details-test Tests/acid_details.cpp)
target_link_libraries(sl96-acid-details-test PRIVATE soundlab)
add_executable(sl96-acid-details-context Tests/acid_details_context.cpp)
target_link_libraries(sl96-acid-details-context PRIVATE soundlab)

# Optional V2 offline component probes; generate fixture TSVs with Tests/v2_make_banks.py.
add_executable(sl96-v2-drum-test Tests/v2_calibrated_drum.cpp)
target_link_libraries(sl96-v2-drum-test PRIVATE soundlab)
add_executable(sl96-v2-phase-test Tests/v2_phase.cpp)
target_link_libraries(sl96-v2-phase-test PRIVATE soundlab)

add_executable(sl96-audition-p0-drive Tests/audition_p0_drive.cpp)
target_link_libraries(sl96-audition-p0-drive PRIVATE soundlab)
add_test(NAME audition_p0_drive COMMAND sl96-audition-p0-drive)

add_executable(sl96-audition-p0-dynamic Tests/audition_p0_dynamic.cpp)
target_link_libraries(sl96-audition-p0-dynamic PRIVATE soundlab)

add_executable(sl96-kick-rumble-test Tests/kick_rumble.cpp)
target_link_libraries(sl96-kick-rumble-test PRIVATE soundlab)
add_test(NAME kick_rumble COMMAND sl96-kick-rumble-test)

add_executable(sl96-rumble-stem Renderer/rumble_stem.cpp)
target_link_libraries(sl96-rumble-stem PRIVATE soundlab)

add_executable(sl96-wav-pcm-test Tests/wav_pcm.cpp)
target_link_libraries(sl96-wav-pcm-test PRIVATE soundlab)
if(MSVC)
  target_compile_options(sl96-wav-pcm-test PRIVATE /UNDEBUG)
else()
  target_compile_options(sl96-wav-pcm-test PRIVATE -UNDEBUG)
endif()
add_test(NAME wav_pcm COMMAND sl96-wav-pcm-test)


add_executable(sl96-production-engine-test Tests/production_engine.cpp)
target_link_libraries(sl96-production-engine-test PRIVATE soundlab)
add_test(NAME production_engine COMMAND sl96-production-engine-test)
add_executable(sl96-catalog-bank-test Tests/catalog_bank.cpp)
target_link_libraries(sl96-catalog-bank-test PRIVATE soundlab)

add_executable(sl96-bank-edit-test Tests/bank_edit.cpp)
target_link_libraries(sl96-bank-edit-test PRIVATE soundlab)
add_test(NAME bank_edit COMMAND sl96-bank-edit-test)

# Preserve regression assertions in Windows Release builds.
foreach(target sl96-bank-edit-test sl96-test sl96-drumtest sl96-drum-sample-test sl96-layer-test sl96-transitions-test sl96-automation-test sl96-expression-test sl96-eq-macros-test sl96-tape-test sl96-gate-test sl96-voice-extension-test sl96-audition-p0-drive sl96-kick-rumble-test sl96-production-engine-test)
  if(MSVC)
    target_compile_options(${target} PRIVATE /UNDEBUG)
  else()
    target_compile_options(${target} PRIVATE -UNDEBUG)
  endif()
endforeach()
