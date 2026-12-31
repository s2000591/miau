cmake_minimum_required(VERSION 3.22)
project(Miau VERSION 0.8.0)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
# Staattinen MSVC-ajonaikainen kirjasto: Visual C++ -uudelleenjakelupakettia ei tarvita
set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>")

include(FetchContent)
FetchContent_Declare(
    JUCE
    GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
    GIT_TAG 8.0.17-security
    GIT_SHALLOW TRUE)
FetchContent_MakeAvailable(JUCE)

juce_add_plugin(Miau
    COMPANY_NAME "Attic Workshop"
    PRODUCT_NAME "Miau"
    IS_SYNTH TRUE
    NEEDS_MIDI_INPUT TRUE
    NEEDS_MIDI_OUTPUT FALSE
    IS_MIDI_EFFECT FALSE
    EDITOR_WANTS_KEYBOARD_FOCUS FALSE
    COPY_PLUGIN_AFTER_BUILD FALSE
    PLUGIN_MANUFACTURER_CODE S2k5
    PLUGIN_CODE Miu1
    VST3_CATEGORIES Instrument Synth
    FORMATS VST3 Standalone)

target_sources(Miau PRIVATE
    Source/PluginProcessor.cpp
    Source/PluginEditor.cpp)
target_include_directories(Miau PRIVATE lib/kirjasto/include)

target_compile_definitions(Miau PUBLIC
    MI_VERSION="${PROJECT_VERSION}"
    JUCE_WEB_BROWSER=0
    JUCE_USE_CURL=0
    JUCE_VST3_CAN_REPLACE_VST2=0
    JUCE_DISPLAY_SPLASH_SCREEN=0)

target_link_libraries(Miau
    PRIVATE
        juce::juce_audio_utils
    PUBLIC
        juce::juce_recommended_config_flags
        juce::juce_recommended_lto_flags
        juce::juce_recommended_warning_flags)

# Testi: presettien renderöinti pluginin läpi + kuva käyttöliittymästä
option(MI_BUILD_TESTS "Build offline render test" OFF)
if(MI_BUILD_TESTS)
    juce_add_console_app(RenderTest PRODUCT_NAME "RenderTest")
    target_sources(RenderTest PRIVATE
        tests/RenderTest.cpp
        Source/PluginProcessor.cpp
        Source/PluginEditor.cpp)
    target_include_directories(RenderTest PRIVATE Source lib/kirjasto/include)
    target_compile_definitions(RenderTest PRIVATE
        JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 MI_NO_PLUGIN_ENTRY=1 MI_VERSION="${PROJECT_VERSION}")
    target_link_libraries(RenderTest PRIVATE
        juce::juce_audio_utils
        juce::juce_recommended_config_flags)
endif()

# Demorenderöijä ilman JUCEa (tools/render.cpp): cmake -B build -DMI_BUILD_TOOLS=ON
option(MI_BUILD_TOOLS "Build the JUCE-free demo renderer" OFF)
if(MI_BUILD_TOOLS)
    add_executable(MiauRender tools/render.cpp)
endif()
