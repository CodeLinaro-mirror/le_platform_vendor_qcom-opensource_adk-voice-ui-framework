cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

find_package(PkgConfig REQUIRED)

pkg_check_modules(ADK_MESSAGE_SERVICE adk-message-service REQUIRED)

add_library(VoiceUIIntentManager SHARED
    VoiceUIIntentManager.cpp
    VoiceUIIntentManagerIPC.cpp
    VoiceUiMessageService.cpp
    )

target_include_directories(VoiceUIIntentManager PUBLIC
    "${VoiceUIIntentManager_SOURCE_DIR}/include"
    "${SYSROOT_DIR}/usr/include"
)

target_link_libraries(VoiceUIIntentManager
    ${CMAKE_THREAD_LIBS_INIT}
    ${ADK_MESSAGE_SERVICE_LIBRARIES}
    VoiceUIUtils Wakeword)

INSTALL(TARGETS VoiceUIIntentManager DESTINATION ${CMAKE_INSTALL_LIBDIR})
