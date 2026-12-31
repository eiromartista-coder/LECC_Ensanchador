cmake_minimum_required(VERSION 3.22)
project(LECC VERSION 1.0.0 LANGUAGES C CXX)
set(CMAKE_CXX_STANDARD 17)
include(FetchContent)
FetchContent_Declare(JUCE GIT_REPOSITORY https://github.com/juce-framework/JUCE.git GIT_TAG 8.0.4)
FetchContent_MakeAvailable(JUCE)
juce_add_plugin(LECC
    COMPANY_NAME "LECC" PLUGIN_MANUFACTURER_CODE Lecc PLUGIN_CODE Widn
    FORMATS VST3 PRODUCT_NAME "LECC" VST3_CATEGORIES Fx Spatial)
juce_generate_juce_header(LECC)
target_sources(LECC PRIVATE Source/Plugin.cpp)
target_compile_definitions(LECC PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(LECC PRIVATE juce::juce_audio_utils
    PUBLIC juce::juce_recommended_config_flags juce::juce_recommended_warning_flags)
