cmake_minimum_required(VERSION 3.22)
project(MIC_PREAMP_EMULATOR VERSION 0.2.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Bruk en lokal JUCE-kopi med -DJUCE_SOURCE_DIR=/sti/til/JUCE, ellers hentes JUCE fra GitHub.
set(JUCE_SOURCE_DIR "" CACHE PATH "Lokal JUCE-kildekode (valgfri)")
if(JUCE_SOURCE_DIR)
    add_subdirectory(${JUCE_SOURCE_DIR} ${CMAKE_BINARY_DIR}/JUCE EXCLUDE_FROM_ALL)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE
        GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
        GIT_TAG 9.0.7
        GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

option(MPE_BUILD_TESTS "Bygg DSP-testene" ON)

# Mikrofonprofilene (JSON) bygges inn i binærfilen.
file(GLOB MPE_PROFILE_FILES CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/profiles/source/*.json
    ${CMAKE_CURRENT_SOURCE_DIR}/profiles/target/*.json
    ${CMAKE_CURRENT_SOURCE_DIR}/profiles/preamp/*.json)
juce_add_binary_data(mpe_profiles SOURCES ${MPE_PROFILE_FILES})

# DSP-kjernen er felles for plugin og tester.
add_library(mpe_dsp INTERFACE)
target_include_directories(mpe_dsp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src)
target_sources(mpe_dsp INTERFACE ${CMAKE_CURRENT_SOURCE_DIR}/src/dsp/Profiles.cpp)
target_link_libraries(mpe_dsp INTERFACE mpe_profiles)

juce_add_plugin(MicPreampEmulator
    COMPANY_NAME "ARTINOD"
    BUNDLE_ID com.artinod.micpreampemulator
    PLUGIN_MANUFACTURER_CODE Artn
    PLUGIN_CODE Mpe1
    FORMATS AU VST3 Standalone
    PRODUCT_NAME "Mic Preamp Emulator"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    NEEDS_WEB_BROWSER FALSE
    NEEDS_CURL FALSE)

juce_add_binary_data(mpe_brand HEADER_NAME BrandData.h NAMESPACE BrandData SOURCES
    assets/brand/artinod-on-dark.svg
    assets/brand/artinod-a-on-dark.svg)

target_sources(MicPreampEmulator PRIVATE
    src/PluginProcessor.cpp
    src/ui/PluginEditor.cpp)

target_compile_definitions(MicPreampEmulator PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(MicPreampEmulator
    PRIVATE
        mpe_dsp
        mpe_brand
        juce::juce_audio_utils
        juce::juce_dsp
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

if(MPE_BUILD_TESTS)
    enable_testing()
    juce_add_console_app(DspTests PRODUCT_NAME "DspTests")
    target_sources(DspTests PRIVATE tests/DspTests.cpp)
    target_compile_definitions(DspTests PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(DspTests
        PRIVATE
            mpe_dsp
            juce::juce_dsp
            juce::juce_audio_basics
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
    add_test(NAME DspTests COMMAND DspTests)

    # Offline-rendering av lydfiler gjennom kjeden (lytteeksempler, sammenligning med ekte opptak).
    juce_add_console_app(MpeRender PRODUCT_NAME "MpeRender")
    target_sources(MpeRender PRIVATE tools/render/Render.cpp)
    target_compile_definitions(MpeRender PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(MpeRender
        PRIVATE
            mpe_dsp
            juce::juce_dsp
            juce::juce_audio_formats
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)

    # Draws all mic and preamp artwork to PNG files for review.
    juce_add_console_app(MpeGallery PRODUCT_NAME "MpeGallery")
    target_sources(MpeGallery PRIVATE tools/gallery/Gallery.cpp)
    target_compile_definitions(MpeGallery PRIVATE JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
    target_link_libraries(MpeGallery
        PRIVATE
            mpe_dsp
            juce::juce_gui_basics
        PUBLIC
            juce::juce_recommended_config_flags
            juce::juce_recommended_warning_flags)
endif()
