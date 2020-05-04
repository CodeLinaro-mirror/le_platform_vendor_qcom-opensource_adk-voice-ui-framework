cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(VoiceUIMediaPlayerTest LANGUAGES CXX)
set(INPUT_FOLDER "${MediaPlayer_SOURCE_DIR}/inputs")
include(../../../build/BuildDefaults.cmake)
add_executable(VoiceUIMediaPlayerTest MediaPlayerTest.cpp ../src/QTIMediaPlayer.cpp )
target_include_directories(VoiceUIMediaPlayerTest PUBLIC
    "${AVSClientIntegration_SOURCE_DIR}/include"
    "${SYSROOT_DIR}/usr/include/gstreamer-1.0"
    "${SYSROOT_DIR}/usr/include/glib-2.0"
    "${SYSROOT_DIR}/usr/lib64/glib-2.0/include"
    )
target_link_libraries(VoiceUIMediaPlayerTest ${CMAKE_THREAD_LIBS_INIT} gtest_main gtest pthread -lglib-2.0 -lgio-2.0 -lgobject-2.0 AVSCommon PlaylistParser MediaPlayer AVSClientIntegration adk-mediaplayer)
install (TARGETS VoiceUIMediaPlayerTest DESTINATION bin)
