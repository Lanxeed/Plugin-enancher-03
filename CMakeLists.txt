cmake_minimum_required(VERSION 3.22)

project(DISTRAX03 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

if(MSVC)
    add_compile_options(/utf-8 /W3 /permissive- /Zc:__cplusplus)
    add_compile_definitions(_CRT_SECURE_NO_WARNINGS NOMINMAX)
endif()

include(FetchContent)
FetchContent_Declare(
    juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.18-security
    GIT_SHALLOW    TRUE
)
FetchContent_MakeAvailable(juce)

set(DISTRAX_SOURCES
    Source/DistraxEngine.cpp
    Source/PresetManager.cpp
    Source/PluginProcessor.cpp
    Source/DistraxLookAndFeel.cpp
    Source/PluginEditor.cpp
)

juce_add_plugin(Distrax03
    COMPANY_NAME "Lorenzo Innocente"
    BUNDLE_ID com.lorenzoinnocente.distrax03
    PLUGIN_MANUFACTURER_CODE LInn
    PLUGIN_CODE Ds03
    FORMATS VST3 Standalone
    PRODUCT_NAME "DISTRAX 03"
    PLUGIN_NAME "DISTRAX 03"
    DESCRIPTION "Stem restoration and analog enhancer for AI-separated tracks"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    VST3_CATEGORIES Fx Restoration
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE
)

target_sources(Distrax03 PRIVATE ${DISTRAX_SOURCES})

target_compile_definitions(Distrax03
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_REPORT_APP_USAGE=0
)

target_link_libraries(Distrax03
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags
    PUBLIC
        juce::juce_recommended_config_flags
)

add_executable(DistraxTests
    Tests/DspTests.cpp
    ${DISTRAX_SOURCES}
)

target_include_directories(DistraxTests PRIVATE Source)

target_compile_definitions(DistraxTests
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_MODAL_LOOPS_PERMITTED=1
        DISTRAX_UNIT_TEST=1
)

target_link_libraries(DistraxTests
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
)

add_executable(DistraxAudioHarness
    Tests/AudioHarness.cpp
    ${DISTRAX_SOURCES}
)

target_include_directories(DistraxAudioHarness PRIVATE Source)

target_compile_definitions(DistraxAudioHarness
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_MODAL_LOOPS_PERMITTED=1
)

target_link_libraries(DistraxAudioHarness
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_formats
        juce::juce_dsp
        juce::juce_recommended_config_flags
)

add_executable(DistraxSnapshot
    Tools/UiSnapshot.cpp
    ${DISTRAX_SOURCES}
)

target_include_directories(DistraxSnapshot PRIVATE Source)

target_compile_definitions(DistraxSnapshot
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_MODAL_LOOPS_PERMITTED=1
)

target_link_libraries(DistraxSnapshot
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
        juce::juce_recommended_config_flags
)

if(MSVC)
    target_compile_options(Distrax03 PRIVATE /W3)
    target_compile_options(DistraxTests PRIVATE /W3)
    target_compile_options(DistraxSnapshot PRIVATE /W3)
    target_compile_options(DistraxAudioHarness PRIVATE /W3)
endif()
