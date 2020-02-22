cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

include(../../../build/BuildDefaults.cmake)

find_package(PkgConfig REQUIRED)
pkg_check_modules(GLIB glib-2.0 REQUIRED)
pkg_check_modules(GST gstreamer-1.0 REQUIRED)

if(BUILD_DSPC_CLIENT)
add_library(VoiceUIAudioRecorder SHARED
    BaseAudioRecorder.cpp QAHWManager.cpp GSTAudioRecorder.cpp
	PAClient.cpp ThirdPartyAudioRecorder.cpp DSPC/DSPCEngine.cpp
)
else(BUILD_DSPC_CLIENT)
add_library(VoiceUIAudioRecorder SHARED
    BaseAudioRecorder.cpp QAHWManager.cpp GSTAudioRecorder.cpp
)
endif(BUILD_DSPC_CLIENT)

target_include_directories(VoiceUIAudioRecorder PUBLIC
    "${VoiceUIAudioRecorder_SOURCE_DIR}/include"
    "${GLIB_INCLUDE_DIRS}"
    "${GST_INCLUDE_DIRS}"
    "${SYSROOT_DIR}/usr/include"
    )

if(BUILD_DSPC_CLIENT)
target_link_libraries(VoiceUIAudioRecorder gstapp-1.0 Wakeword VoiceUIUtils pulse pulse-simple ${CMAKE_CURRENT_SOURCE_DIR}/../lib/dspc${LIB_PREFIX}/AWELib.so ${CMAKE_CURRENT_SOURCE_DIR}/../lib/dspc${LIB_PREFIX}/UtilLib.a)
else(BUILD_DSPC_CLIENT)
target_link_libraries(VoiceUIAudioRecorder gstapp-1.0 Wakeword VoiceUIUtils)
endif(BUILD_DSPC_CLIENT)

INSTALL(TARGETS VoiceUIAudioRecorder DESTINATION ${CMAKE_INSTALL_LIBDIR})
