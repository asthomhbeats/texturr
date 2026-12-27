cmake_minimum_required(VERSION 3.22)

# Deben definirse antes de project(): binario universal (Intel + Apple Silicon)
set(CMAKE_OSX_ARCHITECTURES "x86_64;arm64" CACHE STRING "Arquitecturas macOS")
set(CMAKE_OSX_DEPLOYMENT_TARGET "10.15" CACHE STRING "macOS minimo")

project(texturr VERSION 0.8.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Runtime estatico en Windows: el plugin no depende del redistribuible de VC++
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(CTest)

# Motor DSP sin dependencias de JUCE, para poder probarlo aislado
add_library(texturr_dsp STATIC Source/dsp/GrainEngine.cpp)
set_target_properties(texturr_dsp PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_include_directories(texturr_dsp PUBLIC Source)

if(BUILD_TESTING)
    add_executable(texturr_tests Tests/EngineTests.cpp)
    target_link_libraries(texturr_tests PRIVATE texturr_dsp)
    add_test(NAME engine COMMAND texturr_tests)
endif()

include(FetchContent)
FetchContent_Declare(JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG        8.0.13
    GIT_SHALLOW    TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(texturr
    COMPANY_NAME "AsthomHB"
    BUNDLE_ID com.asthomhb.texturr
    PLUGIN_MANUFACTURER_CODE Asth
    PLUGIN_CODE Txtr
    FORMATS VST3
    PRODUCT_NAME "texturr"
    IS_SYNTH FALSE
    NEEDS_MIDI_INPUT FALSE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Fx
    COPY_PLUGIN_AFTER_BUILD FALSE)

target_sources(texturr PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)

target_compile_definitions(texturr PUBLIC
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0)

target_link_libraries(texturr
    PRIVATE
        texturr_dsp
        juce::juce_audio_utils
        juce::juce_gui_extra
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Prueba de presets y captura de la interfaz (solo desarrollo)
option(TEXTURR_SNAPSHOT "Compilar la herramienta de captura" OFF)
if(TEXTURR_SNAPSHOT)
    juce_add_console_app(texturr_snapshot PRODUCT_NAME "texturr_snapshot")
    target_sources(texturr_snapshot PRIVATE Tests/Snapshot.cpp)
    target_include_directories(texturr_snapshot PRIVATE Source
        $<TARGET_PROPERTY:texturr,INCLUDE_DIRECTORIES>)
    target_compile_definitions(texturr_snapshot PRIVATE
        JUCE_MODAL_LOOPS_PERMITTED=1
        $<TARGET_PROPERTY:texturr,COMPILE_DEFINITIONS>)
    target_link_libraries(texturr_snapshot PRIVATE texturr texturr_dsp juce::juce_audio_utils)
endif()
