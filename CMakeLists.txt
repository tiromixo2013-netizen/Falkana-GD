cmake_minimum_required(VERSION 3.22)

project(Falkana LANGUAGES C CXX)

include(FetchContent)

set(FALKANA_AXMOL_COMMIT "e0e8181770ff914e54ae33be61dab2595430303c" CACHE STRING "Pinned Axmol commit")
option(FALKANA_ENABLE_PARALLEL_LEVEL_PREPROCESSING
    "Use Axmol JobSystem for CPU-only level object coordinate preprocessing" ON)

set(AX_BUILD_TESTS OFF CACHE BOOL "" FORCE)
set(AX_UPDATE_BUILD_VERSION OFF CACHE BOOL "" FORCE)
set(AX_ENABLE_EXT_LUA OFF CACHE BOOL "" FORCE)
set(AX_ENABLE_EXT_GUI OFF CACHE BOOL "" FORCE)
set(AX_ENABLE_EXT_ASSETMANAGER OFF CACHE BOOL "" FORCE)
set(AX_ENABLE_EXT_SPINE OFF CACHE BOOL "" FORCE)
set(AX_ENABLE_EXT_DRAGONBONES OFF CACHE BOOL "" FORCE)
set(AX_ENABLE_EXT_SCENEIO OFF CACHE BOOL "" FORCE)
set(AX_ENABLE_EXT_FAIRYGUI OFF CACHE BOOL "" FORCE)
set(AX_ENABLE_EXT_IMGUI OFF CACHE BOOL "" FORCE)
set(AX_ENABLE_EXT_EFFEKSEER OFF CACHE BOOL "" FORCE)
set(AX_ENABLE_EXT_SCENEEXT OFF CACHE BOOL "" FORCE)

