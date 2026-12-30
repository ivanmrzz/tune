cmake_minimum_required(VERSION 3.22)
project(AfinaVox VERSION 1.0.0)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(juce GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(juce)
juce_add_plugin(AfinaVox FORMATS VST3 Standalone PRODUCT_NAME "AfinaVox"
    PLUGIN_MANUFACTURER_CODE Afna PLUGIN_CODE Avox
    MICROPHONE_PERMISSION_ENABLED TRUE)
target_sources(AfinaVox PRIVATE Source/Plugin.cpp)
target_compile_definitions(AfinaVox PUBLIC JUCE_VST3_CAN_REPLACE_VST2=0 JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0)
target_link_libraries(AfinaVox PRIVATE juce::juce_audio_utils PUBLIC juce::juce_recommended_config_flags)
