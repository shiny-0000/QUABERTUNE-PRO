cmake_minimum_required(VERSION 3.22)
project(QuebertunePro VERSION 1.0.0 LANGUAGES C CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

# Pass -DJUCE_PATH=C:/path/to/JUCE to use a local copy; otherwise it is downloaded.
if(JUCE_PATH)
    add_subdirectory("${JUCE_PATH}" JUCE)
else()
    include(FetchContent)
    FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git
                              GIT_TAG 8.0.4 GIT_SHALLOW TRUE)
    FetchContent_MakeAvailable(JUCE)
endif()

juce_add_plugin(Quebertune
    PRODUCT_NAME "Quebertune Pro"
    COMPANY_NAME "Quebertune"
    PLUGIN_MANUFACTURER_CODE Qbrt
    PLUGIN_CODE Qtpr
    FORMATS VST3
    VST3_CATEGORIES Fx "Pitch Shift")

target_sources(Quebertune PRIVATE Source/PluginProcessor.cpp Source/PluginEditor.cpp)
target_compile_definitions(Quebertune PUBLIC
    JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_DISPLAY_SPLASH_SCREEN=0)
target_link_libraries(Quebertune
    PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_lto_flags
           juce::juce_recommended_warning_flags)
