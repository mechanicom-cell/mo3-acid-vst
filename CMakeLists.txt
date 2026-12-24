cmake_minimum_required(VERSION 3.22)

if(APPLE)
    if(NOT DEFINED CMAKE_OSX_DEPLOYMENT_TARGET OR CMAKE_OSX_DEPLOYMENT_TARGET STREQUAL "")
        set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS deployment version")
    endif()
    if(NOT DEFINED CMAKE_OSX_ARCHITECTURES OR CMAKE_OSX_ARCHITECTURES STREQUAL "")
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal macOS binary (Apple Silicon + Intel)")
    endif()
endif()

project(TD3MO_VST VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

add_subdirectory(third_party/JUCE)

set(TD3MO_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND TD3MO_FORMATS AU)
endif()

juce_add_plugin(TD3MO
    COMPANY_NAME "Antigravity Audio"
    BUNDLE_ID "com.antigravityaudio.td3mo"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE AgAv
    PLUGIN_CODE Mo3A
    FORMATS ${TD3MO_FORMATS}
    PRODUCT_NAME "MO-3 ACID"
    VST3_CATEGORIES "Instrument" "Synth"
)

target_sources(TD3MO PRIVATE
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
)

target_include_directories(TD3MO PRIVATE src)

target_compile_definitions(TD3MO PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(TD3MO PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_extra
    juce::juce_recommended_config_flags
    juce::juce_recommended_lto_flags
    juce::juce_recommended_warning_flags
)

# Verification & Snapshot Harness (runs DSP unit tests, renders demo WAV, and snapshots the GUI)
juce_add_console_app(td3mo_verify PRODUCT_NAME "td3mo_verify")

target_sources(td3mo_verify PRIVATE
    tests/verify_td3mo.cpp
    src/PluginProcessor.cpp
    src/PluginEditor.cpp
)

target_include_directories(td3mo_verify PRIVATE src)

target_compile_definitions(td3mo_verify PRIVATE
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
)

target_link_libraries(td3mo_verify PRIVATE
    juce::juce_audio_utils
    juce::juce_audio_processors
    juce::juce_gui_extra
    juce::juce_audio_formats
    juce::juce_recommended_config_flags
)
