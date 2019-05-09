cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(AVSClientIntegration)

add_definitions(-DENABLE_REVOKE_AUTH)

include(../../build/BuildDefaults.cmake)
set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -Wl,--no-as-needed -lpthread")

find_package(Threads REQUIRED)
find_package(PkgConfig)
pkg_check_modules(GST REQUIRED gstreamer-1.0>=1.8 gstreamer-app-1.0>=1.8)

add_subdirectory("test")

if(NOT PKG_CONFIG_FOUND)
    message("GStreamer not found. Skip building the GStreamer based media player.")
    return()
endif()

add_library(AVSClientIntegration SHARED
    src/AVSManager.cpp
    src/AVSVoiceUIClient.cpp
    src/AVSAudioRecorderObserver.cpp
    src/AVSWakeWordObserver.cpp
    src/SampleApp/ConnectionObserver.cpp
    src/SampleApp/ConsolePrinter.cpp
    src/SampleApp/InteractionManager.cpp
    src/SampleApp/UIManager.cpp
    src/SampleApp/GuiRenderer.cpp
    src/SampleApp/RevokeAuthorizationObserver.cpp
    src/SampleApp/SampleEqualizerModeController.cpp
    src/QTIMediaPlayer.cpp
    )

target_include_directories(AVSClientIntegration PUBLIC
    "${AVSClientIntegration_SOURCE_DIR}/include"
    "${SYSROOT_DIR}/usr/include/gstreamer-1.0"
    "${SYSROOT_DIR}/usr/include/glib-2.0"
    "${SYSROOT_DIR}/${CMAKE_INSTALL_LIBDIR}/glib-2.0/include"
    "${SYSROOT_DIR}/usr/include/system"
    "${SYSROOT_DIR}/usr/include/mm-audio/qsthw_api"
    "${SYSROOT_DIR}/usr/include"
    )
    
target_include_directories(AVSClientIntegration PUBLIC 
    "${MediaPlayer_SOURCE_DIR}/include"
    "${AudioResources_SOURCE_DIR}/include"
    "${RegistrationManager_SOURCE_DIR}/include"
    "${ESP_SOURCE_DIR}/include")
  

target_link_libraries(AVSClientIntegration ${CURL_LIBRARIES} ${CMAKE_THREAD_LIBS_INIT} AudioResources DefaultClient CapabilitiesDelegate CBLAuthDelegate MediaPlayer SQLiteStorage ESP ContextManager DeviceSettings pthread VoiceUIClient VoiceUIIntentManager VoiceUIAudioRecorder Wakeword VoiceUIUtils jsoncpp adk-mediaplayer )
INSTALL(TARGETS AVSClientIntegration DESTINATION ${CMAKE_INSTALL_LIBDIR})

#if(BUILD_TARGET_UNIT_TESTS)
#    add_subdirectory("test")
#endif(BUILD_TARGET_UNIT_TESTS)

