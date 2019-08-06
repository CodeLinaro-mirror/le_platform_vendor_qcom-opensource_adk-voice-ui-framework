cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

find_package(PkgConfig REQUIRED)

if(NOT BASEMACHINE_IPQx)
pkg_check_modules(PA_QTI_SOUNDTRIGGER pa-qti-soundtrigger)
else()
pkg_check_modules(PA_QTI_SOUNDTRIGGER pa_qti_soundtrigger)
endif()

add_library(Wakeword SHARED
    QSTHWClient.cpp 
    WakeWordUtils.cpp
    WakewordDummyClient.cpp)
target_include_directories(Wakeword PUBLIC
    "${Wakeword_SOURCE_DIR}/include"
    "${VoiceUIUtils_SOURCE_DIR}/include"
    "${PA_QTI_SOUNDTRIGGER_INCLUDE_DIRS}"
    "${SYSROOT_DIR}/usr/include"
    )

target_link_libraries(Wakeword paqtisoundtrigger)
INSTALL(TARGETS Wakeword DESTINATION ${CMAKE_INSTALL_LIBDIR})
