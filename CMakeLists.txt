cmake_minimum_required(VERSION 3.22)
project(STRINX VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

include(FetchContent)
FetchContent_Declare(juce
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.4
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(juce)

# Grabaciones reales (FLAC) y fotos: se incrustan en el plugin (no hay archivos externos que instalar)
file(GLOB STRINX_ASSETS CONFIGURE_DEPENDS "${CMAKE_CURRENT_SOURCE_DIR}/Assets/*.flac" "${CMAKE_CURRENT_SOURCE_DIR}/Assets/*.png")
juce_add_binary_data(StrinxAssets SOURCES ${STRINX_ASSETS})

juce_add_plugin(STRINX
    COMPANY_NAME "TapeLab"
    PLUGIN_MANUFACTURER_CODE Tlab
    PLUGIN_CODE Strx
    FORMATS VST3
    PRODUCT_NAME "STRINX"
    VERSION 1.0.0
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Instrument Sampler
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(STRINX PRIVATE
    Source/Core.cpp
    Source/FxRack.cpp
    Source/Profile.cpp
    Source/Overlays.cpp
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)

target_compile_definitions(STRINX PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0
    JUCE_PLUGINHOST_VST3=1)

target_link_libraries(STRINX
    PRIVATE
        StrinxAssets
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)