if(ANDROID)
    if(NOT DEFINED _AX_ANDROID_PROJECT_DIR)
        set(_AX_ANDROID_PROJECT_DIR "${CMAKE_BINARY_DIR}")
    endif()
    set(AXSLCC_OUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/proj.android/app/build/runtime/axslc" CACHE PATH "Falkana Android compiled shader output" FORCE)
    # Falkana Android is Vulkan-only: force the Axmol backend selection instead
    # of relying on Gradle flavor arguments or Axmol defaults.
    set(AX_ENABLE_VK ON CACHE BOOL "Require Axmol Vulkan backend" FORCE)
    set(AX_ENABLE_GL OFF CACHE BOOL "Disable Axmol OpenGL/GLES backends" FORCE)
    set(AX_RENDER_API "vk" CACHE STRING "Falkana Android renderer" FORCE)
endif()

FetchContent_Declare(
    axmol
    GIT_REPOSITORY https://github.com/axmolengine/axmol.git
    GIT_TAG ${FALKANA_AXMOL_COMMIT}
    GIT_SHALLOW FALSE
    GIT_SUBMODULES_RECURSE TRUE
)
FetchContent_MakeAvailable(axmol)

if(ANDROID)
    find_package(Python3 REQUIRED COMPONENTS Interpreter)
    execute_process(
        COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tools/patch_axmol_rhi_callback.py
            --axmol-root ${axmol_SOURCE_DIR}
        RESULT_VARIABLE FALKANA_AXMOL_RHI_PATCH_RESULT
    )
    if(NOT FALKANA_AXMOL_RHI_PATCH_RESULT EQUAL 0)
        message(FATAL_ERROR "Failed to apply Falkana's ordered Axmol RHI callback patch")
    endif()
endif()

include(cmake/PatchAxmolVulkanTextureFeatures.cmake)

if(ANDROID)
    execute_process(
        COMMAND ${Python3_EXECUTABLE}
            ${CMAKE_CURRENT_SOURCE_DIR}/tools/verify_vulkan11_axmol_patch.py
            --axmol-root ${axmol_SOURCE_DIR}
        RESULT_VARIABLE FALKANA_VK11_AUDIT_RESULT
    )
    if(NOT FALKANA_VK11_AUDIT_RESULT EQUAL 0)
        message(FATAL_ERROR "Falkana Vulkan 1.1 Axmol safety audit failed; refusing to configure")
    endif()
endif()

if(ANDROID AND NOT AX_ENABLE_VK)
    message(FATAL_ERROR "Falkana requires Axmol Vulkan backend (AX_ENABLE_VK=1); refusing a non-Vulkan build")
endif()
if(ANDROID AND AX_ENABLE_GL)
    message(FATAL_ERROR "Falkana Android build must remain Vulkan-only (AX_ENABLE_GL=0)")
endif()
if(ANDROID AND NOT AX_RENDER_API STREQUAL "vk")
    message(FATAL_ERROR "Falkana Android requires AX_RENDER_API=vk; OpenGL/GLES renderer selection is forbidden")
endif()

add_subdirectory(Core)

if(ANDROID)
    add_library(Falkana SHARED
        App/Android/AppDelegate.cpp
        EngineAdapter/AxmolVulkanCapabilityProbe.cpp
        EngineAdapter/AxmolTextureCompressionProbe.cpp
        EngineAdapter/AxmolTextureAssetLoader.cpp
        EngineAdapter/AxmolGdLevelLoader.cpp
        EngineAdapter/AxmolGdLevelScene.cpp
        EngineAdapter/AxmolGdSandboxScene.cpp
        App/Android/AxmolMotionDepthCapture.cpp
        EngineAdapter/Gd22AxmolRuntime.cpp
        EngineAdapter/Gd22081VulkanResourceStore.cpp
        EngineAdapter/Gd22081AxmolVulkanResourceExecutor.cpp
        EngineAdapter/TemporalAuxiliaryTarget.cpp
        EngineAdapter/TemporalAuxiliaryShader.cpp
        EngineAdapter/TemporalAuxiliaryCapture.cpp
        EngineAdapter/TemporalHistoryBuffer.cpp
        EngineAdapter/TemporalObjectHistory.cpp
        EngineAdapter/TemporalFramePipeline.cpp
        App/Android/main.cpp
        App/Android/AppDelegate.h
    )
    target_include_directories(Falkana PRIVATE App/Android Core EngineAdapter)
    target_link_libraries(Falkana PRIVATE falkana_core)
    target_compile_features(Falkana PRIVATE cxx_std_23)
    target_compile_definitions(Falkana PRIVATE
        FALKANA_ENABLE_PARALLEL_LEVEL_PREPROCESSING=$<BOOL:${FALKANA_ENABLE_PARALLEL_LEVEL_PREPROCESSING}>
    )
    target_link_libraries(Falkana PRIVATE axmol)

    set(FALKANA_AXMOL_SHADER_INCLUDE "${axmol_SOURCE_DIR}/axmol/renderer/shaders")
    if(NOT EXISTS "${FALKANA_AXMOL_SHADER_INCLUDE}/base.hlsli")
        message(FATAL_ERROR "Axmol base.hlsli not found at ${FALKANA_AXMOL_SHADER_INCLUDE}")
    endif()
    set_source_files_properties(
        "${CMAKE_CURRENT_SOURCE_DIR}/EngineAdapter/shaders/falkana_temporal_vs.hlsl"
        "${CMAKE_CURRENT_SOURCE_DIR}/EngineAdapter/shaders/falkana_temporal_fs.hlsl"
        PROPERTIES AXSLCC_INCLUDE_DIRS "${FALKANA_AXMOL_SHADER_INCLUDE}"
    )
    ax_add_shader_target_for(Falkana FILES
        "${CMAKE_CURRENT_SOURCE_DIR}/EngineAdapter/shaders/falkana_temporal_vs.hlsl"
        "${CMAKE_CURRENT_SOURCE_DIR}/EngineAdapter/shaders/falkana_temporal_fs.hlsl"
    )

    if(TARGET cpp_android_spec)
        target_link_libraries(Falkana PRIVATE
            -Wl,--whole-archive cpp_android_spec -Wl,--no-whole-archive
        )
    endif()
endif()
