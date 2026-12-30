cmake_minimum_required(VERSION 3.22)
if(APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal binary")
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
endif()
project(Quadraphase VERSION 1.0.0 LANGUAGES C CXX)
if(APPLE)
  enable_language(OBJC OBJCXX)
endif()
set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
if(NOT CMAKE_BUILD_TYPE AND NOT CMAKE_CONFIGURATION_TYPES)
  set(CMAKE_BUILD_TYPE Release CACHE STRING "" FORCE)
endif()
option(QP_BUILD_PLUGIN "Build the plugin (needs JUCE)" ON)
option(QP_BUILD_TESTS "Build the test programs" ON)
option(QP_LINUX_MINIMAL_X11 "Linux: build without the optional Xrandr, Xinerama, Xcursor and Xinput headers" OFF)
set(QP_JUCE_PATH "" CACHE PATH "Local JUCE checkout; empty = download the pinned version")
set(QP_JUCE_TAG "9.0.7")

# ---- Engine: plain C++20, no JUCE ----
add_library(qp_core STATIC
  Source/Core/Params.cpp Source/Core/Serializer.cpp Source/Morph/Morph.cpp Source/PatternManager/PatternOps.cpp
  Source/VoiceManager/VoiceEngine.cpp Source/Arpeggiator/Arpeggiator.cpp Source/Generative/GenerativeEngine.cpp
  Source/Modulation/ModMatrix.cpp Source/SequencerEngine/Engine.cpp Source/Freeze/OfflineRenderer.cpp Source/Presets/FactoryPresets.cpp)
set_target_properties(qp_core PROPERTIES POSITION_INDEPENDENT_CODE ON CXX_VISIBILITY_PRESET hidden)
target_compile_features(qp_core PUBLIC cxx_std_20)
if(MSVC)
  target_compile_options(qp_core PRIVATE /W4 /wd4244 /wd4267 /wd4127 /wd4100)
else()
  target_compile_options(qp_core PRIVATE -Wall -Wextra -Wno-misleading-indentation)
endif()

if(QP_BUILD_TESTS)
  enable_testing()
  add_executable(qp_core_tests Tests/CoreTests.cpp)
  find_package(Threads REQUIRED)
  target_link_libraries(qp_core_tests PRIVATE qp_core Threads::Threads)
  add_test(NAME core COMMAND qp_core_tests)
endif()

# ---- Plugin ----
if(QP_BUILD_PLUGIN)
  if(QP_JUCE_PATH)
    add_subdirectory("${QP_JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
  else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG ${QP_JUCE_TAG} GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
  endif()

  set(QP_PLUGIN_SOURCES Source/PluginProcessor/PluginProcessor.cpp Source/PluginEditor/PluginEditor.cpp Source/Export/MidiExport.cpp
      Source/UI/Controls.cpp Source/UI/StepGrid.cpp Source/UI/Pages.cpp)
  set(QP_JUCE_DEFS JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_DISPLAY_SPLASH_SCREEN=0 JUCE_REPORT_APP_USAGE=0)
  if(QP_LINUX_MINIMAL_X11)
    list(APPEND QP_JUCE_DEFS JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0)
  endif()

  # AU loads into the MIDI FX slot (aumi). VST3 has no such slot in most hosts, so it is
  # an instrument with a silent output whose MIDI is routed to other tracks.
  function(qp_add_plugin target formats midi_effect synth category)
    juce_add_plugin(${target}
      PRODUCT_NAME "Quadraphase" COMPANY_NAME "Quadraphase Audio" BUNDLE_ID "com.quadraphase.midi"
      PLUGIN_MANUFACTURER_CODE Qdph PLUGIN_CODE Quad FORMATS ${formats}
      IS_SYNTH ${synth} IS_MIDI_EFFECT ${midi_effect} NEEDS_MIDI_INPUT TRUE NEEDS_MIDI_OUTPUT TRUE
      VST3_CATEGORIES ${category} COPY_PLUGIN_AFTER_BUILD FALSE)
    target_sources(${target} PRIVATE ${QP_PLUGIN_SOURCES})
    target_compile_definitions(${target} PUBLIC ${QP_JUCE_DEFS})
    target_link_libraries(${target} PRIVATE qp_core juce::juce_audio_processors juce::juce_gui_basics
      PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags)
  endfunction()
  qp_add_plugin(QuadraphaseVST3 VST3 FALSE TRUE "Instrument;Tools")
  if(APPLE)
    qp_add_plugin(QuadraphaseAU AU TRUE FALSE "Tools")
  endif()

  if(QP_BUILD_TESTS)
    juce_add_console_app(qp_plugin_tests PRODUCT_NAME "qp_plugin_tests")
    target_sources(qp_plugin_tests PRIVATE Tests/PluginTests.cpp ${QP_PLUGIN_SOURCES})
    target_compile_definitions(qp_plugin_tests PRIVATE ${QP_JUCE_DEFS} JucePlugin_IsMidiEffect=0 JUCE_PLUGINHOST_VST3=1 JUCE_MODAL_LOOPS_PERMITTED=1)
    target_link_libraries(qp_plugin_tests PRIVATE qp_core juce::juce_audio_processors juce::juce_gui_basics juce::juce_recommended_config_flags)
    add_dependencies(qp_plugin_tests QuadraphaseVST3)
    get_target_property(QP_VST3 QuadraphaseVST3_VST3 JUCE_PLUGIN_ARTEFACT_FILE)
    add_test(NAME plugin COMMAND qp_plugin_tests "${QP_VST3}")
  endif()
endif()
