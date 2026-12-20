juce_add_plugin(KeyDrop
    PRODUCT_NAME "KeyDrop"
    COMPANY_NAME "KeyDrop"
    BUNDLE_ID "com.keydrop.keydrop"
    PLUGIN_MANUFACTURER_CODE Kydr
    PLUGIN_CODE Kdrp
    FORMATS VST3 AU Standalone
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Instrument Tools
    AU_MAIN_TYPE kAudioUnitType_MusicDevice)

target_sources(KeyDrop PRIVATE
    PluginProcessor.cpp
    PluginEditor.cpp
    WavExport.cpp)

target_compile_definitions(KeyDrop PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(KeyDrop
    PRIVATE
        keydrop_core
        juce::juce_audio_utils
        juce::juce_audio_formats
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Headless end-to-end check: loads WAVs through the real processor, re-keys, exports, snapshots the UI.
option(KEYDROP_BUILD_E2E "Build the headless end-to-end checker" OFF)
if(KEYDROP_BUILD_E2E)
    add_executable(keydrop_e2e ${CMAKE_SOURCE_DIR}/tools/e2e.cpp)
    target_include_directories(keydrop_e2e PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} ${CMAKE_SOURCE_DIR}/tests)
    target_include_directories(keydrop_e2e PRIVATE $<TARGET_PROPERTY:KeyDrop,INCLUDE_DIRECTORIES>)
    target_compile_definitions(keydrop_e2e PRIVATE $<TARGET_PROPERTY:KeyDrop,COMPILE_DEFINITIONS>)
    target_link_libraries(keydrop_e2e PRIVATE KeyDrop keydrop_core)
endif()
