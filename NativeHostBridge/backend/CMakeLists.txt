cmake_minimum_required(VERSION 3.22)
project(falkana_native_vulkan_backend LANGUAGES C CXX)
if(NOT ANDROID)
  message(FATAL_ERROR "The native Vulkan backend is Android-only")
endif()
if(NOT CMAKE_ANDROID_ARCH_ABI STREQUAL "arm64-v8a")
  message(FATAL_ERROR "Only Android ARM64 is supported in this bring-up")
endif()
add_library(falkana_vulkan_backend SHARED
  src/falkana_vk_backend.cpp
  ../gles/src/gles_abi_audit.cpp
)
target_include_directories(falkana_vulkan_backend PRIVATE
  ../include
  ../gles/include
)
target_compile_features(falkana_vulkan_backend PRIVATE cxx_std_17)
target_compile_definitions(falkana_vulkan_backend PRIVATE VK_USE_PLATFORM_ANDROID_KHR=1)
target_link_libraries(falkana_vulkan_backend PRIVATE vulkan android log)
set_target_properties(falkana_vulkan_backend PROPERTIES
  OUTPUT_NAME falkana_vulkan_backend
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN YES)
