cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

find_package(PkgConfig REQUIRED)

pkg_check_modules(DBUSCPP dbus-cpp>=5.0 REQUIRED)
message("Include Dirs: ${DBUSCPP_INCLUDE_DIRS}")


add_library(VoiceUIIntentManager SHARED
    VoiceUIIntentManager.cpp
    VoiceUIIntentManagerIPC.cpp
    IPCReceiver.cpp
    IPCSender.cpp )

target_include_directories(VoiceUIIntentManager PUBLIC
    "${VoiceUIIntentManager_SOURCE_DIR}/include"
    "${SYSROOT_DIR}/usr/include"
    "${DBUSCPP_INCLUDE_DIRS}"
)


target_link_libraries(VoiceUIIntentManager adk-ipc ${DBUSCPP_LIBRARIES} ${CMAKE_THREAD_LIBS_INIT} VoiceUIUtils)

INSTALL(TARGETS VoiceUIIntentManager DESTINATION ${CMAKE_INSTALL_LIBDIR})
