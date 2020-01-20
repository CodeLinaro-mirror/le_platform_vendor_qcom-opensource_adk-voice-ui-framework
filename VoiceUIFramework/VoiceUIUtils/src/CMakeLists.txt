cmake_minimum_required(VERSION 3.0 FATAL_ERROR)

add_definitions(-DVOICEUI_DB_PATH="${CONFIG_VOICEUI_DB_PATH}")
add_definitions(-DAUDIOMANGER_DB_PATH="${CONFIG_AUDIOMANAGER_DB_PATH}")

add_library(VoiceUIUtils SHARED
    VoiceUIConfig.cpp
    ThirdPartyAudioUtils.cpp)

target_include_directories(VoiceUIUtils PUBLIC
    "${VoiceUIUtils_SOURCE_DIR}/include"
    )

target_link_libraries(VoiceUIUtils adk-config)
INSTALL(TARGETS VoiceUIUtils DESTINATION ${CMAKE_INSTALL_LIBDIR})
