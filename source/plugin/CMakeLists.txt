include(FetchContent)

# HH_JUCE_PATH points at an existing JUCE checkout, which saves the download.
set(HH_JUCE_PATH "" CACHE PATH "Use this JUCE checkout instead of downloading")
if(HH_JUCE_PATH)
    add_subdirectory("${HH_JUCE_PATH}" "${CMAKE_BINARY_DIR}/JUCE" EXCLUDE_FROM_ALL)
else()
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.4
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(HH_FORMATS AU VST3)
else()
    set(HH_FORMATS VST3)   # only to test on
endif()

juce_add_plugin(HearHear
    PRODUCT_NAME "Hear Hear"
    COMPANY_NAME "Hiccup Audio"
    BUNDLE_ID com.hiccupaudio.hearhear
    PLUGIN_MANUFACTURER_CODE Hicc
    PLUGIN_CODE HrHr
    FORMATS ${HH_FORMATS}
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS TRUE
    COPY_PLUGIN_AFTER_BUILD FALSE
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE
    VST3_CATEGORIES Fx Delay
    AU_MAIN_TYPE kAudioUnitType_Effect)

hiccup_add_fonts(HhAssets NAMESPACE HhData)

target_sources(HearHear PRIVATE PluginProcessor.cpp PluginEditor.cpp Controls.cpp)

target_compile_definitions(HearHear PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_REPORT_APP_USAGE=0)

if(UNIX AND NOT APPLE)
    target_compile_definitions(HearHear PUBLIC
        JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_USE_XINPUT=0 JUCE_USE_XRENDER=0 JUCE_JACK=0 JUCE_ALSA=0)
endif()

target_link_libraries(HearHear
    PRIVATE
        hh_engine
        HhAssets
        juce::juce_audio_processors
        juce::juce_gui_basics
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# The tests link the plug-in's own objects, so what ships is what is tested.
add_executable(hh_plugin_tests ${CMAKE_SOURCE_DIR}/tests/plugin_tests.cpp)
target_include_directories(hh_plugin_tests PRIVATE ${CMAKE_CURRENT_SOURCE_DIR} $<TARGET_PROPERTY:HearHear,INCLUDE_DIRECTORIES>)
target_compile_definitions(hh_plugin_tests PRIVATE $<TARGET_PROPERTY:HearHear,COMPILE_DEFINITIONS>)
target_link_libraries(hh_plugin_tests PRIVATE HearHear hh_engine HhAssets)
add_test(NAME plugin COMMAND hh_plugin_tests)
