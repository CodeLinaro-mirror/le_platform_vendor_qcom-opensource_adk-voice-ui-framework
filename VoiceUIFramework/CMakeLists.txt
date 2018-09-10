cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

# Set project information
project(VoiceUIFramework VERSION 1.0.2 LANGUAGES CXX)
set(PROJECT_BRIEF "VoiceUIFramework for Viper Tooth")

#TODO: Not sure if dependent packages need to be checked here.
#Generally the bitbake recipes are meant to contain such deps
#find_package(PkgConfig)

#pkg_check_modules(GST REQUIRED gstreamer-1.0>=1.8 gstreamer-app-1.0>=1.8)

#if(NOT PKG_CONFIG_FOUND)
#    message("GStreamer not found. Skip building the GStreamer based media player.")
#    return()
#endif()

include(../build/BuildDefaults.cmake)

# Voice UI Framework components
add_subdirectory("VoiceUIUtils")
add_subdirectory("Wakeword")
add_subdirectory("AudioRecorder")
add_subdirectory("IntentManager")
add_subdirectory("VoiceUIClient")
add_subdirectory("VoiceUIManager")


if(NOT BUILD_HOST_SANITY_TESTS)
if(BUILD_MODULAR_CLIENT)
add_subdirectory("QTIASRIntegration")
add_subdirectory("QTIDummyTTS")
endif(BUILD_MODULAR_CLIENT)
if(BUILD_AVS)
add_subdirectory("AVSClientIntegration")
endif(BUILD_AVS)
endif(BUILD_HOST_SANITY_TESTS)
