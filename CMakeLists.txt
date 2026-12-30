cmake_minimum_required(VERSION 3.21)
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

project(AutoDeafen VERSION 1.0.0 LANGUAGES C CXX)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "Set the GEODE_SDK environment variable to your Geode SDK folder.")
endif()

set(AD_SOURCES
    src/Controller.cpp
    src/ConfigPopup.cpp
    src/PlayLayer.cpp
    src/PauseLayer.cpp
)
if (WIN32)
    list(APPEND AD_SOURCES src/InputWindows.cpp)
else()
    list(APPEND AD_SOURCES src/InputUnsupported.cpp)
endif()

add_library(${PROJECT_NAME} SHARED ${AD_SOURCES})

add_subdirectory($ENV{GEODE_SDK} ${CMAKE_CURRENT_BINARY_DIR}/geode)

setup_geode_mod(${PROJECT_NAME})
