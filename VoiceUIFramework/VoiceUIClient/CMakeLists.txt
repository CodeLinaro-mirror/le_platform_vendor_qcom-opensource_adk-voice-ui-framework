cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(VoiceUIClient)

include(../../build/BuildDefaults.cmake)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -Wl,--no-as-needed -lpthread")

find_package(Threads REQUIRED)

set(
    BASE_CLIENT_SOURCE_FILES
    BaseSolution/src/BaseVoiceUIClient.cpp 
    BaseSolution/src/BaseClientManager.cpp
    )

set(
    FULL_CLIENT_SOURCE_FILES
    FullSolution/src/FullClientManager.cpp
    FullSolution/src/FullVoiceUIClient.cpp
    )

set(
    MODULAR_CLIENT_SOURCE_FILES
    ModularSolution/src/ModularClientManager.cpp
    ModularSolution/src/ModularVoiceUIClient.cpp
    ModularSolution/src/ModularAudioRecorderObserver.cpp
    ModularSolution/src/ModularWakeWordObserver.cpp
    )

if(BUILD_MODULAR_CLIENT AND BUILD_AVS)
add_library(VoiceUIClient SHARED ${BASE_CLIENT_SOURCE_FILES} ${FULL_CLIENT_SOURCE_FILES} ${MODULAR_CLIENT_SOURCE_FILES})
elseif(BUILD_MODULAR_CLIENT)
add_library(VoiceUIClient SHARED ${BASE_CLIENT_SOURCE_FILES} ${MODULAR_CLIENT_SOURCE_FILES})
else(BUILD_AVS)
add_library(VoiceUIClient SHARED ${BASE_CLIENT_SOURCE_FILES} ${FULL_CLIENT_SOURCE_FILES})
endif(BUILD_AVS)


target_include_directories(VoiceUIClient PUBLIC
    "${VoiceUIClient_SOURCE_DIR}/BaseSolution/include"
    "${VoiceUIClient_SOURCE_DIR}/FullSolution/include"
    "${VoiceUIClient_SOURCE_DIR}/ModularSolution/include"
    )

target_link_libraries(VoiceUIClient ${CMAKE_THREAD_LIBS_INIT} VoiceUIIntentManager VoiceUIAudioRecorder Wakeword VoiceUIUtils jsoncpp)
if(BUILD_MODULAR_CLIENT)
target_link_libraries(VoiceUIClient QTIASRIntegration QTIDummyTTS)
endif(BUILD_MODULAR_CLIENT)

INSTALL(TARGETS VoiceUIClient DESTINATION ${CMAKE_INSTALL_LIBDIR})

if(BUILD_TARGET_UNIT_TESTS)
add_executable(VoiceUIClientTest 
    BaseSolution/test/VoiceUIClientTest.cpp
    )

target_include_directories(VoiceUIClientTest PUBLIC
    "${VoiceUIClientTest_SOURCE_DIR}/include"
    "${VoiceUIClient_SOURCE_DIR}/BaseSolution/include"
    "${VoiceUIClient_SOURCE_DIR}/FullSolution/include"
    "${VoiceUIClient_SOURCE_DIR}/ModularSolution/include"
    "${SYSROOT_DIR}/usr/include"
    )
install (TARGETS VoiceUIClientTest DESTINATION bin)
target_link_libraries(VoiceUIClientTest ${CMAKE_THREAD_LIBS_INIT} VoiceUIClient Wakeword VoiceUIAudioRecorder VoiceUIUtils VoiceUIIntentManager gtest jsoncpp)

endif(BUILD_TARGET_UNIT_TESTS)
