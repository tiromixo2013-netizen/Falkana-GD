cmake_minimum_required(VERSION 3.22)
project(FalkanaAndroidIntegration LANGUAGES C CXX)

# This pinned Axmol dev revision uses C++23 (YASIO constexpr memory helpers).
# Keep the independently built gameplay target at its own C++17 requirement.
set(CMAKE_CXX_STANDARD 23)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

set(FALKANA_BUILD_TESTS OFF CACHE BOOL "Disable host-only tests in Android build" FORCE)
set(AX_BUILD_TESTS OFF CACHE BOOL "Disable Axmol test applications" FORCE)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)

set(AXMOL_SOURCE_DIR "${CMAKE_CURRENT_LIST_DIR}/../../axmol" CACHE PATH "Pinned Axmol source tree")
if(NOT EXISTS "${AXMOL_SOURCE_DIR}/CMakeLists.txt")
  message(FATAL_ERROR "Pinned Axmol source tree is missing: ${AXMOL_SOURCE_DIR}")
endif()

add_subdirectory("${AXMOL_SOURCE_DIR}" "${CMAKE_BINARY_DIR}/axmol-engine")

# Axmol keeps Android JNI/device glue in a separate static target instead of
# placing it in libaxmol.a. Link the upstream target so its real implementations
# (JniHelper, APK path, Android text rasterization) satisfy Android references.
if(ANDROID)
  add_subdirectory("${AXMOL_SOURCE_DIR}/axmol/platform/android"
                   "${CMAKE_BINARY_DIR}/axmol-android-platform")
endif()

add_subdirectory("${CMAKE_CURRENT_LIST_DIR}/.." "${CMAKE_BINARY_DIR}/falkana-gameplay")

if(NOT TARGET axmol)
  message(FATAL_ERROR "Axmol CMake target 'axmol' was not created")
endif()
if(NOT TARGET falkana_gameplay)
  message(FATAL_ERROR "Falkana gameplay core target was not created")
endif()

# Preserve the gameplay core's validated C++17 ABI/build contract.
set_target_properties(falkana_gameplay PROPERTIES
  CXX_STANDARD 17
  CXX_STANDARD_REQUIRED ON
  CXX_EXTENSIONS OFF
)

add_library(falkana SHARED src/android/jni_bridge.cpp)
target_compile_features(falkana PRIVATE cxx_std_17)
target_link_libraries(falkana PRIVATE falkana_gameplay axmol cpp_android_spec android log)
target_link_options(falkana PRIVATE "-Wl,--no-undefined")
set_target_properties(falkana PROPERTIES
  OUTPUT_NAME falkana
  POSITION_INDEPENDENT_CODE ON
  CXX_VISIBILITY_PRESET hidden
  VISIBILITY_INLINES_HIDDEN YES
)
