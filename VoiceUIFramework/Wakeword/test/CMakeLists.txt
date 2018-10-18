cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(VoiceUIWakewordTest LANGUAGES CXX)

include(../../../build/BuildDefaults.cmake)

add_executable(VoiceUIWakewordTest VoiceUIWakewordTest.cpp)

target_include_directories(VoiceUIWakewordTest PUBLIC "${VoiceUIManager_SOURCE_DIR}/include")

target_link_libraries(VoiceUIWakewordTest Wakeword VoiceUIUtils gtest pthread)

install (TARGETS VoiceUIWakewordTest DESTINATION bin)
