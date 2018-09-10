cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(VoiceUIAudioRecorderTest LANGUAGES CXX)

include(../../../build/BuildDefaults.cmake)

add_executable(VoiceUIAudioRecorderTest VoiceUIAudioRecorderTest.cpp)

target_include_directories(VoiceUIAudioRecorderTest PUBLIC "${VoiceUIAudioRecorderTest_SOURCE_DIR}/include")

target_link_libraries(VoiceUIAudioRecorderTest VoiceUIAudioRecorder VoiceUIUtils gtest pthread)

install (TARGETS VoiceUIAudioRecorderTest DESTINATION bin)
