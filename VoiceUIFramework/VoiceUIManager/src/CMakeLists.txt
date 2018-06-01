cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

add_library(VoiceUIManager SHARED
    VoiceUIManager.cpp)

find_package(CURL ${CURL_PACKAGE_CONFIG})

target_include_directories(VoiceUIManager PUBLIC
    "${VoiceUIManager_SOURCE_DIR}/include"
    "${CURL_INCLUDE_DIRS}"
    )

target_link_libraries(VoiceUIManager ${CURL_LIBRARIES} VoiceUIAudioRecorder VoiceUIClient VoiceUIIntentManager VoiceUIUtils Wakeword)

if(NOT BUILD_HOST_SANITY_TESTS)
if(BUILD_AVS)
target_link_libraries(VoiceUIManager AVSClientIntegration )
endif(BUILD_AVS)
endif(BUILD_HOST_SANITY_TESTS)
INSTALL(TARGETS VoiceUIManager DESTINATION ${CMAKE_INSTALL_LIBDIR})
