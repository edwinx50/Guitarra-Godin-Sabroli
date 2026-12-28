cmake_minimum_required(VERSION 3.22)
project(GuitarraGodinSabroli VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>") # sin redistribuibles
if(MSVC)
    add_compile_options(/utf-8)
endif()

# JUCE: use -DJUCE_DIR=ruta para una copia local; si no, se descarga de GitHub.
if(JUCE_DIR)
    set(JUCE_SOURCE "${JUCE_DIR}")
else()
    include(FetchContent)
    FetchContent_Declare(juce_src GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                         GIT_TAG 8.0.8 GIT_SHALLOW TRUE SOURCE_SUBDIR no-add)
    FetchContent_MakeAvailable(juce_src)
    set(JUCE_SOURCE "${juce_src_SOURCE_DIR}")
endif()
include(cmake/patch_juce_utf8.cmake)
add_subdirectory("${JUCE_SOURCE}" "${CMAKE_BINARY_DIR}/juce" EXCLUDE_FROM_ALL)

juce_add_plugin(GodinSabroli
    PRODUCT_NAME "Guitarra Godin Sabroli"     # nombre de archivo (sin tilde)
    PLUGIN_NAME "Guitarra Godin Sábroli"      # nombre que muestra el DAW
    COMPANY_NAME "Sabroli"
    PLUGIN_MANUFACTURER_CODE Sbrl
    PLUGIN_CODE Ggsb
    BUNDLE_ID com.sabroli.guitarragodin
    FORMATS VST3
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    VST3_CATEGORIES Instrument Synth
    COPY_PLUGIN_AFTER_BUILD FALSE)

juce_add_binary_data(SabroliAssets SOURCES Resources/stage.png Resources/brand.png)
set_target_properties(SabroliAssets PROPERTIES POSITION_INDEPENDENT_CODE TRUE)

target_sources(GodinSabroli PRIVATE
    Source/PluginProcessor.cpp
    Source/Engine/GuitarEngine.cpp
    Source/Engine/Effects.cpp
    Source/Presets/FactoryPresets.cpp
    Source/UI/Keyboard.cpp
    Source/UI/PluginEditor.cpp)

target_compile_definitions(GodinSabroli PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_USE_XRANDR=0 JUCE_USE_XINERAMA=0 JUCE_USE_XCURSOR=0 JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(GodinSabroli
    PRIVATE SabroliAssets juce::juce_audio_processors juce::juce_audio_basics juce::juce_gui_basics
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)

option(SABROLI_TESTS "Compilar las pruebas automaticas" OFF)
if(SABROLI_TESTS)
    add_executable(SabroliTests Tests/Tests.cpp)
    target_link_libraries(SabroliTests PRIVATE GodinSabroli)
    target_compile_definitions(SabroliTests PRIVATE $<TARGET_PROPERTY:GodinSabroli,COMPILE_DEFINITIONS>)
    target_include_directories(SabroliTests PRIVATE $<TARGET_PROPERTY:GodinSabroli,INCLUDE_DIRECTORIES>)
endif()
