cmake_minimum_required(VERSION 3.22)

project(Falkana LANGUAGES C CXX)

include(FetchContent)

# Axmol is the sole engine. Pin an immutable revision for reproducible builds.
set(FALKANA_AXMOL_COMMIT "e0e8181770ff914e54ae33be61dab2595430303c" CACHE STRING "Pinned Axmol commit")

# Keep the first Android engine build lean; optional Axmol extensions can be
# enabled deliberately when Falkana starts using them.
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
    # Android GL backend is OpenGL ES 3.x in Axmol.
    set(AX_GLES_PROFILE 300 CACHE STRING "" FORCE)
    if(NOT DEFINED AX_RENDER_API OR AX_RENDER_API STREQUAL "auto")
        set(AX_RENDER_API "gl" CACHE STRING "" FORCE)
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

add_subdirectory(Core)
