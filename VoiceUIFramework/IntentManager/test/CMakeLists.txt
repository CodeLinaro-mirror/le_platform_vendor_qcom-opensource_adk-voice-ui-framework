cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(VoiceUIIntentManagerTest LANGUAGES CXX)

include(../../../build/BuildDefaults.cmake)

add_executable(VoiceUIIntentManagerTestReceiver VoiceUIIntentManagerTestReceiver.cpp VoiceUIIntentManagerMockSender.cpp)
add_executable(VoiceUIIntentManagerTestSender VoiceUIIntentManagerTestSender.cpp VoiceUIIntentManagerMockReceiver.cpp)

target_include_directories(VoiceUIIntentManagerTestReceiver PUBLIC "${VoiceUIIntentManager_SOURCE_DIR}/include")
target_include_directories(VoiceUIIntentManagerTestReceiver PUBLIC
    "${VoiceUIIntentManager_SOURCE_DIR}/include"
    "${VoiceUIIntentManager_SOURCE_DIR}"
)

target_link_libraries(VoiceUIIntentManagerTestReceiver VoiceUIIntentManager gtest pthread)
target_link_libraries(VoiceUIIntentManagerTestSender VoiceUIIntentManager gtest pthread)

install (TARGETS VoiceUIIntentManagerTestReceiver DESTINATION bin)
install (TARGETS VoiceUIIntentManagerTestSender DESTINATION bin)
