cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

find_package(PkgConfig REQUIRED)
pkg_check_modules(PA_QTI_SOUNDTRIGGER pa-qti-soundtrigger)


#Compilation Flag AVS WWE
if(BUILD_AVS_WWE)
add_definitions(-DBUILD_AVS_WWE)
endif(BUILD_AVS_WWE)

if(BUILD_AVS_WWE)
add_library(Wakeword SHARED
    QSTHWClient.cpp 
    WakeWordUtils.cpp
    WakewordDummyClient.cpp
    AVS_WWE/AVSWWEStage2.cpp
    )
elseif(BUILD_SENSORY_CLIENT)
add_library(Wakeword SHARED
    QSTHWClient.cpp
    WakeWordUtils.cpp
    WakewordDummyClient.cpp
    Sensory/SensoryWakewordEngine.cpp
    Sensory/SensoryHandler.cpp
    Sensory/SensoryMultipleInstanceDelegate.cpp
    )
else(BUILD_AVS_WWE)
add_library(Wakeword SHARED
    QSTHWClient.cpp 
    WakeWordUtils.cpp
    WakewordDummyClient.cpp
    )
endif(BUILD_AVS_WWE)

target_include_directories(Wakeword PUBLIC
    "${Wakeword_SOURCE_DIR}/include"
    "${VoiceUIUtils_SOURCE_DIR}/include"
    "${PA_QTI_SOUNDTRIGGER_INCLUDE_DIRS}"
    "${SYSROOT_DIR}/usr/include"
    )

if(BUILD_AVS_WWE)
target_link_libraries(Wakeword paqtisoundtrigger ${CMAKE_CURRENT_SOURCE_DIR}/../lib/avs/libpryon_lite.so.1.13 )
elseif(BUILD_SENSORY_CLIENT)
target_link_libraries(Wakeword paqtisoundtrigger ${CMAKE_CURRENT_SOURCE_DIR}/../lib/sensory/libsnsr.a)
else(BUILD_AVS_WWE)
target_link_libraries(Wakeword paqtisoundtrigger)
endif(BUILD_AVS_WWE)

INSTALL(TARGETS Wakeword DESTINATION ${CMAKE_INSTALL_LIBDIR})
