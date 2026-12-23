cmake_minimum_required(VERSION 3.22)

project(Falkana LANGUAGES C CXX)

include(FetchContent)

set(FALKANA_AXMOL_COMMIT "e0e8181770ff914e54ae33be61dab2595430303c" CACHE STRING "Pinned Axmol commit")
option(FALKANA_ENABLE_PARALLEL_LEVEL_PREPROCESSING
    "Use Axmol JobSystem for CPU-only level object coordinate preprocessing" ON)

# Optional import of the actual RobTop-decompiled source tree. The source tree
# is supplied by the developer; it is not silently replaced with hand-written
# gameplay adapters or the original libcocos2dcpp binary.
set(FALKANA_GD_DECOMPILED_SOURCE_DIR "" CACHE PATH
    "Path to GD-2.2081-Decompiled repository root (contains src/)")
option(FALKANA_PREPARE_DECOMPILED_GAMEPLAY_TARGET
    "Expose the pinned decompiled RobTop C++ sources as a separate object target" OFF)

# Falkana intentionally uses Axmol as its only engine.
# Lock the Android renderer to Vulkan. Do not let Axmol profile defaults
# silently enable its GLES backend or select a fallback renderer.
if(ANDROID)
    set(AX_ENABLE_VK ON CACHE BOOL "Build Axmol Vulkan backend" FORCE)
    set(AX_ENABLE_GL OFF CACHE BOOL "Disable Axmol GLES backend" FORCE)
    set(AX_ENABLE_AUDIO ON CACHE BOOL "Enable Axmol audio compatibility layer" FORCE)
    set(AX_RENDER_API "vk" CACHE STRING "Falkana Android renderer" FORCE)
endif()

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
    # Axmol 3 Android shader output is rooted at this project directory.
    # Define it explicitly because Falkana embeds Axmol via FetchContent.
    if(NOT DEFINED _AX_ANDROID_PROJECT_DIR)
        set(_AX_ANDROID_PROJECT_DIR "${CMAKE_BINARY_DIR}")
    endif()
    # Axmol Gradle copies generated shaders from app/build/runtime/axslc into APK assets.
    set(AXSLCC_OUT_DIR "${CMAKE_CURRENT_SOURCE_DIR}/proj.android/app/build/runtime/axslc" CACHE PATH "Falkana Android compiled shader output" FORCE)
    if(NOT DEFINED AX_RENDER_API OR AX_RENDER_API STREQUAL "auto")
        set(AX_RENDER_API "vk" CACHE STRING "" FORCE)
    endif()
endif()

FetchContent_Declare(
    axmol
    GIT_REPOSITORY https://github.com/axmolengine/axmol.git
    GIT_TAG ${FALKANA_AXMOL_COMMIT}
    GIT_SHALLOW FALSE
    GIT_SUBMODULES_RECURSE TRUE
)
FetchContent_MakeAvailable(axmol)

# Correct ETC2 capability reporting in the pinned Axmol Vulkan backend.
include(cmake/PatchAxmolVulkanTextureFeatures.cmake)
include(cmake/PatchAxmolGlesStencilClamp.cmake)

if(ANDROID AND NOT AX_ENABLE_VK)
    message(FATAL_ERROR "Falkana requires Axmol Vulkan backend (AX_ENABLE_VK=1); refusing a non-Vulkan build")
endif()
if(ANDROID AND AX_ENABLE_GL)
    message(FATAL_ERROR "Falkana Android build must remain Vulkan-only (AX_ENABLE_GL=0)")
endif()

add_subdirectory(Core)

# Keep the original decompiled RobTop sources distinct from Axmol shadow nodes.
# This target is opt-in and excluded from the default build until the complete
# Cocos API facade and missing native routines have been supplied. It does not
# link libcocos2dcpp and must never be linked into Falkana as-is.
if(FALKANA_PREPARE_DECOMPILED_GAMEPLAY_TARGET)
    if(NOT FALKANA_GD_DECOMPILED_SOURCE_DIR)
        message(FATAL_ERROR
            "Set FALKANA_GD_DECOMPILED_SOURCE_DIR to the GD-2.2081-Decompiled checkout")
    endif()
    set(_falkana_gd_src "${FALKANA_GD_DECOMPILED_SOURCE_DIR}/src")
    foreach(_required
            "${_falkana_gd_src}/Objects/PlayerObject.cpp"
            "${_falkana_gd_src}/Objects/GameObject.cpp"
            "${_falkana_gd_src}/Layers/GJBaseGameLayer.cpp"
            "${_falkana_gd_src}/Platform/cocos2d.h")
        if(NOT EXISTS "${_required}")
            message(FATAL_ERROR "Incomplete GD decompiled source tree: missing ${_required}")
        endif()
    endforeach()
    file(GLOB_RECURSE FALKANA_GD_DECOMPILED_CPP CONFIGURE_DEPENDS
        "${_falkana_gd_src}/*.cpp")
    if(NOT FALKANA_GD_DECOMPILED_CPP)
        message(FATAL_ERROR "No C++ sources found under ${_falkana_gd_src}")
    endif()
    add_library(falkana_robtop_decompiled OBJECT EXCLUDE_FROM_ALL
        ${FALKANA_GD_DECOMPILED_CPP})
    target_include_directories(falkana_robtop_decompiled PRIVATE "${_falkana_gd_src}")
    target_compile_features(falkana_robtop_decompiled PRIVATE cxx_std_20)
    target_compile_definitions(falkana_robtop_decompiled PRIVATE
        FALKANA_DECOMPILED_SOURCE_IMPORT=1)
endif()


