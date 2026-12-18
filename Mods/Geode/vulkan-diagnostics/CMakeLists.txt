cmake_minimum_required(VERSION 3.21)
project(FalkanaVulkanDiagnostics VERSION 0.2.0)

add_library(${PROJECT_NAME} SHARED
    src/main.cpp
)

if (NOT DEFINED ENV{GEODE_SDK})
    message(FATAL_ERROR "GEODE_SDK environment variable is not set")
endif()

target_include_directories(${PROJECT_NAME} PRIVATE ../../../NativeHostBridge/include)

add_subdirectory($ENV{GEODE_SDK} geode)
setup_geode_mod(${PROJECT_NAME})

if (ANDROID)
    target_link_libraries(${PROJECT_NAME} dl android EGL)
endif()
