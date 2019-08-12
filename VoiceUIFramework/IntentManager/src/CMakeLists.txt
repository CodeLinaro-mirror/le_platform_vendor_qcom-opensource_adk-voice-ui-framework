cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

find_package(PkgConfig REQUIRED)

pkg_check_modules(DBUSCPP dbus-cpp>=5.0 REQUIRED)
pkg_check_modules(ADK_MESSAGE_SERVICE adk-message-service REQUIRED)
message("Include Dirs: ${DBUSCPP_INCLUDE_DIRS}")


add_library(VoiceUIIntentManager SHARED
    VoiceUIIntentManager.cpp
    VoiceUIIntentManagerIPC.cpp
    VoiceUiMessageService.cpp
    )

target_include_directories(VoiceUIIntentManager PUBLIC
    "${VoiceUIIntentManager_SOURCE_DIR}/include"
    "${SYSROOT_DIR}/usr/include"
    "${DBUSCPP_INCLUDE_DIRS}"
)

target_link_libraries(VoiceUIIntentManager
    ${DBUSCPP_LIBRARIES}
    ${CMAKE_THREAD_LIBS_INIT}
    ${ADK_MESSAGE_SERVICE_LIBRARIES}
    VoiceUIUtils Wakeword)

INSTALL(TARGETS VoiceUIIntentManager DESTINATION ${CMAKE_INSTALL_LIBDIR})
