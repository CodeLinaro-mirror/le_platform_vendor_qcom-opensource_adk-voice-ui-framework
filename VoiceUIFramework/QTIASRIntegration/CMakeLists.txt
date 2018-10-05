cmake_minimum_required(VERSION 3.0 FATAL_ERROR)
project(QTIASRIntegration)


include(../../build/BuildDefaults.cmake)

add_library(QTIASRIntegration SHARED
    src/QTILocalASRNLU.cpp
    )

target_include_directories(QTIASRIntegration PUBLIC
    "${QTIASRIntegration_SOURCE_DIR}/include"
    "${VoiceUIClient_SOURCE_DIR}/ModularSolution/include"
    "${VoiceUIUtils_SOURCE_DIR}/include"
    "${QTILocalAsr_SOURCE_DIR}/lib"
    )

target_link_libraries(QTIASRIntegration VoiceUIUtils QTILocalAsr dwarf common ListenSignalProcessing_Lib )
INSTALL(TARGETS QTIASRIntegration DESTINATION ${CMAKE_INSTALL_LIBDIR})
