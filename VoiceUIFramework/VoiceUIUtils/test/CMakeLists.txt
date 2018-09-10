cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(VoiceUIConfigTest LANGUAGES CXX)

include(../../../build/BuildDefaults.cmake)

add_executable(VoiceUIConfigTest VoiceUIConfigTest.cpp)

target_include_directories(VoiceUIConfigTest PUBLIC "${VoiceUIUtils_SOURCE_DIR}/include")

target_link_libraries(VoiceUIConfigTest VoiceUIManager VoiceUIUtils gtest pthread)

install (TARGETS VoiceUIConfigTest DESTINATION bin)
