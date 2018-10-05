cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(QTIDummyTTS)


include(../../build/BuildDefaults.cmake)

add_library(QTIDummyTTS SHARED
    src/QTIDummyTTS.cpp
    )

target_include_directories(QTIDummyTTS PUBLIC
    "${QTIDummyTTS_SOURCE_DIR}/include"
    "${SYSROOT_DIR}/usr/include/gstreamer-1.0"
    "${SYSROOT_DIR}/usr/include/glib-2.0"
    "${SYSROOT_DIR}/${CMAKE_INSTALL_LIBDIR}/glib-2.0/include"
    "${VoiceUIClient_SOURCE_DIR}/ModularSolution/include"
    )

target_link_libraries(QTIDummyTTS adk-mediaplayer)
INSTALL(TARGETS QTIDummyTTS DESTINATION ${CMAKE_INSTALL_LIBDIR})

if(BUILD_TARGET_UNIT_TESTS)
    add_subdirectory("test")
endif(BUILD_TARGET_UNIT_TESTS)
