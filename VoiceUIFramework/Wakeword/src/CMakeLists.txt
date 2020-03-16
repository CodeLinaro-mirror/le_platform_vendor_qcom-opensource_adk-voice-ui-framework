cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

find_package(PkgConfig REQUIRED)
pkg_check_modules(PA_QTI_SOUNDTRIGGER pa-qti-soundtrigger)

SET(PROGRAM_SRCS
        QSTHWClient.cpp
        WakeWordUtils.cpp
        WakewordDummyClient.cpp
        )

if(BUILD_AVS_WWE)
SET(WWE_SRCS
        AVS_WWE/AVSWWEStage2.cpp
        AVS_WWE/AVSWWEWakeWord.cpp
        )
SET(PROGRAM_SRCS ${PROGRAM_SRCS} ${WWE_SRCS})
endif(BUILD_AVS_WWE)

if(BUILD_SENSORY_CLIENT)
SET(SENSORY_SRCS
    	Sensory/SensoryWakewordEngine.cpp
    	Sensory/SensoryHandler.cpp
    	Sensory/SensoryMultipleInstanceDelegate.cpp
        )
SET(PROGRAM_SRCS ${PROGRAM_SRCS} ${SENSORY_SRCS})
endif(BUILD_SENSORY_CLIENT)

add_library(Wakeword SHARED ${PROGRAM_SRCS})

target_include_directories(Wakeword PUBLIC
     "${Wakeword_SOURCE_DIR}/include"
     "${VoiceUIUtils_SOURCE_DIR}/include"
     "${PA_QTI_SOUNDTRIGGER_INCLUDE_DIRS}"
     "${SYSROOT_DIR}/usr/include"
     )

target_link_libraries(Wakeword paqtisoundtrigger)

if(BUILD_AVS_WWE)
target_link_libraries(Wakeword ${CMAKE_CURRENT_SOURCE_DIR}/../lib/avs${LIB_PREFIX}/libpryon_lite.so.2.2)
endif(BUILD_AVS_WWE)
if(BUILD_SENSORY_CLIENT)
target_link_libraries(Wakeword ${CMAKE_CURRENT_SOURCE_DIR}/../lib/sensory/libsnsr.a)
endif(BUILD_SENSORY_CLIENT)

if(BUILD_SENSORY_CLIENT)
target_link_libraries(Wakeword ${CMAKE_CURRENT_SOURCE_DIR}/../lib/sensory${LIB_PREFIX}/libsnsr.a)
endif(BUILD_SENSORY_CLIENT)

INSTALL(TARGETS Wakeword DESTINATION ${CMAKE_INSTALL_LIBDIR})
