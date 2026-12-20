cmake_minimum_required(VERSION 3.22)

project(DropCrowd VERSION 1.0.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

# JUCE: use a local copy if given (-DJUCE_DIR=...), otherwise download it.
if(DEFINED JUCE_DIR)
    add_subdirectory(${JUCE_DIR} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 8.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

set(DROPCROWD_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND DROPCROWD_FORMATS AU)
endif()

juce_add_plugin(DropCrowd
    COMPANY_NAME "DropCrowd"
    BUNDLE_ID "com.dropcrowd.dropcrowd"
    PLUGIN_MANUFACTURER_CODE Drcw
    PLUGIN_CODE Dcr1
    FORMATS ${DROPCROWD_FORMATS}
    PRODUCT_NAME "DropCrowd"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(DropCrowd PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/CrowdEngine.cpp
    Source/SampleLibrary.cpp
    Source/DropDetector.cpp
    Source/CrowdScene.cpp)

file(GLOB DROPCROWD_SAMPLES CONFIGURE_DEPENDS ${CMAKE_CURRENT_SOURCE_DIR}/Samples/*.ogg)
juce_add_binary_data(DropCrowdSamples SOURCES ${DROPCROWD_SAMPLES})
set_target_properties(DropCrowdSamples PROPERTIES POSITION_INDEPENDENT_CODE ON)

target_compile_definitions(DropCrowd PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_USE_OGGVORBIS=1
    JUCE_USE_FLAC=1)

target_link_libraries(DropCrowd
    PRIVATE
        DropCrowdSamples
    PUBLIC
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---- Tests and tools ----
option(DROPCROWD_BUILD_TOOLS "Build tests and the offline renderer" ON)
if(DROPCROWD_BUILD_TOOLS)
    add_executable(DetectorTests Tests/DetectorTests.cpp Source/DropDetector.cpp)

    juce_add_console_app(DropCrowdRender PRODUCT_NAME "DropCrowdRender")
    target_sources(DropCrowdRender PRIVATE tools/RenderMain.cpp)
    target_compile_definitions(DropCrowdRender PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(DropCrowdRender PRIVATE DropCrowd DropCrowdSamples)
endif()

if(DROPCROWD_BUILD_TOOLS)
    juce_add_console_app(DropCrowdSceneShot PRODUCT_NAME "DropCrowdSceneShot")
    target_sources(DropCrowdSceneShot PRIVATE tools/SceneShot.cpp Source/CrowdScene.cpp)
    target_compile_definitions(DropCrowdSceneShot PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(DropCrowdSceneShot PRIVATE juce::juce_gui_basics juce::juce_recommended_config_flags)
endif()
