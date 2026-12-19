cmake_minimum_required(VERSION 3.22)
project(falkana_native_vulkan_backend LANGUAGES C CXX)
if(NOT ANDROID)
  message(FATAL_ERROR "The native Vulkan backend is Android-only")
endif()
if(NOT CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a")
  message(FATAL_ERROR "Only Android ARM64 is supported in this bring-up")
endif()

if(NOT DEFINED FALKANA_SHADERC_SOURCE_DIR OR
   NOT EXISTS "${FALKANA_SHADERC_SOURCE_DIR}/CMakeLists.txt")
  message(FATAL_ERROR "FALKANA_SHADERC_SOURCE_DIR must point to a complete shaderc checkout")
endif()
set(SHADERC_SKIP_TESTS ON CACHE BOOL "" FORCE)
set(SHADERC_SKIP_EXAMPLES ON CACHE BOOL "" FORCE)
set(SHADERC_SKIP_COPYRIGHT_CHECK ON CACHE BOOL "" FORCE)
set(SHADERC_SKIP_INSTALL ON CACHE BOOL "" FORCE)
add_subdirectory("${FALKANA_SHADERC_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/shaderc" EXCLUDE_FROM_ALL)

add_library(falkana_vulkan_backend SHARED
  src/falkana_vk_backend.cpp
  src/falkana_shaderc_runtime.cpp
  ../gles/src/gles_abi_audit.cpp
)
target_include_directories(falkana_vulkan_backend PRIVATE
  ../include
  ../gles/include
  "${FALKANA_SHADERC_SOURCE_DIR}/libshaderc/include"
)
target_compile_features(falkana_vulkan_backend PRIVATE cxx_std_17)
target_compile_definitions(falkana_vulkan_backend PRIVATE VK_USE_PLATFORM_ANDROID_KHR=1)
target_link_libraries(falkana_vulkan_backend PRIVATE vulkan android log shaderc_combined)
set_target_properties(falkana_vulkan_backend PROPERTIES
  OUTPUT_NAME falkana_vulkan_backend
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN YES)
