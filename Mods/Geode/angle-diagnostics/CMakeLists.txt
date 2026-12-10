cmake_minimum_required(VERSION 3.21)
project(FalkanaAngleDiagnostics VERSION 0.4.0)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
    src/angle_vulkan_probe.cpp
)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK environment variable is not set")
endif()

add_subdirectory($ENV{GEODE_SDK} geode)
setup_geode_mod(${PROJECT_NAME})

if (ANDROID)
    target_link_libraries(${PROJECT_NAME} dl)
endif()
