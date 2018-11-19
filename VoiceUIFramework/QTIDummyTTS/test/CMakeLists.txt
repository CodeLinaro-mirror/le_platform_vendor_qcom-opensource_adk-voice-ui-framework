cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(VoiceUIDummyTTSTest LANGUAGES CXX)

include(../../../build/BuildDefaults.cmake)

add_executable(VoiceUIDummyTTSTest QTIDummyTTSTest.cpp)

target_include_directories(VoiceUIDummyTTSTest PUBLIC
	"${VoiceUIUtils_SOURCE_DIR}/include"
	"${VoiceUIClient_SOURCE_DIR}/ModularSolution/include"
)

target_link_libraries(VoiceUIDummyTTSTest QTIDummyTTS gtest pthread)

install (TARGETS VoiceUIDummyTTSTest DESTINATION bin)

