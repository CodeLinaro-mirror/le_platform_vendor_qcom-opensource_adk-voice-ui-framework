cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

find_package(PkgConfig REQUIRED)

if(NOT BUILD_HOST_SANITY_TESTS)
pkg_check_modules(DBUSCPP dbus-cpp>=5.0 REQUIRED)
message("Include Dirs: ${DBUSCPP_INCLUDE_DIRS}")
endif(NOT BUILD_HOST_SANITY_TESTS)

if(NOT BUILD_HOST_SANITY_TESTS)
	add_library(VoiceUIIntentManager SHARED
    VoiceUIIntentManager.cpp
    VoiceUIIntentManagerIPC.cpp
    IPCReceiver.cpp
    IPCSender.cpp )
else(NOT BUILD_HOST_SANITY_TESTS)
add_library(VoiceUIIntentManager SHARED
    VoiceUIIntentManager.cpp
    IPCReceiver.cpp
    IPCSender.cpp )
endif(NOT BUILD_HOST_SANITY_TESTS)

target_include_directories(VoiceUIIntentManager PUBLIC
    "${VoiceUIIntentManager_SOURCE_DIR}/include"
    "${SYSROOT_DIR}/usr/include"
    "${DBUSCPP_INCLUDE_DIRS}"
)

if(NOT BUILD_HOST_SANITY_TESTS)
	target_link_libraries(VoiceUIIntentManager adk-ipc ${DBUSCPP_LIBRARIES} ${CMAKE_THREAD_LIBS_INIT} VoiceUIUtils)
else(NOT BUILD_HOST_SANITY_TESTS)
	target_link_libraries(VoiceUIIntentManager VoiceUIUtils)
endif(NOT BUILD_HOST_SANITY_TESTS)

INSTALL(TARGETS VoiceUIIntentManager DESTINATION ${CMAKE_INSTALL_LIBDIR})