if(ANDROID)
    # Reproducible Khronos shader toolchain. These are build-time dependencies
    # of the Vulkan-only Android renderer; no GLES runtime library is linked.
    set(SPIRV_HEADERS_SKIP_EXAMPLES ON CACHE BOOL "" FORCE)
    FetchContent_Declare(
        spirv_headers
        GIT_REPOSITORY https://github.com/KhronosGroup/SPIRV-Headers.git
        GIT_TAG fb1379425b16e58dcbdda7be0f8604a7f5cdce78
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(spirv_headers)
    set(SPIRV-Headers_SOURCE_DIR "${spirv_headers_SOURCE_DIR}")

    set(SPIRV_SKIP_TESTS ON CACHE BOOL "" FORCE)
    set(SKIP_SPIRV_TOOLS_INSTALL ON CACHE BOOL "" FORCE)
    set(SPIRV_TOOLS_BUILD_STATIC ON CACHE BOOL "" FORCE)
    set(SPIRV_WERROR OFF CACHE BOOL "" FORCE)
    set(SPIRV_BUILD_FUZZER OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        spirv_tools
        GIT_REPOSITORY https://github.com/KhronosGroup/SPIRV-Tools.git
        GIT_TAG v2026.5
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(spirv_tools)

    set(BUILD_EXTERNAL OFF CACHE BOOL "" FORCE)
    set(GLSLANG_TESTS OFF CACHE BOOL "" FORCE)
    set(GLSLANG_ENABLE_INSTALL OFF CACHE BOOL "" FORCE)
    set(ENABLE_GLSLANG_BINARIES OFF CACHE BOOL "" FORCE)
    set(ENABLE_HLSL OFF CACHE BOOL "" FORCE)
    set(ENABLE_OPT OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        glslang
        GIT_REPOSITORY https://github.com/KhronosGroup/glslang.git
        GIT_TAG 16.6.0
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(glslang)

    set(SPIRV_REFLECT_EXECUTABLE OFF CACHE BOOL "" FORCE)
    set(SPIRV_REFLECT_STATIC_LIB ON CACHE BOOL "" FORCE)
    set(SPIRV_REFLECT_BUILD_TESTS OFF CACHE BOOL "" FORCE)
    set(SPIRV_REFLECT_INSTALL OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        spirv_reflect
        GIT_REPOSITORY https://github.com/KhronosGroup/SPIRV-Reflect.git
        GIT_TAG add6af02277f4dbe88319e90612cdc1721bf9815
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(spirv_reflect)
endif()

# The first Android app milestone is a native Axmol boot scene. Gradle packaging
# and the Java Activity are added as a separate integration layer.
if(ANDROID)
    add_library(Falkana SHARED
        App/Android/AppDelegate.cpp
        EngineAdapter/AxmolVulkanCapabilityProbe.cpp
        EngineAdapter/AxmolTextureCompressionProbe.cpp
        EngineAdapter/AxmolTextureAssetLoader.cpp
        EngineAdapter/AxmolGdLevelLoader.cpp
        EngineAdapter/AxmolGdLevelScene.cpp
        App/Android/AxmolMotionDepthCapture.cpp
        EngineAdapter/Gd22AnimationDefinitionLoader.cpp
        EngineAdapter/Gd22PartAnimationDescriptorLoader.cpp
        EngineAdapter/Gd22PartAnimationNode.cpp
        EngineAdapter/Gd22PartSpriteTransform.cpp
        EngineAdapter/Gd22AxmolRuntime.cpp
        EngineAdapter/Gd22AudioCompat.cpp
        EngineAdapter/Gd22PointerCompat.cpp
        EngineAdapter/Gd22081VulkanResourceStore.cpp
        EngineAdapter/Gd22081AxmolVulkanResourceExecutor.cpp
        EngineAdapter/Gd22081GlesBufferTranslator.cpp
        EngineAdapter/Gd22081GlesTextureTranslator.cpp
        EngineAdapter/Gd22081GlesVertexInputTranslator.cpp
        EngineAdapter/Gd22081GlesAbiBridge.cpp
        EngineAdapter/Gd22081GlesElfImportBinder.cpp
        EngineAdapter/Gd22081SpirvAxslcWriter.cpp
        EngineAdapter/Gd22081EsslToSpirv.cpp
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
    target_link_libraries(Falkana PRIVATE
        axmol
        glslang
        SPIRV
        glslang-default-resource-limits
        SPIRV-Tools-static
        spirv-reflect-static
        dl
    )

    # Axmol's shader compiler needs the built-in sampler declarations (base.hlsli).
    # With Axmol embedded through FetchContent, _AX_ROOT can resolve relative to a
    # different root; provide the pinned checkout's exact shader include directory.
    set(FALKANA_AXMOL_SHADER_INCLUDE "${axmol_SOURCE_DIR}/axmol/renderer/shaders")
    if(NOT EXISTS "${FALKANA_AXMOL_SHADER_INCLUDE}/base.hlsli")
        message(FATAL_ERROR "Axmol base.hlsli not found at ${FALKANA_AXMOL_SHADER_INCLUDE}")
    endif()
    set_source_files_properties(
        "${CMAKE_CURRENT_SOURCE_DIR}/EngineAdapter/shaders/falkana_temporal_vs.hlsl"
        "${CMAKE_CURRENT_SOURCE_DIR}/EngineAdapter/shaders/falkana_temporal_fs.hlsl"
        PROPERTIES AXSLCC_INCLUDE_DIRS "${FALKANA_AXMOL_SHADER_INCLUDE}"
    )
    # Compile Falkana custom temporal shaders for the Vulkan RHI only.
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
