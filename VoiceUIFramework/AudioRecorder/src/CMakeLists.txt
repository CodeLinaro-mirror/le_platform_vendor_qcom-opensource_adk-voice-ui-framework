cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

include(../../../build/BuildDefaults.cmake)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB glib-2.0 REQUIRED)
pkg_check_modules(GST gstreamer-1.0 REQUIRED)

add_library(VoiceUIAudioRecorder SHARED
    BaseAudioRecorder.cpp QAHWManager.cpp GSTAudioRecorder.cpp)

target_include_directories(VoiceUIAudioRecorder PUBLIC
    "${VoiceUIAudioRecorder_SOURCE_DIR}/include"
    "${GLIB_INCLUDE_DIRS}"
    "${GST_INCLUDE_DIRS}"
    "${SYSROOT_DIR}/usr/include"
    )


target_link_libraries(VoiceUIAudioRecorder gstapp-1.0 Wakeword VoiceUIUtils)

INSTALL(TARGETS VoiceUIAudioRecorder DESTINATION ${CMAKE_INSTALL_LIBDIR})
