cmake_minimum_required(VERSION 3.22)

project(Falkana LANGUAGES C CXX)

include(FetchContent)

set(FALKANA_AXMOL_COMMIT "e0e8181770ff914e54ae33be61dab2595430303c" CACHE STRING "Pinned Axmol commit")
option(FALKANA_ENABLE_PARALLEL_LEVEL_PREPROCESSING
    "Use Axmol JobSystem for CPU-only level object coordinate preprocessing" ON)

# Falkana intentionally uses Axmol as its only engine.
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

# Optional, pinned Basis Universal KTX2 transcoder for Falkana-owned texture assets.
# Keep it out of original Geometry Dash/Cocos asset loading until parity is proven.
option(FALKANA_ENABLE_KTX2_BASIS "Build the pinned Basis Universal KTX2 transcoder" ON)
if(ANDROID AND FALKANA_ENABLE_KTX2_BASIS)
    set(BASISU_EXAMPLES OFF CACHE BOOL "" FORCE)
    set(BASISU_BUILD_PYTHON OFF CACHE BOOL "" FORCE)
    set(BASISU_BUILD_X64 ON CACHE BOOL "" FORCE)
    set(BASISU_SSE OFF CACHE BOOL "" FORCE)
    set(BASISU_OPENCL OFF CACHE BOOL "" FORCE)
    set(BASISU_ZSTD ON CACHE BOOL "" FORCE)
    set(BASISU_DISABLE_ANDROID_ASTC_DECOMP ON CACHE BOOL "" FORCE)
    set(BASISU_SUPPORT_ASTCENC OFF CACHE BOOL "" FORCE)
    set(BASISU_USE_WUFFS_LDR_LOADER OFF CACHE BOOL "" FORCE)
    FetchContent_Declare(
        basis_universal
        GIT_REPOSITORY https://github.com/BinomialLLC/basis_universal.git
        GIT_TAG c9891ef68870d5e9e46b4ba73a9d7be960e2a019
        GIT_SHALLOW FALSE
    )
    FetchContent_MakeAvailable(basis_universal)
    if(NOT TARGET basisu_encoder)
        message(FATAL_ERROR "Pinned Basis Universal did not provide basisu_encoder")
    endif()
    add_library(falkana_basisu_ktx2 STATIC EngineAdapter/Ktx2BasisTranscoder.cpp)
    target_include_directories(falkana_basisu_ktx2 PUBLIC EngineAdapter
        PRIVATE ${basis_universal_SOURCE_DIR}/transcoder)
    target_link_libraries(falkana_basisu_ktx2 PRIVATE basisu_encoder)
    target_compile_features(falkana_basisu_ktx2 PUBLIC cxx_std_20)
    target_compile_options(falkana_basisu_ktx2 PRIVATE -fno-strict-aliasing)
endif()

# Correct ETC2 capability reporting in the pinned Axmol Vulkan backend.
include(cmake/PatchAxmolVulkanTextureFeatures.cmake)

if(ANDROID AND NOT AX_ENABLE_VK)
    message(FATAL_ERROR "Falkana requires Axmol Vulkan backend (AX_ENABLE_VK=1); refusing a non-Vulkan build")
endif()
if(ANDROID AND AX_ENABLE_GL)
    message(FATAL_ERROR "Falkana Android build must remain Vulkan-only (AX_ENABLE_GL=0)")
endif()

add_subdirectory(Core)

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
        EngineAdapter/Gd22AxmolRuntime.cpp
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
    if(TARGET falkana_basisu_ktx2)
        target_link_libraries(Falkana PRIVATE falkana_basisu_ktx2)
        target_compile_definitions(Falkana PRIVATE FALKANA_ENABLE_KTX2_BASIS=1)
    endif()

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
