cmake_minimum_required(VERSION 3.22)

# Build a universal (Apple Silicon + Intel) binary on macOS so Logic can load it natively.
if(APPLE AND NOT CMAKE_OSX_ARCHITECTURES)
    set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "" FORCE)
endif()
set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "Minimum macOS version")

project(Juniper6 VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# ---------------------------------------------------------------------------
# JUCE: use a local checkout if JUCE_PATH is given, otherwise download it.
#   cmake -B build -G Xcode -DJUCE_PATH=/path/to/JUCE
# ---------------------------------------------------------------------------
if(DEFINED JUCE_PATH)
    add_subdirectory(${JUCE_PATH} JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG        8.0.4
        GIT_SHALLOW    TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

if(APPLE)
    set(JUNIPER_FORMATS AU VST3 Standalone)
else()
    set(JUNIPER_FORMATS VST3 Standalone)
endif()

juce_add_plugin(Juniper6
    PRODUCT_NAME                "Juniper 6"
    COMPANY_NAME                "DR Audio"
    BUNDLE_ID                   com.draudio.juniper6
    PLUGIN_MANUFACTURER_CODE    Drau
    PLUGIN_CODE                 Jnp6
    FORMATS                     ${JUNIPER_FORMATS}
    IS_SYNTH                    TRUE
    NEEDS_MIDI_INPUT            TRUE
    NEEDS_MIDI_OUTPUT           FALSE
    IS_MIDI_EFFECT              FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    AU_MAIN_TYPE                kAudioUnitType_MusicDevice
    VST3_CATEGORIES             Instrument Synth
    COPY_PLUGIN_AFTER_BUILD     TRUE)   # installs to ~/Library/Audio/Plug-Ins/Components on macOS

set(JUNIPER_SOURCES
    Source/Params.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp
    Source/dsp/SynthEngine.cpp
    Source/arp/Arpeggiator.cpp
    Source/presets/FactoryPresets.cpp)

target_sources(Juniper6 PRIVATE ${JUNIPER_SOURCES})
target_include_directories(Juniper6 PRIVATE Source)

set(JUNIPER_DEFS
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_compile_definitions(Juniper6 PUBLIC ${JUNIPER_DEFS})

target_link_libraries(Juniper6
    PRIVATE
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Optional offline render tests (cmake -DJUNIPER_BUILD_TESTS=ON)
# ---------------------------------------------------------------------------
option(JUNIPER_BUILD_TESTS "Build the offline render test app" OFF)
if(JUNIPER_BUILD_TESTS)
    juce_add_console_app(Juniper6Tests PRODUCT_NAME "Juniper6Tests")
    target_sources(Juniper6Tests PRIVATE ${JUNIPER_SOURCES} Tests/RenderTests.cpp)
    target_include_directories(Juniper6Tests PRIVATE Source)
    target_compile_definitions(Juniper6Tests PRIVATE ${JUNIPER_DEFS}
        JucePlugin_Name="Juniper 6" JUNIPER_TESTS=1)
    target_link_libraries(Juniper6Tests PRIVATE
        juce::juce_audio_utils juce::juce_dsp juce::juce_recommended_config_flags)
endif()
