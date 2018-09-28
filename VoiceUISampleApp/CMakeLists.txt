cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(VoiceUISampleApp LANGUAGES CXX)

include(../build/BuildDefaults.cmake)

add_executable(VoiceUISampleApp SampleApp.cpp)
target_include_directories(VoiceUISampleApp PUBLIC "${VoiceUIManager_SOURCE_DIR}/include")
target_link_libraries(VoiceUISampleApp VoiceUIManager)

   
install (TARGETS VoiceUISampleApp DESTINATION bin)
