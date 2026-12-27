cmake_minimum_required(VERSION 3.22)

if(APPLE)
    if(NOT CMAKE_OSX_DEPLOYMENT_TARGET)
        set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "macOS deployment target" FORCE)
    endif()
    if(NOT CMAKE_OSX_ARCHITECTURES)
        set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "Universal macOS architectures" FORCE)
    endif()
endif()

project(SlabScrew VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(SLAB_PRODUCT_NAME "Slab Screw" CACHE STRING "Plugin product name")
set(SLAB_COMPANY_NAME "Slab Audio" CACHE STRING "Company / manufacturer name")
set(SLAB_BUNDLE_ID "com.slabaudio.slabscrew" CACHE STRING "Plugin bundle identifier")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.15
    GIT_SHALLOW TRUE
)
FetchContent_MakeAvailable(JUCE)

# ---------------------------------------------------------------------------
# Inter 4.1 fonts — always produce BinaryData::InterRegular_ttf / Medium / SemiBold
# ---------------------------------------------------------------------------
set(SLAB_FONT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/Resources/Fonts")
set(SLAB_FONT_REGULAR "${SLAB_FONT_DIR}/InterRegular.ttf")
set(SLAB_FONT_MEDIUM  "${SLAB_FONT_DIR}/InterMedium.ttf")
set(SLAB_FONT_SEMIBOLD "${SLAB_FONT_DIR}/InterSemiBold.ttf")

if(NOT EXISTS "${SLAB_FONT_REGULAR}" OR NOT EXISTS "${SLAB_FONT_MEDIUM}" OR NOT EXISTS "${SLAB_FONT_SEMIBOLD}")
    message(STATUS "Inter 4.1 fonts missing — downloading fallback archive")
    set(SLAB_INTER_ZIP "${CMAKE_BINARY_DIR}/Inter-4.1.zip")
    set(SLAB_INTER_EXTRACT "${CMAKE_BINARY_DIR}/Inter-4.1")
    file(DOWNLOAD
        "https://github.com/rsms/inter/releases/download/v4.1/Inter-4.1.zip"
        "${SLAB_INTER_ZIP}"
        SHOW_PROGRESS
        STATUS SLAB_INTER_DL_STATUS
        TLS_VERIFY ON)
    list(GET SLAB_INTER_DL_STATUS 0 SLAB_INTER_DL_CODE)
    if(NOT SLAB_INTER_DL_CODE EQUAL 0)
        message(FATAL_ERROR "Failed to download Inter 4.1 fonts")
    endif()
    file(MAKE_DIRECTORY "${SLAB_FONT_DIR}")
    file(ARCHIVE_EXTRACT INPUT "${SLAB_INTER_ZIP}" DESTINATION "${SLAB_INTER_EXTRACT}")
    if(EXISTS "${SLAB_INTER_EXTRACT}/extras/ttf/Inter-Regular.ttf")
        file(COPY "${SLAB_INTER_EXTRACT}/extras/ttf/Inter-Regular.ttf" DESTINATION "${SLAB_FONT_DIR}")
        file(RENAME "${SLAB_FONT_DIR}/Inter-Regular.ttf" "${SLAB_FONT_REGULAR}")
    endif()
    if(EXISTS "${SLAB_INTER_EXTRACT}/extras/ttf/Inter-Medium.ttf")
        file(COPY "${SLAB_INTER_EXTRACT}/extras/ttf/Inter-Medium.ttf" DESTINATION "${SLAB_FONT_DIR}")
        file(RENAME "${SLAB_FONT_DIR}/Inter-Medium.ttf" "${SLAB_FONT_MEDIUM}")
    endif()
    if(EXISTS "${SLAB_INTER_EXTRACT}/extras/ttf/Inter-SemiBold.ttf")
        file(COPY "${SLAB_INTER_EXTRACT}/extras/ttf/Inter-SemiBold.ttf" DESTINATION "${SLAB_FONT_DIR}")
        file(RENAME "${SLAB_FONT_DIR}/Inter-SemiBold.ttf" "${SLAB_FONT_SEMIBOLD}")
    endif()
endif()

if(NOT EXISTS "${SLAB_FONT_REGULAR}" OR NOT EXISTS "${SLAB_FONT_MEDIUM}" OR NOT EXISTS "${SLAB_FONT_SEMIBOLD}")
    message(FATAL_ERROR "Inter fonts are required at Resources/Fonts/InterRegular.ttf, InterMedium.ttf, InterSemiBold.ttf")
endif()

juce_add_binary_data(SlabScrewFonts
    HEADER_NAME BinaryData.h
    NAMESPACE BinaryData
    SOURCES
        "${SLAB_FONT_REGULAR}"
        "${SLAB_FONT_MEDIUM}"
        "${SLAB_FONT_SEMIBOLD}")

set(SLAB_PLUGIN_FORMATS VST3 Standalone)
if(APPLE)
    list(APPEND SLAB_PLUGIN_FORMATS AU)
endif()

juce_add_plugin(SlabScrew
    COMPANY_NAME "${SLAB_COMPANY_NAME}"
    BUNDLE_ID "${SLAB_BUNDLE_ID}"
    PLUGIN_MANUFACTURER_CODE SlbA
    PLUGIN_CODE Slb2
    FORMATS ${SLAB_PLUGIN_FORMATS}
    PRODUCT_NAME "${SLAB_PRODUCT_NAME}"
    PLUGIN_NAME "${SLAB_PRODUCT_NAME}"
    DESCRIPTION "DJ Screw / Chopped and Screwed performance processor"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    AU_MAIN_TYPE kAudioUnitType_Effect
    VST3_CATEGORIES Fx
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

target_sources(SlabScrew
    PRIVATE
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Parameters.cpp
        Source/Dsp/TrackAnalyzer.cpp
        Source/Dsp/DeckEngine.cpp
        Source/Dsp/Mixer.cpp
        Source/Dsp/Effects.cpp
        Source/Ui/SlabLookAndFeel.cpp
        Source/Ui/VinylPlatter.cpp
        Source/Ui/WaveformView.cpp
        Source/Ui/XYPad.cpp
        Source/Ui/MeterBar.cpp)

target_include_directories(SlabScrew
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/Source/Dsp
        ${CMAKE_CURRENT_SOURCE_DIR}/Source/Ui)

target_compile_definitions(SlabScrew
    PUBLIC
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_VST3_CAN_REPLACE_VST2=0
        JUCE_DISPLAY_SPLASH_SCREEN=0
        JUCE_REPORT_APP_USAGE=0
        JUCE_USE_MP3AUDIOFORMAT=1
        JUCE_MODAL_LOOPS_PERMITTED=1
        SLAB_PRODUCT_NAME="${SLAB_PRODUCT_NAME}"
        SLAB_COMPANY_NAME="${SLAB_COMPANY_NAME}")

target_link_libraries(SlabScrew
    PRIVATE
        SlabScrewFonts
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Unit tests (Linux + macOS)
# ---------------------------------------------------------------------------
juce_add_console_app(SlabScrewTests PRODUCT_NAME "SlabScrewTests")
target_sources(SlabScrewTests
    PRIVATE
        Tests/DspTests.cpp
        Source/Parameters.cpp
        Source/Dsp/TrackAnalyzer.cpp
        Source/Dsp/DeckEngine.cpp
        Source/Dsp/Mixer.cpp
        Source/Dsp/Effects.cpp
        Source/PluginProcessor.cpp)
target_include_directories(SlabScrewTests
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/Source/Dsp)
target_compile_definitions(SlabScrewTests
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_STANDALONE_APPLICATION=0
        JucePlugin_Name="${SLAB_PRODUCT_NAME}"
        SLAB_HEADLESS_TESTS=1
        SLAB_PRODUCT_NAME="${SLAB_PRODUCT_NAME}"
        SLAB_COMPANY_NAME="${SLAB_COMPANY_NAME}")
target_link_libraries(SlabScrewTests
    PRIVATE
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

# ---------------------------------------------------------------------------
# Headless UI renderer
# ---------------------------------------------------------------------------
juce_add_console_app(SlabScrewRenderUi PRODUCT_NAME "SlabScrewRenderUi")
target_sources(SlabScrewRenderUi
    PRIVATE
        tools/RenderUi.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp
        Source/Parameters.cpp
        Source/Dsp/TrackAnalyzer.cpp
        Source/Dsp/DeckEngine.cpp
        Source/Dsp/Mixer.cpp
        Source/Dsp/Effects.cpp
        Source/Ui/SlabLookAndFeel.cpp
        Source/Ui/VinylPlatter.cpp
        Source/Ui/WaveformView.cpp
        Source/Ui/XYPad.cpp
        Source/Ui/MeterBar.cpp)
target_include_directories(SlabScrewRenderUi
    PRIVATE
        ${CMAKE_CURRENT_SOURCE_DIR}/Source
        ${CMAKE_CURRENT_SOURCE_DIR}/Source/Dsp
        ${CMAKE_CURRENT_SOURCE_DIR}/Source/Ui)
target_compile_definitions(SlabScrewRenderUi
    PRIVATE
        JUCE_WEB_BROWSER=0
        JUCE_USE_CURL=0
        JUCE_MODAL_LOOPS_PERMITTED=1
        JUCE_USE_MP3AUDIOFORMAT=1
        JucePlugin_Name="${SLAB_PRODUCT_NAME}"
        SLAB_HEADLESS_RENDER=1
        SLAB_PRODUCT_NAME="${SLAB_PRODUCT_NAME}"
        SLAB_COMPANY_NAME="${SLAB_COMPANY_NAME}")
target_link_libraries(SlabScrewRenderUi
    PRIVATE
        SlabScrewFonts
        juce::juce_audio_utils
        juce::juce_audio_processors
        juce::juce_dsp
        juce::juce_gui_extra
        juce::juce_recommended_config_flags
        juce::juce_recommended_warning_flags)

enable_testing()
add_test(NAME SlabScrewDspTests COMMAND SlabScrewTests)
