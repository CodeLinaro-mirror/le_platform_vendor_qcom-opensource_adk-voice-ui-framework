cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(VoiceUIManagerTest LANGUAGES CXX)

include(../../../build/BuildDefaults.cmake)

add_executable(VoiceUIManagerTest VoiceUIManagerTest.cpp)

target_include_directories(VoiceUIManagerTest PUBLIC "${VoiceUIManager_SOURCE_DIR}/include")

target_link_libraries(VoiceUIManagerTest VoiceUIManager VoiceUIClient VoiceUIIntentManager VoiceUIAudioRecorder Wakeword VoiceUIUtils gtest pthread)

install (TARGETS VoiceUIManagerTest DESTINATION bin)
