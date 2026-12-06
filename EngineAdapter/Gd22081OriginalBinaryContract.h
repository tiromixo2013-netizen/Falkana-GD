#pragma once

#include "Gd22081GlesImportManifest.h"

#include <array>
#include <cstddef>
#include <string_view>

namespace falkana::gd22081 {

// Dynamic contract measured from the original Geometry Dash 2.2081 ARM64
// libcocos2dcpp.so (Build ID ca621323d54c1d94f5f13a2778ce9c8baa31b9a8).
// These are loader requirements, not proof that Falkana implements them.
struct OriginalNeededLibrary {
    std::string_view soname;
    bool mustRemainExternal;
};

inline constexpr std::array<OriginalNeededLibrary, 8> kOriginalNeededLibraries{{
    {"libfmod.so", true},
    {"libGLESv2.so", false}, // Must be replaced by Falkana's Vulkan ABI bridge.
    {"liblog.so", true},
    {"libz.so", true},
    {"libdl.so", true},
    {"libstdc++.so", true},
    {"libm.so", true},
    {"libc.so", true},
}};

inline constexpr std::string_view kOriginalGameLibraryName = "libcocos2dcpp.so";
inline constexpr std::string_view kOriginalBinaryBuildId =
    "ca621323d54c1d94f5f13a2778ce9c8baa31b9a8";
inline constexpr std::string_view kVulkanReplacementSoname =
    "libFalkanaGLVk.so";
inline constexpr std::size_t kOriginalGlesImportCount = 84;

// The game binary's GL symbol names/prototypes are a compatibility ABI only.
// The implementation must be Vulkan-backed and must not call system GLES,
// EGL/GLES driver entry points, or fall back to an OpenGL renderer.
inline constexpr bool kSystemGlesDriverAllowed = false;
inline constexpr bool kOpenGlRendererFallbackAllowed = false;

// A binary is not loadable as a no-GLES build until its DT_NEEDED entry is
// redirected to kVulkanReplacementSoname AND every imported GL symbol is
// exported by that bridge with the exact ARM64 ABI.
inline constexpr bool kOriginalBinaryNeedsGlesNeededRewrite = true;

static_assert(kGd22081GlesImports.size() == kOriginalGlesImportCount);

} // namespace falkana::gd22081
