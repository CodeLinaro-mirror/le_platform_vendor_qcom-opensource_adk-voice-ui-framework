cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

# Set project information
project(ADKVOICEUI VERSION 1.0.0 LANGUAGES CXX)
set(PROJECT_BRIEF "A cross-platform, VOICE UI Framework for Viper Tooth")
set(INCLUDE_PATH "${SYSROOT_DIR}/usr/include")

include(build/BuildDefaults.cmake)

# Additional compilation flags
#Check if its a host build
if(BUILD_HOST_SANITY_TESTS)
SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DHOST_SANITY_TESTS_ENABLED")
endif()

# Add compiler flags for clients (TODO, when required)
if(BUILD_AVS)
SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -g -DAVS_CLIENT_ENABLED")
endif(BUILD_AVS)

if(BUILD_MODULAR_CLIENT)
SET(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -DMODULAR_CLIENT_ENABLED")
endif(BUILD_MODULAR_CLIENT)


# Targets.
add_subdirectory("VoiceUIFramework")
if(NOT BUILD_HOST_SANITY_TESTS)
add_subdirectory("VoiceUISampleApp")
endif(BUILD_HOST_SANITY_TESTS)
