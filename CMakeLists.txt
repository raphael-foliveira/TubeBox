cmake_minimum_required(VERSION 3.22)
project(TubeBox VERSION 1.8.0 LANGUAGES C CXX)
find_package(JUCE CONFIG REQUIRED)
juce_add_plugin(TubeBox
    COMPANY_NAME "DundasDSP"
    BUNDLE_ID "audio.tubebox.processor"
    PLUGIN_MANUFACTURER_CODE TbxA
    PLUGIN_CODE TbX1
    FORMATS VST3
    PRODUCT_NAME "TubeBox"
    VST3_CATEGORIES Fx Distortion
    COPY_PLUGIN_AFTER_BUILD FALSE)
target_sources(TubeBox PRIVATE Source/TubeBox.cpp)
target_compile_features(TubeBox PRIVATE cxx_std_17)
target_compile_definitions(TubeBox PUBLIC JUCE_WEB_BROWSER=0 JUCE_USE_CURL=0 JUCE_VST3_CAN_REPLACE_VST2=0)
target_link_libraries(TubeBox PRIVATE juce::juce_audio_processors PUBLIC juce::juce_recommended_config_flags)
if(MSVC)
  target_compile_options(TubeBox PRIVATE /utf-8 /MP4)
endif()

option(TUBEBOX_BUILD_TESTS "Build the offscreen editor and DSP checks" OFF)
if(TUBEBOX_BUILD_TESTS)
    enable_testing()
    add_executable(TubeBoxVoicingTests Tests/VoicingTests.cpp)
    target_compile_features(TubeBoxVoicingTests PRIVATE cxx_std_17)
    add_test(NAME TubeBoxVoicing COMMAND TubeBoxVoicingTests)
    add_executable(TubeBoxAutoGainTests Tests/AutoGainTests.cpp)
    target_compile_features(TubeBoxAutoGainTests PRIVATE cxx_std_17)
    add_test(NAME TubeBoxAutoGain COMMAND TubeBoxAutoGainTests)
    add_executable(TubeBoxFirTests Tests/FirTests.cpp)
    target_compile_features(TubeBoxFirTests PRIVATE cxx_std_17)
    add_test(NAME TubeBoxFir COMMAND TubeBoxFirTests)
    add_executable(TubeBoxFirBench Tests/FirBenchmark.cpp)
    target_compile_features(TubeBoxFirBench PRIVATE cxx_std_17)
    add_executable(TubeBoxFirBenchScalar Tests/FirBenchmark.cpp)
    target_compile_features(TubeBoxFirBenchScalar PRIVATE cxx_std_17)
    target_compile_definitions(TubeBoxFirBenchScalar PRIVATE TUBEBOX_FORCE_SCALAR_FIR)
    add_test(NAME TubeBoxFirRender
        COMMAND ${CMAKE_COMMAND}
        -DSIMD=$<TARGET_FILE:TubeBoxFirBench>
        -DSCALAR=$<TARGET_FILE:TubeBoxFirBenchScalar>
        -P ${CMAKE_CURRENT_SOURCE_DIR}/Tests/CompareFirRenders.cmake)
    add_executable(TubeBoxTests Tests/PanelTests.cpp)
    target_compile_features(TubeBoxTests PRIVATE cxx_std_17)
    target_include_directories(TubeBoxTests PRIVATE "$<TARGET_PROPERTY:TubeBox,INCLUDE_DIRECTORIES>")
    target_compile_definitions(TubeBoxTests PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(TubeBoxTests PRIVATE TubeBox)
    add_executable(TubeBoxBench EXCLUDE_FROM_ALL Tests/Benchmark.cpp)
    target_compile_features(TubeBoxBench PRIVATE cxx_std_17)
    target_include_directories(TubeBoxBench PRIVATE "$<TARGET_PROPERTY:TubeBox,INCLUDE_DIRECTORIES>")
    target_compile_definitions(TubeBoxBench PRIVATE JUCE_GLOBAL_MODULE_SETTINGS_INCLUDED=1)
    target_link_libraries(TubeBoxBench PRIVATE TubeBox)
    add_test(NAME TubeBoxPanel COMMAND TubeBoxTests)
endif()
