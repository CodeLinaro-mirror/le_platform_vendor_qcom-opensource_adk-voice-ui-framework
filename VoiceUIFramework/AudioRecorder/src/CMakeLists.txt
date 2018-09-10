cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

include(../../../build/BuildDefaults.cmake)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB glib-2.0 REQUIRED)
pkg_check_modules(GST gstreamer-1.0 REQUIRED)

if(NOT BUILD_HOST_SANITY_TESTS)
    add_library(VoiceUIAudioRecorder SHARED
    BaseAudioRecorder.cpp QAHWManager.cpp GSTAudioRecorder.cpp)
else(NOT BUILD_HOST_SANITY_TESTS)
	add_library(VoiceUIAudioRecorder SHARED
    BaseAudioRecorder.cpp )
endif(NOT BUILD_HOST_SANITY_TESTS)

target_include_directories(VoiceUIAudioRecorder PUBLIC
    "${VoiceUIAudioRecorder_SOURCE_DIR}/include"
    "${GLIB_INCLUDE_DIRS}"
    "${GST_INCLUDE_DIRS}"
    "${SYSROOT_DIR}/usr/include"
    )

if(NOT BUILD_HOST_SANITY_TESTS)
    target_link_libraries(VoiceUIAudioRecorder gstapp-1.0 Wakeword VoiceUIUtils)
else(NOT BUILD_HOST_SANITY_TESTS)
	target_link_libraries(VoiceUIAudioRecorder)
endif(NOT BUILD_HOST_SANITY_TESTS)

INSTALL(TARGETS VoiceUIAudioRecorder DESTINATION ${CMAKE_INSTALL_LIBDIR})
