cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(VoiceUIIntentManager LANGUAGES CXX)

include(../../build/BuildDefaults.cmake)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -Wl,--no-as-needed -lpthread")

add_subdirectory("src")
#TODO: FIX tests touse protobuffers
#if(BUILD_TARGET_UNIT_TESTS)
    #add_subdirectory("test")
#endif(BUILD_TARGET_UNIT_TESTS)
