#include <Geode/Geode.hpp>
#include "falkana_vk_bridge_api.h"
#include <Geode/utils/AndroidEvent.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <Geode/modify/CCSprite.hpp>
#include <Geode/modify/CCSpriteBatchNode.hpp>
#include <Geode/modify/CCParticleSystemQuad.hpp>
#include <Geode/modify/CCParticleBatchNode.hpp>
#include <Geode/modify/CCDrawNode.hpp>
#include <Geode/modify/CCLayer.hpp>
#include <Geode/modify/CCLayerColor.hpp>
#include <Geode/modify/CCProgressTimer.hpp>
#include <Geode/modify/CCMotionStreak.hpp>
#include <Geode/modify/CCTexture2D.hpp>
#include <Geode/modify/CCGridBase.hpp>
#include <Geode/modify/CCGrid3D.hpp>
#include <Geode/modify/CCTiledGrid3D.hpp>
#include <Geode/modify/CCRenderTexture.hpp>
#include <Geode/cocos/shaders/CCShaderCache.h>
#include <Geode/modify/CCGLProgram.hpp>
#include <Geode/loader/Mod.hpp>
#include <Geode/loader/Tulip.hpp>
#include <Geode/utils/file.hpp>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <android/native_window.h>
#define VK_USE_PLATFORM_ANDROID_KHR 1
#include <vulkan/vulkan.h>
#include <sys/utsname.h>
#include <dlfcn.h>
#include <link.h>
#include <elf.h>
#include <time.h>
#include <algorithm>
#include <cerrno>
#include <atomic>
#include <cstdint>
#include <cstring>
#include <limits>
#include <cstdio>
#include <sys/syscall.h>
#include <sys/prctl.h>
#include <sys/mman.h>
#include <unistd.h>
#include <string>
#include <unordered_set>
#include <unordered_map>
#include <array>
#include <vector>
#include <thread>
#include <chrono>
#include <cmath>
#include <mutex>
#include <tuple>

using namespace geode::prelude;

namespace {
using FalkanaVkGetDiagnosticsFn = const FalkanaVkDiagnosticsV1* (*)();
using FalkanaVkStartupRequestedFn = int (*)();
using FalkanaVkSetStartupRequestFn = int (*)(std::uint32_t);
using FalkanaVkPrepareDeviceFn = int (*)();
using FalkanaVkUploadTextureFn = int (*)(std::uint64_t, std::uint32_t, std::uint32_t, const void*, std::size_t);
using FalkanaVkRenderDrawsFn = int (*)(const FalkanaVkSpriteV1*, std::size_t);
using FalkanaVkCreateRenderTargetFn = int (*)(std::uint64_t, std::uint32_t, std::uint32_t);
using FalkanaVkRenderToTargetFn = int (*)(std::uint64_t, const FalkanaVkSpriteV1*, std::size_t);
using FalkanaVkDestroyRenderTargetFn = int (*)(std::uint64_t);

bool persistVulkanStartupRequestFromGeode(bool enabled) {
    FILE* cmdline = std::fopen("/proc/self/cmdline", "rb");
    if (!cmdline) return false;
    char packageBuffer[256]{};
    const auto count = std::fread(packageBuffer, 1, sizeof(packageBuffer) - 1, cmdline);
    std::fclose(cmdline);
    if (!count) return false;
    std::string package(packageBuffer, count);
    const auto nul = package.find('\0');
    if (nul != std::string::npos) package.resize(nul);
    if (package.empty()) return false;
    const std::string path = "/data/user/0/" + package + "/files/falkana-vulkan-startup-request";
    FILE* file = std::fopen(path.c_str(), "wb");
    if (!file) return false;
    const char value = enabled ? '1' : '0';
    const bool written = std::fwrite(&value, 1, 1, file) == 1 &&
        std::fflush(file) == 0 && ::fsync(::fileno(file)) == 0;
    std::fclose(file);
    return written;
}

void syncVulkanStartupPreference(bool enabled) {
    auto set = reinterpret_cast<FalkanaVkSetStartupRequestFn>(
        dlsym(RTLD_DEFAULT, "falkana_vk_set_startup_request_v1"));
    const bool persisted = set ? set(enabled ? 1u : 0u) == 1
                               : persistVulkanStartupRequestFromGeode(enabled);
    log::info("FALKANA_VK_STARTUP_REQUEST next_launch={} persist={} bridge_setter={}",
        enabled ? "ON" : "OFF", persisted ? "PASS" : "FAIL",
        set ? "AVAILABLE" : "NOT_VISIBLE_DIRECT_FILE_FALLBACK");
}

void reportEarlyVulkanBridge() {
    auto get = reinterpret_cast<FalkanaVkGetDiagnosticsFn>(
        dlsym(RTLD_DEFAULT, "falkana_vk_get_diagnostics_v1"));
    auto requested = reinterpret_cast<FalkanaVkStartupRequestedFn>(
        dlsym(RTLD_DEFAULT, "falkana_vk_startup_requested_v1"));
    if (!get || !requested) {
        log::info("FALKANA_VK_EARLY_BRIDGE status=NOT_VISIBLE_TO_GEODE policy=DIAGNOSTIC_ONLY");
        return;
    }
    const auto* d = get();
    if (!d || d->abi_version != FALKANA_VK_BRIDGE_ABI_V1 ||
        d->struct_size < sizeof(FalkanaVkDiagnosticsV1)) {
        log::error("FALKANA_VK_EARLY_BRIDGE status=ABI_MISMATCH");
        return;
    }
    log::info("FALKANA_VK_EARLY_BRIDGE status=VISIBLE request={} flags=0x{:x} backend={} device={} api={} error={}",
        requested() ? "ON" : "OFF", d->flags, d->backend_path, d->physical_device,
        d->api_version, d->last_error);
}
using EDisplay = void*;
using EContext = void*;
using EInt = int;
using EEnum = unsigned int;
using GetCurrentDisplay = EDisplay (*)();
using GetCurrentContext = EContext (*)();
using GetCurrentSurface = void* (*)(EEnum);
using QueryApi = EEnum (*)();
using GetProcAddress = void* (*)(const char*);
using QueryString = const char* (*)(EDisplay, EInt);
using GetString = const unsigned char* (*)(EEnum);

constexpr EInt FALKANA_EGL_VENDOR = 0x3053;
constexpr EInt FALKANA_EGL_VERSION = 0x3054;
constexpr EEnum FALKANA_EGL_DRAW = 0x3059;
constexpr EEnum FALKANA_GL_VENDOR = 0x1F00;
constexpr EEnum FALKANA_GL_RENDERER = 0x1F01;
constexpr EEnum FALKANA_GL_VERSION = 0x1F02;

std::atomic<std::uint64_t> modLoadedNs{0};
geode::ListenerHandle gTouchSafetyListener;
using NativePauseFn = void (*)(void*, void*);
NativePauseFn gOriginalNativeOnPause = nullptr;
std::vector<geode::Hook*> gPauseLifecycleHooks;

std::uint64_t nowNs() {
    timespec t{};
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0) return 0;
    return std::uint64_t(t.tv_sec) * 1000000000ull + std::uint64_t(t.tv_nsec);
}

std::string currentThreadName() {
    char name[64]{};
    const int result = prctl(PR_GET_NAME, name, 0, 0, 0);
    return result == 0 && name[0] ? std::string(name) : std::string("unavailable");
}

bool isGlSurfaceViewThreadName(const std::string& name) {
    // Android commonly names GLSurfaceView render threads "GLThread <n>".
    // This is only a candidate marker, never sufficient authorization to route EGL.
    return name.find("GLThread") != std::string::npos;
}

struct ModuleInfo {
    std::uintptr_t base = 0;
    std::uintptr_t low = UINTPTR_MAX;
    std::uintptr_t high = 0;
    const ElfW(Phdr)* phdr = nullptr;
    ElfW(Half) phnum = 0;
    std::string path;
    bool found = false;
};

int findCocosModule(dl_phdr_info* info, size_t, void* opaque) {
    auto* out = static_cast<ModuleInfo*>(opaque);
    const char* name = info->dlpi_name ? info->dlpi_name : "";
    if (!std::strstr(name, "libcocos2dcpp.so")) return 0;
    out->base = static_cast<std::uintptr_t>(info->dlpi_addr);
    out->phdr = info->dlpi_phdr;
    out->phnum = info->dlpi_phnum;
    out->path = name;
    for (ElfW(Half) i = 0; i < info->dlpi_phnum; ++i) {
        const auto& p = info->dlpi_phdr[i];
        if (p.p_type != PT_LOAD) continue;
        const auto begin = out->base + p.p_vaddr;
        const auto end = begin + p.p_memsz;
        if (begin < out->low) out->low = begin;
        if (end > out->high) out->high = end;
    }
    out->found = out->high > out->low;
    return 1;
}

const char* symbolOwner(void* symbol, Dl_info& info) {
    if (!symbol || dladdr(symbol, &info) == 0 || !info.dli_fname) return "unresolved";
    return info.dli_fname;
}




struct AngleRuntimeLibrary {
    const char* name;
    std::size_t expectedSize;
};

constexpr std::array<AngleRuntimeLibrary, 4> kAngleRuntimeLibraries{{
    {"libEGL_angle.so", 309152},
    {"libGLESv2_angle.so", 7360472},
    {"libGLESv1_CM_angle.so", 297120},
    {"libfeature_support_angle.so", 339848},
}};

std::vector<void*> gAngleRuntimeHandles;
void* gAngleEglHandle = nullptr;
void* gAngleGlesHandle = nullptr;
std::atomic<bool> gAngleHandoffEnabled{false};
std::atomic<bool> gAngleGameThreadRouting{false};
std::atomic<bool> gAngleGlesDispatchReady{false};
std::atomic<bool> gGlesSystemFallbackSafe{true};
std::atomic<unsigned> gAngleEglGetDisplayCalls{0};
std::atomic<unsigned> gAngleEglMakeCurrentCalls{0};
std::atomic<unsigned> gAngleEglSwapCalls{0};
struct GlesRelocationRecord { std::uintptr_t slot; std::uintptr_t oldTarget; std::uintptr_t newTarget; };
std::vector<GlesRelocationRecord> gGlesRelocationPatches;
std::vector<geode::Patch*> gEglRelocationPatches;
std::vector<geode::Hook*> gAngleEglHooks;
using CreateWindowSurfaceFn = EGLSurface (EGLAPIENTRY *)(EGLDisplay, EGLConfig, EGLNativeWindowType, const EGLint*);
CreateWindowSurfaceFn gOriginalCreateWindowSurface = nullptr;
using GetDisplayFn = EGLDisplay (EGLAPIENTRY *)(EGLNativeDisplayType);
using InitializeFn = EGLBoolean (EGLAPIENTRY *)(EGLDisplay, EGLint*, EGLint*);
using CreateContextFn = EGLContext (EGLAPIENTRY *)(EGLDisplay, EGLConfig, EGLContext, const EGLint*);
using DestroyContextFn = EGLBoolean (EGLAPIENTRY *)(EGLDisplay, EGLContext);
using DestroySurfaceFn = EGLBoolean (EGLAPIENTRY *)(EGLDisplay, EGLSurface);
GetDisplayFn gOriginalGetDisplay = nullptr;
InitializeFn gOriginalInitialize = nullptr;
CreateContextFn gOriginalCreateContext = nullptr;
DestroyContextFn gOriginalDestroyContext = nullptr;
DestroySurfaceFn gOriginalDestroySurface = nullptr;
std::atomic<unsigned> gObservedDestroySurfaceCount{0};
std::atomic<bool> gGameEglContextUnbound{false};
std::atomic<bool> gGameEglSurfaceDestroyed{false};
std::atomic<std::uintptr_t> gVulkanPbufferSurface{0};
std::atomic<bool> gVulkanTakeoverActive{false};
std::atomic<bool> gVulkanSceneCoverageReady{false};
std::atomic<unsigned> gVulkanIncompleteSceneFrames{0};
std::atomic<bool> gVulkanCaptureEnabled{false};
// RenderTexture child draws are rasterized by Cocos into its GLES offscreen
// texture, then the resulting texture is captured as the ordinary sprite after end().
thread_local unsigned int gVulkanRenderTextureDepth = 0;
struct FalkanaRenderTargetScope { std::uint64_t generation = 0; std::uint64_t firstSequence = 0; std::uint32_t width = 0, height = 0; };
thread_local std::vector<FalkanaRenderTargetScope> gFalkanaRenderTargetStack;
std::mutex gFalkanaRenderTargetMutex;
std::unordered_map<std::uintptr_t, std::uint64_t> gFalkanaRenderTargetTextures;
std::atomic<bool> gVulkanShadersReady{false};
std::atomic<bool> gVulkanTakeoverFailed{false};
std::mutex gEglWindowOwnershipMutex;
std::unordered_map<std::uintptr_t, std::uintptr_t> gEglWindowSurfaceOwners;
std::unordered_set<std::uintptr_t> gEglWindowPendingOwners;
std::atomic<bool> gEglWindowOwnershipTrackingFailed{false};
std::atomic<unsigned> gObservedGetDisplayCount{0}, gObservedInitializeCount{0};
// Diagnostic-only capture of the first GLSurfaceView GLThread seen at eglGetDisplay.
// Kept separate from gGlThreadTid, which is updated later at window-surface creation.
std::atomic<long long> gFirstGlThreadTid{0};
std::atomic<long long> gGlThreadTid{0};
std::atomic<long long> gFirstCocosDrawTid{0};
std::atomic<bool> gCocosThreadCorrelationValidated{false};
std::atomic<unsigned> gObservedCreateContextCount{0}, gObservedDestroyContextCount{0};

EGLDisplay EGLAPIENTRY observeEglGetDisplay(EGLNativeDisplayType nativeDisplay) {
    auto original = gOriginalGetDisplay;
    if (!original) return EGL_NO_DISPLAY;

    // Snapshot the Geode-packaged Vulkan bridge before calling the real EGL
    // entry point. This is the device-side proof point for pre-EGL staging.
    const bool firstEglGetDisplay = gObservedGetDisplayCount.load(std::memory_order_acquire) == 0;
    if (firstEglGetDisplay) {
        auto get = reinterpret_cast<FalkanaVkGetDiagnosticsFn>(
            dlsym(RTLD_DEFAULT, "falkana_vk_get_diagnostics_v1"));
        auto requested = reinterpret_cast<FalkanaVkStartupRequestedFn>(
            dlsym(RTLD_DEFAULT, "falkana_vk_startup_requested_v1"));
        const auto* diagnostics = get ? get() : nullptr;
        log::info("FALKANA_VK_PRE_EGL bridge_visible={} bootstrap_loaded={} request={} flags=0x{:x} backend={} error={} proof=SNAPSHOT_BEFORE_REAL_EGL_GET_DISPLAY",
            diagnostics ? "yes" : "no",
            diagnostics && (diagnostics->flags & FALKANA_VK_BOOTSTRAP_LOADED) ? "yes" : "no",
            requested && requested() ? "ON" : "OFF",
            diagnostics ? diagnostics->flags : 0u,
            diagnostics ? diagnostics->backend_path : "unavailable",
            diagnostics ? diagnostics->last_error : "unavailable");
    }

    EGLDisplay display = original(nativeDisplay);
    const unsigned count = gObservedGetDisplayCount.fetch_add(1) + 1;
    const auto tid = static_cast<long long>(syscall(SYS_gettid));
    const auto threadName = currentThreadName();
    if (isGlSurfaceViewThreadName(threadName)) {
        long long expectedTid = 0;
        const bool firstCapture = gFirstGlThreadTid.compare_exchange_strong(expectedTid, tid);
        long long expectedLockedTid = 0;
        const bool routingTidLocked = gGlThreadTid.compare_exchange_strong(expectedLockedTid, tid);
        const long long lockedTid = routingTidLocked ? tid : expectedLockedTid;
        log::info("FALKANA_GLTHREAD_EARLY_CAPTURE source=eglGetDisplay state={} tid={} first_tid={} routing_tid_state={} routing_tid={} thread={} display_success={}",
            firstCapture ? "LOCKED" : (expectedTid == tid ? "SAME_THREAD" : "CANDIDATE_CONFLICT"),
            tid, firstCapture ? tid : expectedTid,
            routingTidLocked ? "LOCKED" : (lockedTid == tid ? "SAME_THREAD" : "TID_CONFLICT"),
            lockedTid, threadName, display != EGL_NO_DISPLAY ? "yes" : "no");
    }
    log::info("FALKANA_EGL_GET_DISPLAY event={} success={} tid={} thread={} native_display={} system_display={}",
        count, display != EGL_NO_DISPLAY ? "yes" : "no",
        tid, threadName, static_cast<void*>(nativeDisplay), static_cast<void*>(display));
    return display;
}

EGLBoolean EGLAPIENTRY observeEglInitialize(EGLDisplay display, EGLint* major, EGLint* minor) {
    auto original = gOriginalInitialize;
    if (!original) return EGL_FALSE;
    const EGLBoolean result = original(display, major, minor);
    const char* vendor = result == EGL_TRUE ? eglQueryString(display, EGL_VENDOR) : nullptr;
    const char* version = result == EGL_TRUE ? eglQueryString(display, EGL_VERSION) : nullptr;
    const unsigned count = gObservedInitializeCount.fetch_add(1) + 1;
    log::info("FALKANA_EGL_INITIALIZE event={} success={} tid={} thread={} display={} version={}.{} vendor={} egl_version={}",
        count, result == EGL_TRUE ? "yes" : "no",
        static_cast<long long>(syscall(SYS_gettid)), currentThreadName(),
        static_cast<void*>(display), major ? *major : 0, minor ? *minor : 0,
        vendor ? vendor : "unknown", version ? version : "unknown");
    return result;
}

EGLContext EGLAPIENTRY observeEglCreateContext(
    EGLDisplay display, EGLConfig config, EGLContext shareContext, const EGLint* attributes
) {
    auto original = gOriginalCreateContext;
    if (!original) return EGL_NO_CONTEXT;
    EGLContext context = original(display, config, shareContext, attributes);
    EGLint clientVersion = 0;
    if (attributes) {
        for (unsigned i = 0; i < 64 && attributes[i] != EGL_NONE; i += 2) {
            if (attributes[i] == EGL_CONTEXT_CLIENT_VERSION) clientVersion = attributes[i + 1];
        }
    }
    const unsigned count = gObservedCreateContextCount.fetch_add(1) + 1;
    log::info("FALKANA_EGL_CREATE_CONTEXT event={} success={} tid={} thread={} display={} config={} share_context={} context={} client_version={} current_context={}",
        count, context != EGL_NO_CONTEXT ? "yes" : "no",
        static_cast<long long>(syscall(SYS_gettid)), currentThreadName(),
        static_cast<void*>(display), static_cast<void*>(config),
        static_cast<void*>(shareContext), static_cast<void*>(context),
        clientVersion, static_cast<void*>(eglGetCurrentContext()));
    return context;
}

EGLBoolean EGLAPIENTRY observeEglDestroyContext(EGLDisplay display, EGLContext context) {
    auto original = gOriginalDestroyContext;
    if (!original) return EGL_FALSE;
    const EGLBoolean result = original(display, context);
    const unsigned count = gObservedDestroyContextCount.fetch_add(1) + 1;
    log::info("FALKANA_EGL_DESTROY_CONTEXT event={} success={} tid={} thread={} display={} context={} current_context={}",
        count, result == EGL_TRUE ? "yes" : "no",
        static_cast<long long>(syscall(SYS_gettid)), currentThreadName(),
        static_cast<void*>(display), static_cast<void*>(context),
        static_cast<void*>(eglGetCurrentContext()));
    return result;
}

using ChooseConfigFn = EGLBoolean (EGLAPIENTRY *)(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*);
using MakeCurrentFn = EGLBoolean (EGLAPIENTRY *)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
using SwapBuffersFn = EGLBoolean (EGLAPIENTRY *)(EGLDisplay, EGLSurface);
void renderValidatedVulkanFrameAfterEglSwap(EGLSurface surface);
void uploadPendingRgba8Textures();
ChooseConfigFn gOriginalChooseConfig = nullptr;
std::atomic<unsigned> gObservedChooseConfigCount{0};
MakeCurrentFn gOriginalMakeCurrent = nullptr;
SwapBuffersFn gOriginalSwapBuffers = nullptr;
std::atomic<unsigned> gObservedMakeCurrentCount{0}, gObservedSwapCount{0};
std::vector<geode::Hook*> gEglObservationHooks;
std::atomic<unsigned> gWindowSurfaceObservationCount{0};
std::atomic<unsigned> gGlThreadWindowCount{0};
std::atomic<std::uintptr_t> gCocosCurrentContext{0}, gCocosCurrentSurface{0}, gCocosCurrentDisplay{0};
std::atomic<std::uintptr_t> gLastGlWindow{0}, gLastGlSurface{0}, gLastGlDisplay{0}, gLastGlContext{0};

EGLBoolean EGLAPIENTRY observeEglDestroySurface(EGLDisplay display, EGLSurface surface) {
    auto original = gOriginalDestroySurface;
    if (!original) return EGL_FALSE;
    const bool isGameSurface = reinterpret_cast<std::uintptr_t>(surface) == gLastGlSurface.load();
    const auto tid = static_cast<long long>(syscall(SYS_gettid));
    const auto threadName = currentThreadName();
    const EGLBoolean result = original(display, surface);
    if (result == EGL_TRUE) {
        std::lock_guard<std::mutex> lock(gEglWindowOwnershipMutex);
        gEglWindowSurfaceOwners.erase(reinterpret_cast<std::uintptr_t>(surface));
    }
    const unsigned count = gObservedDestroySurfaceCount.fetch_add(1) + 1;
    if (result == EGL_TRUE && isGameSurface && gVulkanTakeoverActive.load(std::memory_order_acquire)) {
        gVulkanTakeoverActive.store(false, std::memory_order_release);
        gVulkanPbufferSurface.store(0, std::memory_order_release);
    }
    const bool releasedGameSurface = result == EGL_TRUE && isGameSurface &&
        tid != 0 && tid == gGlThreadTid.load() && gGameEglContextUnbound.load();
    if (releasedGameSurface) {
        gGameEglSurfaceDestroyed.store(true);
        log::info("FALKANA_EGL_RELEASE_STATE status=GAME_SURFACE_DESTROYED tid={} display={} surface={} context_unbound=yes next_step=ALLOW_NATIVE_VULKAN_SURFACE",
            tid, static_cast<void*>(display), static_cast<void*>(surface));
    }
    log::info("FALKANA_EGL_DESTROY_SURFACE event={} success={} game_surface={} tid={} thread={} display={} surface={} current_draw={} current_read={} current_context={} policy=OBSERVE_ONLY",
        count, result == EGL_TRUE ? "yes" : "no", isGameSurface ? "yes" : "no",
        tid, threadName, static_cast<void*>(display), static_cast<void*>(surface),
        static_cast<void*>(eglGetCurrentSurface(EGL_DRAW)),
        static_cast<void*>(eglGetCurrentSurface(EGL_READ)),
        static_cast<void*>(eglGetCurrentContext()));
    return result;
}

std::atomic<int> gLastNativeWidth{0}, gLastNativeHeight{0}, gLastNativeFormat{0};
std::atomic<int> gLastSurfaceWidth{0}, gLastSurfaceHeight{0};
std::mutex gVulkanWindowMutex;
ANativeWindow* gVulkanNativeWindow = nullptr;
extern std::atomic<bool> gVulkanSurfaceStarted;
extern std::atomic<bool> gVulkanSurfaceOwnershipBlockerReported;
std::atomic<int> gLastRed{0}, gLastGreen{0}, gLastBlue{0}, gLastAlpha{0}, gLastDepth{0}, gLastStencil{0};

bool isNativeVulkanSwapchainReady() {
    auto get = reinterpret_cast<FalkanaVkGetDiagnosticsFn>(
        dlsym(RTLD_DEFAULT, "falkana_vk_get_diagnostics_v1"));
    if (!get) return false;
    const auto* diagnostics = get();
    return diagnostics && diagnostics->abi_version == FALKANA_VK_BRIDGE_ABI_V1 &&
        diagnostics->struct_size >= sizeof(FalkanaVkDiagnosticsV1) &&
        (diagnostics->flags & FALKANA_VK_SWAPCHAIN_READY) != 0;
}

EGLSurface EGLAPIENTRY observeEglCreateWindowSurface(
    EGLDisplay display, EGLConfig config, EGLNativeWindowType window, const EGLint* attributes
) {
    auto original = gOriginalCreateWindowSurface;
    if (!original) return EGL_NO_SURFACE;

    const unsigned count = gWindowSurfaceObservationCount.fetch_add(1) + 1;
    const auto threadName = currentThreadName();
    const auto tid = static_cast<long long>(syscall(SYS_gettid));
    const bool glThreadCandidate = isGlSurfaceViewThreadName(threadName);
    int nw = 0, nh = 0, nf = 0, sw = 0, sh = 0;
    int red = 0, green = 0, blue = 0, alpha = 0, depth = 0, stencil = 0;
    EGLint value = 0;
#if defined(GEODE_IS_ANDROID64)
    if (window) {
        auto* nativeWindow = reinterpret_cast<ANativeWindow*>(window);
        nw = ANativeWindow_getWidth(nativeWindow);
        nh = ANativeWindow_getHeight(nativeWindow);
        nf = ANativeWindow_getFormat(nativeWindow);
    }
#endif
    if (config) {
        if (eglGetConfigAttrib(display, config, EGL_RED_SIZE, &value)) red = value;
        if (eglGetConfigAttrib(display, config, EGL_GREEN_SIZE, &value)) green = value;
        if (eglGetConfigAttrib(display, config, EGL_BLUE_SIZE, &value)) blue = value;
        if (eglGetConfigAttrib(display, config, EGL_ALPHA_SIZE, &value)) alpha = value;
        if (eglGetConfigAttrib(display, config, EGL_DEPTH_SIZE, &value)) depth = value;
        if (eglGetConfigAttrib(display, config, EGL_STENCIL_SIZE, &value)) stencil = value;
    }

    EGLSurface surface = EGL_NO_SURFACE;
    bool usedPbuffer = false;
    auto requested = reinterpret_cast<FalkanaVkStartupRequestedFn>(
        dlsym(RTLD_DEFAULT, "falkana_vk_startup_requested_v1"));
    const bool startupRequested = requested && requested() == 1;
    const bool eglWindowReleasedForVulkan =
        gGameEglContextUnbound.load(std::memory_order_acquire) &&
        gGameEglSurfaceDestroyed.load(std::memory_order_acquire);

    // On a GLThread SurfaceView window callback, EGL has not claimed this
    // incoming ANativeWindow yet. The early GLThread identity was captured at
    // eglGetDisplay, so Vulkan can take an unowned replacement window before
    // the original EGL call and Cocos can traverse on a same-size Pbuffer.
    // A window already present in the EGL ownership map is still rejected.
    const bool firstCocosWindowBeforeEglClaim =
        glThreadCandidate && tid != 0 &&
        tid == gFirstGlThreadTid.load(std::memory_order_acquire);
    const bool authorizedCocosRenderThread =
        (tid != 0 &&
         tid == gGlThreadTid.load(std::memory_order_acquire) &&
         gCocosThreadCorrelationValidated.load(std::memory_order_acquire)) ||
        firstCocosWindowBeforeEglClaim;
    const bool sceneFrameReady =
        gVulkanSceneCoverageReady.load(std::memory_order_acquire);
    const bool firstWindowHandoff = firstCocosWindowBeforeEglClaim &&
        !eglWindowReleasedForVulkan;
    // First-window handoff is an explicitly experimental opt-in: the first
    // complete Cocos frame is captured on the Pbuffer and then submitted to
    // Vulkan. Later handoffs require a previously complete captured frame.
    const bool takeoverSetting = (sceneFrameReady || firstWindowHandoff) &&
        authorizedCocosRenderThread &&
        startupRequested &&
        gVulkanShadersReady.load(std::memory_order_acquire) &&
        gVulkanCaptureEnabled.load(std::memory_order_acquire) &&
        !gVulkanTakeoverFailed.load(std::memory_order_acquire) &&
        (eglWindowReleasedForVulkan || firstWindowHandoff);
    // Full-scene parity is not yet certified. This diagnostic-only guard
    // referenced an undeclared symbol and did not actually gate takeover.
    // Keep the existing explicit startup/takeover checks unchanged.
    if (glThreadCandidate && startupRequested &&
        gVulkanShadersReady.load(std::memory_order_acquire) &&
        !eglWindowReleasedForVulkan) {
        log::warn("FALKANA_VK_WINDOW_TAKEOVER status=DEFERRED reason=WAITING_FOR_REAL_EGL_WINDOW_RELEASE context_unbound={} game_surface_destroyed={} action=KEEP_NATIVE_VULKAN_REQUEST_PENDING",
            gGameEglContextUnbound.load(std::memory_order_acquire) ? "yes" : "no",
            gGameEglSurfaceDestroyed.load(std::memory_order_acquire) ? "yes" : "no");
    }
    bool nativeWindowAlreadyEglOwned =
        gEglWindowOwnershipTrackingFailed.load(std::memory_order_acquire);
    if (window && !nativeWindowAlreadyEglOwned) {
        const auto nativeWindowKey = reinterpret_cast<std::uintptr_t>(window);
        std::lock_guard<std::mutex> lock(gEglWindowOwnershipMutex);
        for (const auto& owner : gEglWindowSurfaceOwners) {
            if (owner.second == nativeWindowKey) {
                nativeWindowAlreadyEglOwned = true;
                break;
            }
        }
        if (!nativeWindowAlreadyEglOwned &&
            gEglWindowPendingOwners.find(nativeWindowKey) != gEglWindowPendingOwners.end()) {
            nativeWindowAlreadyEglOwned = true;
        }
    }

    // For the initial window this runs before EGL's original call, so the
    // native window is still unclaimed. For later recreations, the release
    // flags above prove the previous EGL owner has let go. Cocos receives a
    // same-size Pbuffer while Vulkan owns the Android presentation surface.
    if (takeoverSetting && startupRequested && !gVulkanTakeoverFailed.load(std::memory_order_acquire) && gVulkanShadersReady.load(std::memory_order_acquire) && window && nw > 0 && nh > 0 && !nativeWindowAlreadyEglOwned) {
        EGLint surfaceBits = 0;
        const bool pbufferSupported =
            eglGetConfigAttrib(display, config, EGL_SURFACE_TYPE, &surfaceBits) &&
            (surfaceBits & EGL_PBUFFER_BIT) != 0;
        if (pbufferSupported) {
            bool vkSurfaceReady = false;
            if (!gVulkanSurfaceStarted.load(std::memory_order_acquire)) {
                auto start = reinterpret_cast<int (*)(void*, std::uint32_t, std::uint32_t)>(
                    dlsym(RTLD_DEFAULT, "falkana_vk_start_v1"));
                const bool backendStarted = start &&
                    start(reinterpret_cast<void*>(window), static_cast<std::uint32_t>(nw),
                          static_cast<std::uint32_t>(nh)) == 1;
                vkSurfaceReady = backendStarted && isNativeVulkanSwapchainReady();
                if (vkSurfaceReady) {
                    gVulkanSurfaceStarted.store(true, std::memory_order_release);
                } else if (backendStarted) {
                    auto stop = reinterpret_cast<void (*)()>(
                        dlsym(RTLD_DEFAULT, "falkana_vk_stop_v1"));
                    if (stop) stop();
                }
            } else {
                auto surfaceChanged = reinterpret_cast<void (*)(void*, std::uint32_t, std::uint32_t)>(
                    dlsym(RTLD_DEFAULT, "falkana_vk_surface_changed_v1"));
                if (surfaceChanged) {
                    auto* nativeWindow = reinterpret_cast<ANativeWindow*>(window);
                    ANativeWindow_acquire(nativeWindow);
                    surfaceChanged(nativeWindow,
                        static_cast<std::uint32_t>(nw), static_cast<std::uint32_t>(nh));
                    ANativeWindow_release(nativeWindow);
                    vkSurfaceReady = isNativeVulkanSwapchainReady();
                }
            }

            if (vkSurfaceReady) {
                const EGLint pbufferAttributes[] = {
                    EGL_WIDTH, nw, EGL_HEIGHT, nh, EGL_NONE
                };
                surface = eglCreatePbufferSurface(display, config, pbufferAttributes);
                if (surface != EGL_NO_SURFACE) {
                    usedPbuffer = true;
                    gVulkanPbufferSurface.store(reinterpret_cast<std::uintptr_t>(surface),
                        std::memory_order_release);
                    gVulkanTakeoverActive.store(true, std::memory_order_release);
                    uploadPendingRgba8Textures();
                    log::warn("FALKANA_VK_WINDOW_TAKEOVER status=ACTIVE mode=VULKAN_WINDOW_PLUS_EGL_PBUFFER native_size={}x{} pbuffer_size={}x{} safety=EXPERIMENTAL_SCENE_COVERAGE_NOT_YET_PROVEN",
                        nw, nh, nw, nh);
                } else {
                    auto stop = reinterpret_cast<void (*)()>(
                        dlsym(RTLD_DEFAULT, "falkana_vk_stop_v1"));
                    if (stop) stop();
                    gVulkanSurfaceStarted.store(false, std::memory_order_release);
                    gVulkanTakeoverActive.store(false, std::memory_order_release);
                    gVulkanPbufferSurface.store(0, std::memory_order_release);
                    gVulkanTakeoverFailed.store(true, std::memory_order_release);
                    gVulkanShadersReady.store(false, std::memory_order_release);
                    gVulkanCaptureEnabled.store(false, std::memory_order_release);
                    log::error("FALKANA_VK_WINDOW_TAKEOVER status=FALLBACK reason=EGL_PBUFFER_CREATE_FAILED egl_error=0x{:x}",
                        eglGetError());
                }
            } else {
                if (gVulkanSurfaceStarted.load(std::memory_order_acquire)) {
                    auto stop = reinterpret_cast<void (*)()>(
                        dlsym(RTLD_DEFAULT, "falkana_vk_stop_v1"));
                    if (stop) stop();
                    gVulkanSurfaceStarted.store(false, std::memory_order_release);
                    gVulkanShadersReady.store(false, std::memory_order_release);
                    gVulkanCaptureEnabled.store(false, std::memory_order_release);
                }
                gVulkanTakeoverFailed.store(true, std::memory_order_release);
                log::error("FALKANA_VK_WINDOW_TAKEOVER status=FALLBACK reason=VULKAN_SURFACE_START_OR_RECREATE_FAILED");
            }
        } else {
            if (gVulkanSurfaceStarted.load(std::memory_order_acquire)) {
                auto stop = reinterpret_cast<void (*)()>(
                    dlsym(RTLD_DEFAULT, "falkana_vk_stop_v1"));
                if (stop) stop();
                gVulkanSurfaceStarted.store(false, std::memory_order_release);
                gVulkanShadersReady.store(false, std::memory_order_release);
                gVulkanCaptureEnabled.store(false, std::memory_order_release);
            }
            gVulkanTakeoverFailed.store(true, std::memory_order_release);
            log::error("FALKANA_VK_WINDOW_TAKEOVER status=FALLBACK reason=CONFIG_WITHOUT_EGL_PBUFFER_BIT surface_bits=0x{:x}",
                surfaceBits);
        }
    }

    if (takeoverSetting && startupRequested && !gVulkanShadersReady.load(std::memory_order_acquire)) {
        log::error("FALKANA_VK_WINDOW_TAKEOVER status=FALLBACK reason=VULKAN_SHADERS_NOT_READY");
    }
    if (takeoverSetting && startupRequested && nativeWindowAlreadyEglOwned) {
        log::error("FALKANA_VK_WINDOW_TAKEOVER status=FALLBACK reason=NATIVE_WINDOW_ALREADY_CONNECTED_BY_EGL");
    }
    if (surface == EGL_NO_SURFACE) {
        // Mark the native window pending before the real EGL call so a second
        // thread cannot race the ownership check while EGL is connecting it.
        const auto nativeWindowKey = reinterpret_cast<std::uintptr_t>(window);
        bool pendingTracked = false;
        if (window) {
            try {
                std::lock_guard<std::mutex> lock(gEglWindowOwnershipMutex);
                pendingTracked = gEglWindowPendingOwners.insert(nativeWindowKey).second;
            } catch (...) {
                gEglWindowOwnershipTrackingFailed.store(true, std::memory_order_release);
            }
        }
        // Normal safe path: preserve the original system EGL window surface.
        surface = original(display, config, window, attributes);
        if (window) {
            try {
                std::lock_guard<std::mutex> lock(gEglWindowOwnershipMutex);
                if (pendingTracked) gEglWindowPendingOwners.erase(nativeWindowKey);
                if (surface != EGL_NO_SURFACE) {
                    gEglWindowSurfaceOwners.emplace(reinterpret_cast<std::uintptr_t>(surface),
                        nativeWindowKey);
                }
            } catch (...) {
                gEglWindowOwnershipTrackingFailed.store(true, std::memory_order_release);
                log::error("FALKANA_EGL_WINDOW_OWNERSHIP status=UNRELIABLE reason=HOST_ALLOCATION_FAILURE takeover=DISABLED");
            }
        }
    }
    if (surface != EGL_NO_SURFACE) {
        (void)eglQuerySurface(display, surface, EGL_WIDTH, &sw);
        (void)eglQuerySurface(display, surface, EGL_HEIGHT, &sh);
    }
    const auto currentContext = eglGetCurrentContext();
    if (glThreadCandidate) {
        gGlThreadWindowCount.fetch_add(1);
        long long expectedGlTid = 0;
        const bool glTidLockedHere = gGlThreadTid.compare_exchange_strong(expectedGlTid, tid);
        if (!glTidLockedHere && expectedGlTid != tid) {
            log::error("FALKANA_GLTHREAD_TID_CONFLICT source=eglCreateWindowSurface candidate_tid={} locked_tid={} thread={}",
                tid, expectedGlTid, threadName);
        }
        if (surface != EGL_NO_SURFACE) {
            gGameEglContextUnbound.store(false, std::memory_order_release);
            gGameEglSurfaceDestroyed.store(false, std::memory_order_release);
            gVulkanSurfaceOwnershipBlockerReported.store(false, std::memory_order_release);
        }
        gLastGlWindow.store(reinterpret_cast<std::uintptr_t>(window));
#if defined(GEODE_IS_ANDROID64)
        if (window) {
            auto* nextWindow = reinterpret_cast<ANativeWindow*>(window);
            std::lock_guard<std::mutex> lock(gVulkanWindowMutex);
            ANativeWindow_acquire(nextWindow);
            if (gVulkanNativeWindow) ANativeWindow_release(gVulkanNativeWindow);
            gVulkanNativeWindow = nextWindow;
        }
#endif
        gLastGlSurface.store(reinterpret_cast<std::uintptr_t>(surface));
        gLastGlDisplay.store(reinterpret_cast<std::uintptr_t>(display));
        gLastGlContext.store(reinterpret_cast<std::uintptr_t>(currentContext));
        gLastNativeWidth.store(nw); gLastNativeHeight.store(nh); gLastNativeFormat.store(nf);
        gLastSurfaceWidth.store(sw); gLastSurfaceHeight.store(sh);
        gLastRed.store(red); gLastGreen.store(green); gLastBlue.store(blue);
        gLastAlpha.store(alpha); gLastDepth.store(depth); gLastStencil.store(stencil);
    }

    // Non-takeover recreation remains passive. The experimental path already
    // recreated the Vulkan surface before creating the replacement pbuffer.
    if (!usedPbuffer && glThreadCandidate &&
        tid == gGlThreadTid.load(std::memory_order_acquire) &&
        surface != EGL_NO_SURFACE &&
        gCocosThreadCorrelationValidated.load(std::memory_order_acquire) &&
        gVulkanSurfaceStarted.load(std::memory_order_acquire) && window) {
        auto surfaceChanged = reinterpret_cast<void (*)(void*, std::uint32_t, std::uint32_t)>(
            dlsym(RTLD_DEFAULT, "falkana_vk_surface_changed_v1"));
        if (surfaceChanged) {
            auto* nativeWindow = reinterpret_cast<ANativeWindow*>(window);
            ANativeWindow_acquire(nativeWindow);
            surfaceChanged(nativeWindow,
                static_cast<std::uint32_t>(std::max(sw, 0)),
                static_cast<std::uint32_t>(std::max(sh, 0)));
            ANativeWindow_release(nativeWindow);
            log::info("FALKANA_VK_SURFACE_RECREATE status=REQUESTED egl_surface=UNCHANGED frame_presented=NO");
        }
    }

    if (count <= 16 || glThreadCandidate) {
        const char* eglVendor = eglQueryString(display, EGL_VENDOR);
        const char* eglVersion = eglQueryString(display, EGL_VERSION);
        log::info("FALKANA_EGL_WINDOW_OBSERVER event={} success={} tid={} thread={} gl_thread_candidate={} display={} config={} native_window={} native_size={}x{} native_format={} surface={} surface_size={}x{} current_context={} surface_kind={}",
            count, surface != EGL_NO_SURFACE ? "yes" : "no", tid, threadName,
            glThreadCandidate ? "yes" : "no", static_cast<void*>(display),
            static_cast<void*>(config), static_cast<void*>(window), nw, nh, nf,
            static_cast<void*>(surface), sw, sh, static_cast<void*>(currentContext),
            usedPbuffer ? "PBUFFER_TAKEOVER" : "SYSTEM_WINDOW");
        log::info("FALKANA_EGL_WINDOW_CONFIG event={} rgba={}/{}/{}/{} depth={} stencil={} egl_vendor={} egl_version={}",
            count, red, green, blue, alpha, depth, stencil,
            eglVendor ? eglVendor : "unknown", eglVersion ? eglVersion : "unknown");
    }
    return surface;
}

EGLBoolean EGLAPIENTRY observeEglChooseConfig(
    EGLDisplay display, const EGLint* attributes, EGLConfig* configs,
    EGLint configSize, EGLint* numConfig
) {
    auto original = gOriginalChooseConfig;
    if (!original) return EGL_FALSE;
    const EGLBoolean result = original(display, attributes, configs, configSize, numConfig);
    const unsigned event = gObservedChooseConfigCount.fetch_add(1) + 1;
    const auto tid = static_cast<long long>(syscall(SYS_gettid));
    const auto threadName = currentThreadName();
    const bool selectedThread = tid != 0 && tid == gGlThreadTid.load();
    if (selectedThread || event <= 8) {
        EGLint requestedRenderable = 0, requestedSurface = 0;
        if (attributes) {
            for (unsigned i = 0; i < 128 && attributes[i] != EGL_NONE; i += 2) {
                if (attributes[i] == EGL_RENDERABLE_TYPE) requestedRenderable = attributes[i + 1];
                if (attributes[i] == EGL_SURFACE_TYPE) requestedSurface = attributes[i + 1];
            }
        }
        log::info("FALKANA_EGL_CHOOSE_CONFIG event={} success={} tid={} thread={} selected_glthread={} returned={} capacity={} display={} renderable_request=0x{:x} surface_request=0x{:x}",
            event, result == EGL_TRUE ? "yes" : "no", tid, threadName,
            selectedThread ? "yes" : "no", numConfig ? *numConfig : 0, configSize,
            static_cast<void*>(display), requestedRenderable, requestedSurface);
        if (result == EGL_TRUE && configs && numConfig && *numConfig > 0) {
            const EGLint keys[] = {EGL_RED_SIZE,EGL_GREEN_SIZE,EGL_BLUE_SIZE,EGL_ALPHA_SIZE,
                EGL_DEPTH_SIZE,EGL_STENCIL_SIZE,EGL_SURFACE_TYPE,EGL_RENDERABLE_TYPE,
                EGL_SAMPLE_BUFFERS,EGL_SAMPLES};
            for (EGLint i = 0; i < *numConfig && i < configSize && i < 8; ++i) {
                EGLint values[10]{};
                for (unsigned k = 0; k < 10; ++k) {
                    if (!eglGetConfigAttrib(display, configs[i], keys[k], &values[k])) values[k] = -1;
                }
                log::info("FALKANA_EGL_CONFIG_CAPTURE event={} index={} config={} rgba={}/{}/{}/{} depth={} stencil={} surface_bits=0x{:x} renderable_bits=0x{:x} sample_buffers={} samples={}",
                    event, i, static_cast<void*>(configs[i]), values[0], values[1], values[2], values[3],
                    values[4], values[5], values[6], values[7], values[8], values[9]);
                const EGLint extraKeys[] = {EGL_CONFIG_ID, EGL_NATIVE_VISUAL_ID, EGL_CONFIG_CAVEAT,
                    EGL_COLOR_BUFFER_TYPE, EGL_LEVEL, EGL_CONFORMANT, EGL_MIN_SWAP_INTERVAL,
                    EGL_MAX_SWAP_INTERVAL, EGL_MAX_PBUFFER_WIDTH, EGL_MAX_PBUFFER_HEIGHT};
                EGLint extra[10]{};
                for (unsigned k = 0; k < 10; ++k) {
                    if (!eglGetConfigAttrib(display, configs[i], extraKeys[k], &extra[k])) extra[k] = -1;
                }
                log::info("FALKANA_EGL_CONFIG_EXTRA event={} index={} config_id={} native_visual_id={} caveat=0x{:x} color_buffer_type=0x{:x} level={} conformant=0x{:x} swap_interval={}/{} max_pbuffer={}x{}",
                    event, i, extra[0], extra[1], extra[2], extra[3], extra[4], extra[5],
                    extra[6], extra[7], extra[8], extra[9]);
            }
        }
    }
    return result;
}

EGLBoolean EGLAPIENTRY observeEglMakeCurrent(
    EGLDisplay display, EGLSurface draw, EGLSurface read, EGLContext context
) {
    auto original = gOriginalMakeCurrent;
    if (!original) return EGL_FALSE;
    const EGLBoolean result = original(display, draw, read, context);
    const unsigned count = gObservedMakeCurrentCount.fetch_add(1) + 1;
    const auto threadName = currentThreadName();
    const auto tid = static_cast<long long>(syscall(SYS_gettid));
    const bool releasedGameBinding = result == EGL_TRUE &&
        draw == EGL_NO_SURFACE && read == EGL_NO_SURFACE &&
        context == EGL_NO_CONTEXT && tid == gGlThreadTid.load() && tid != 0;
    if (releasedGameBinding) {
        gGameEglContextUnbound.store(true);
        log::info("FALKANA_EGL_RELEASE_STATE status=GAME_CONTEXT_UNBOUND tid={} display={} egl_draw={} egl_read={} egl_context={} next_step=WAIT_FOR_GAME_SURFACE_DESTROY",
            tid, static_cast<void*>(display), static_cast<void*>(draw), static_cast<void*>(read), static_cast<void*>(context));
    }
    const bool glThread = isGlSurfaceViewThreadName(threadName);
    const bool sameCocosTid = tid == gGlThreadTid.load() && tid != 0;
    if (result == EGL_TRUE && context != EGL_NO_CONTEXT && (glThread || sameCocosTid)) {
        gCocosCurrentContext.store(reinterpret_cast<std::uintptr_t>(context));
        gCocosCurrentSurface.store(reinterpret_cast<std::uintptr_t>(draw));
        gCocosCurrentDisplay.store(reinterpret_cast<std::uintptr_t>(display));
    }
    // This observer deliberately calls only the original system EGL function.
    // It never substitutes a handle or changes the current context.
    if (count <= 32 || glThread || sameCocosTid) {
        log::info("FALKANA_EGL_MAKE_CURRENT_OBSERVER event={} success={} tid={} thread={} gl_thread_candidate={} same_cocos_tid={} display={} draw={} read={} requested_context={} current_system_context={}",
            count, result == EGL_TRUE ? "yes" : "no", tid, threadName,
            glThread ? "yes" : "no", sameCocosTid ? "yes" : "no", static_cast<void*>(display),
            static_cast<void*>(draw), static_cast<void*>(read),
            static_cast<void*>(context), static_cast<void*>(eglGetCurrentContext()));
    }
    return result;
}

EGLBoolean EGLAPIENTRY observeEglSwapBuffers(EGLDisplay display, EGLSurface surface) {
    auto original = gOriginalSwapBuffers;
    if (!original) return EGL_FALSE;
    const EGLBoolean result = original(display, surface);
    if (result == EGL_TRUE) renderValidatedVulkanFrameAfterEglSwap(surface);
    const unsigned count = gObservedSwapCount.fetch_add(1) + 1;
    const auto threadName = currentThreadName();
    const auto tid = static_cast<long long>(syscall(SYS_gettid));
    const bool glThread = isGlSurfaceViewThreadName(threadName);
    const auto currentContext = eglGetCurrentContext();
    const bool sameCocosTid = tid == gGlThreadTid.load() && tid != 0;
    const bool cocosSurfaceMatch = reinterpret_cast<std::uintptr_t>(surface) == gLastGlSurface.load() ||
        reinterpret_cast<std::uintptr_t>(surface) == gCocosCurrentSurface.load();
    const bool cocosContextMatch = reinterpret_cast<std::uintptr_t>(currentContext) == gCocosCurrentContext.load() && currentContext != EGL_NO_CONTEXT;
    const bool cocosCandidate = sameCocosTid || cocosSurfaceMatch || cocosContextMatch;
    if (count <= 8 || count % 300 == 0) {
        log::info("FALKANA_EGL_SWAP_OBSERVER event={} success={} tid={} thread={} gl_thread_candidate={} same_cocos_tid={} cocos_surface_match={} cocos_context_match={} cocos_candidate={} display={} surface={} current_system_context={} tracked_cocos_context={} tracked_cocos_surface={}",
            count, result == EGL_TRUE ? "yes" : "no", tid, threadName,
            glThread ? "yes" : "no", sameCocosTid ? "yes" : "no",
            cocosSurfaceMatch ? "yes" : "no", cocosContextMatch ? "yes" : "no",
            cocosCandidate ? "yes" : "no", static_cast<void*>(display),
            static_cast<void*>(surface), static_cast<void*>(currentContext),
            reinterpret_cast<void*>(gCocosCurrentContext.load()),
            reinterpret_cast<void*>(gCocosCurrentSurface.load()));
    }
    return result;
}

template<class Fn, class Detour>
bool installPassThroughEglObserver(const char* name, Detour detour, Fn& originalOut,
                                   tulip::hook::AbstractFunction abstract) {
    void* target = dlsym(RTLD_DEFAULT, name);
    if (!target) {
        log::error("FALKANA_EGL_LIFECYCLE_OBSERVER symbol={} status=SKIPPED reason=SYSTEM_SYMBOL_NOT_FOUND", name);
        return false;
    }
    Dl_info ownerInfo{};
    const char* owner = symbolOwner(target, ownerInfo);
    if (!owner || !std::strstr(owner, "libEGL.so")) {
        log::error("FALKANA_EGL_LIFECYCLE_OBSERVER symbol={} status=SKIPPED reason=UNEXPECTED_OWNER owner={}", name, owner ? owner : "unknown");
        return false;
    }
    tulip::hook::WrapperMetadata metadata{
        .m_convention = geode::hook::createConvention(tulip::hook::TulipConvention::Default),
        .m_abstract = abstract
    };
    auto wrapped = geode::hook::createWrapper(target, metadata);
    if (wrapped.isErr()) {
        log::error("FALKANA_EGL_LIFECYCLE_OBSERVER symbol={} status=SKIPPED reason=ORIGINAL_WRAPPER_FAILED error={}", name, wrapped.unwrapErr());
        return false;
    }
    originalOut = reinterpret_cast<Fn>(wrapped.unwrap());
    auto hook = Mod::get()->hook(target, detour, std::string("Falkana observe ") + name,
                                 tulip::hook::TulipConvention::Default);
    if (hook.isErr()) {
        originalOut = nullptr;
        log::error("FALKANA_EGL_LIFECYCLE_OBSERVER symbol={} status=SKIPPED reason=HOOK_INSTALL_FAILED error={}", name, hook.unwrapErr());
        return false;
    }
    gEglObservationHooks.push_back(hook.unwrap());
    log::info("FALKANA_EGL_LIFECYCLE_OBSERVER symbol={} status=INSTALLED owner={} mode=PASS_THROUGH_ONLY", name, owner);
    return true;
}

bool installEglLifecycleObservers() {
#if defined(GEODE_IS_ANDROID64)
    const bool getDisplayOk = installPassThroughEglObserver(
        "eglGetDisplay", &observeEglGetDisplay, gOriginalGetDisplay,
        tulip::hook::AbstractFunction::from<EGLDisplay(EGLNativeDisplayType)>());
    const bool initializeOk = installPassThroughEglObserver(
        "eglInitialize", &observeEglInitialize, gOriginalInitialize,
        tulip::hook::AbstractFunction::from<EGLBoolean(EGLDisplay, EGLint*, EGLint*)>());
    const bool chooseConfigOk = installPassThroughEglObserver(
        "eglChooseConfig", &observeEglChooseConfig, gOriginalChooseConfig,
        tulip::hook::AbstractFunction::from<EGLBoolean(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*)>());
    const bool createContextOk = installPassThroughEglObserver(
        "eglCreateContext", &observeEglCreateContext, gOriginalCreateContext,
        tulip::hook::AbstractFunction::from<EGLContext(EGLDisplay, EGLConfig, EGLContext, const EGLint*)>());
    const bool destroyContextOk = installPassThroughEglObserver(
        "eglDestroyContext", &observeEglDestroyContext, gOriginalDestroyContext,
        tulip::hook::AbstractFunction::from<EGLBoolean(EGLDisplay, EGLContext)>());
    const bool destroySurfaceOk = installPassThroughEglObserver(
        "eglDestroySurface", &observeEglDestroySurface, gOriginalDestroySurface,
        tulip::hook::AbstractFunction::from<EGLBoolean(EGLDisplay, EGLSurface)>());
    const bool makeCurrentOk = installPassThroughEglObserver(
        "eglMakeCurrent", &observeEglMakeCurrent, gOriginalMakeCurrent,
        tulip::hook::AbstractFunction::from<EGLBoolean(EGLDisplay, EGLSurface, EGLSurface, EGLContext)>());
    const bool swapOk = installPassThroughEglObserver(
        "eglSwapBuffers", &observeEglSwapBuffers, gOriginalSwapBuffers,
        tulip::hook::AbstractFunction::from<EGLBoolean(EGLDisplay, EGLSurface)>());
    log::info("FALKANA_EGL_LIFECYCLE_OBSERVER summary get_display={} initialize={} choose_config={} create_context={} destroy_context={} destroy_surface={} make_current={} swap_buffers={} policy=ORIGINAL_SYSTEM_EGL_PASSTHROUGH redirect=NONE",
        getDisplayOk ? "installed" : "missing", initializeOk ? "installed" : "missing",
        chooseConfigOk ? "installed" : "missing", createContextOk ? "installed" : "missing", destroyContextOk ? "installed" : "missing",
        destroySurfaceOk ? "installed" : "missing", makeCurrentOk ? "installed" : "missing", swapOk ? "installed" : "missing");
    return getDisplayOk && initializeOk && chooseConfigOk && createContextOk && destroyContextOk && destroySurfaceOk && makeCurrentOk && swapOk;
#else
    return false;
#endif
}

bool installEglCreateWindowSurfaceObserver() {
#if defined(GEODE_IS_ANDROID64)
    void* target = dlsym(RTLD_DEFAULT, "eglCreateWindowSurface");
    if (!target) {
        log::error("FALKANA_EGL_WINDOW_OBSERVER status=SKIPPED reason=SYSTEM_SYMBOL_NOT_FOUND");
        return false;
    }

    Dl_info ownerInfo{};
    const char* owner = symbolOwner(target, ownerInfo);
    if (!owner || !std::strstr(owner, "libEGL.so")) {
        log::error("FALKANA_EGL_WINDOW_OBSERVER status=SKIPPED reason=UNEXPECTED_SYMBOL_OWNER owner={}",
                   owner ? owner : "unknown");
        return false;
    }

    // Prepare a callable original-function wrapper before enabling the hook.
    // The hook observes the system call; it never redirects it to ANGLE.
    tulip::hook::WrapperMetadata metadata{
        .m_convention = geode::hook::createConvention(tulip::hook::TulipConvention::Default),
        .m_abstract = tulip::hook::AbstractFunction::from<EGLSurface(EGLDisplay, EGLConfig, EGLNativeWindowType, const EGLint*)>()
    };
    auto wrapped = geode::hook::createWrapper(target, metadata);
    if (wrapped.isErr()) {
        log::error("FALKANA_EGL_WINDOW_OBSERVER status=SKIPPED reason=ORIGINAL_WRAPPER_FAILED error={}",                   wrapped.unwrapErr());
        return false;
    }

    gOriginalCreateWindowSurface = reinterpret_cast<CreateWindowSurfaceFn>(wrapped.unwrap());
    auto hook = Mod::get()->hook(
        target, &observeEglCreateWindowSurface,
        "Falkana observe eglCreateWindowSurface",
        tulip::hook::TulipConvention::Default
    );
    if (hook.isErr()) {
        gOriginalCreateWindowSurface = nullptr;
        log::error("FALKANA_EGL_WINDOW_OBSERVER status=SKIPPED reason=HOOK_INSTALL_FAILED error={}",
                   hook.unwrapErr());
        return false;
    }

    gEglObservationHooks.push_back(hook.unwrap());
    log::info("FALKANA_EGL_WINDOW_OBSERVER status=INSTALLED symbol_owner={} mode=PASS_THROUGH_DEFAULT_OPTIONAL_PBUFFER_TAKEOVER makecurrent_hook=PASS_THROUGH swap_hook=POST_ORIGINAL_VULKAN_PRESENT",
              owner);
    return true;
#else
    return false;
#endif
}

void rollbackAngleEglHooks();
bool resolveAngleEglFunctions();
void runAnglePrivateVulkanProbe();
bool installAngleEglHooks();
#define FALKANA_DECLARE_EGL(name) decltype(&::name) gAngle_##name = nullptr; decltype(&::name) gSystem_##name = nullptr
FALKANA_DECLARE_EGL(eglGetDisplay); FALKANA_DECLARE_EGL(eglInitialize); FALKANA_DECLARE_EGL(eglTerminate); FALKANA_DECLARE_EGL(eglGetConfigs); FALKANA_DECLARE_EGL(eglChooseConfig); FALKANA_DECLARE_EGL(eglGetConfigAttrib); FALKANA_DECLARE_EGL(eglCreateWindowSurface); FALKANA_DECLARE_EGL(eglCreatePbufferSurface); FALKANA_DECLARE_EGL(eglDestroySurface); FALKANA_DECLARE_EGL(eglQuerySurface); FALKANA_DECLARE_EGL(eglCreateContext); FALKANA_DECLARE_EGL(eglDestroyContext); FALKANA_DECLARE_EGL(eglMakeCurrent); FALKANA_DECLARE_EGL(eglGetCurrentContext); FALKANA_DECLARE_EGL(eglGetCurrentSurface); FALKANA_DECLARE_EGL(eglGetCurrentDisplay); FALKANA_DECLARE_EGL(eglQueryContext); FALKANA_DECLARE_EGL(eglWaitGL); FALKANA_DECLARE_EGL(eglWaitNative); FALKANA_DECLARE_EGL(eglSwapBuffers); FALKANA_DECLARE_EGL(eglCopyBuffers); FALKANA_DECLARE_EGL(eglGetError); FALKANA_DECLARE_EGL(eglQueryString); FALKANA_DECLARE_EGL(eglBindAPI); FALKANA_DECLARE_EGL(eglQueryAPI); FALKANA_DECLARE_EGL(eglReleaseThread); FALKANA_DECLARE_EGL(eglSurfaceAttrib); FALKANA_DECLARE_EGL(eglBindTexImage); FALKANA_DECLARE_EGL(eglReleaseTexImage); FALKANA_DECLARE_EGL(eglSwapInterval); FALKANA_DECLARE_EGL(eglGetProcAddress);
#undef FALKANA_DECLARE_EGL

bool isAngleGameThread() {
    const auto tid = static_cast<long long>(syscall(SYS_gettid));
    return gAngleGameThreadRouting.load() && tid != 0 && tid == gGlThreadTid.load();
}
using AngleGlGetString = const unsigned char* (*)(unsigned int);
using AngleGetPlatformDisplay = EGLDisplay (*)(EGLenum, void*, const EGLint*);
AngleGlGetString gAngleGlGetString = nullptr;
AngleGetPlatformDisplay gAngleGetPlatformDisplayExt = nullptr;
constexpr EGLenum FALKANA_EGL_PLATFORM_ANGLE = 0x3202;
constexpr EGLint FALKANA_EGL_PLATFORM_ANGLE_TYPE = 0x3203;
constexpr EGLint FALKANA_EGL_PLATFORM_ANGLE_TYPE_VULKAN = 0x3450;

bool isPinnedArm64Elf(const geode::ByteVector& bytes) {
    if (bytes.size() < sizeof(Elf64_Ehdr)) return false;
    Elf64_Ehdr header{};
    std::memcpy(&header, bytes.data(), sizeof(header));
    return header.e_ident[EI_MAG0] == ELFMAG0 &&
           header.e_ident[EI_MAG1] == ELFMAG1 &&
           header.e_ident[EI_MAG2] == ELFMAG2 &&
           header.e_ident[EI_MAG3] == ELFMAG3 &&
           header.e_ident[EI_CLASS] == ELFCLASS64 &&
           header.e_ident[EI_DATA] == ELFDATA2LSB &&
           header.e_machine == EM_AARCH64;
}

bool stageAndLoadNativeVulkanBridge() {
#if defined(GEODE_IS_ANDROID64)
    static void* bridgeHandle = nullptr;
    if (bridgeHandle) return true;
    auto* mod = Mod::get();
    if (!mod) {
        log::error("FALKANA_VK_GEODE_BRIDGE status=FAIL reason=MOD_HANDLE_UNAVAILABLE");
        return false;
    }

    const auto resourceDir = mod->getResourcesDir() / "vulkan";
    const auto runtimeDir = mod->getTempDir() / "vulkan-runtime";
    if (!utils::file::createDirectoryAll(runtimeDir)) {
        log::error("FALKANA_VK_GEODE_BRIDGE status=FAIL reason=RUNTIME_DIRECTORY_CREATE_FAILED path={}",
                   runtimeDir.string());
        return false;
    }

    const char* libraries[] = {
        "libfalkana_vulkan_backend.so",
        "libfalkana_vk_early_bridge.so"
    };
    for (const char* name : libraries) {
        const auto source = resourceDir / name;
        const auto destination = runtimeDir / name;
        auto readResult = utils::file::readBinary(source);
        if (!readResult) {
            log::error("FALKANA_VK_GEODE_BRIDGE status=FAIL reason=RESOURCE_READ_FAILED file={} path={}",
                       name, source.string());
            return false;
        }
        auto bytes = std::move(readResult).unwrap();
        if (!isPinnedArm64Elf(bytes)) {
            log::error("FALKANA_VK_GEODE_BRIDGE status=FAIL reason=RESOURCE_NOT_ARM64_ELF file={} bytes={}",
                       name, bytes.size());
            return false;
        }
        auto writeResult = utils::file::writeBinary(destination, bytes);
        if (!writeResult) {
            log::error("FALKANA_VK_GEODE_BRIDGE status=FAIL reason=RUNTIME_COPY_FAILED file={} path={}",
                       name, destination.string());
            return false;
        }
        log::info("FALKANA_VK_GEODE_BRIDGE staged file={} bytes={} path={}",
                  name, bytes.size(), destination.string());
    }

    const auto bridgePath = runtimeDir / "libfalkana_vk_early_bridge.so";
    dlerror();
    bridgeHandle = dlopen(bridgePath.string().c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (!bridgeHandle) {
        const char* error = dlerror();
        log::error("FALKANA_VK_GEODE_BRIDGE status=FAIL reason=DLOPEN_FAILED error={}",
                   error ? error : "unknown");
        return false;
    }

    using BootstrapInitFn = int (*)();
    auto initialize = reinterpret_cast<BootstrapInitFn>(
        dlsym(bridgeHandle, "falkana_vk_bootstrap_init_v1"));
    if (!initialize) {
        const char* error = dlerror();
        log::error("FALKANA_VK_GEODE_BRIDGE status=FAIL reason=BOOTSTRAP_EXPORT_MISSING error={}",
                   error ? error : "unknown");
        dlclose(bridgeHandle);
        bridgeHandle = nullptr;
        return false;
    }

    const int initialized = initialize();
    log::info("FALKANA_VK_GEODE_BRIDGE status={} load_order=GEODE_EARLY_LOAD_BEFORE_EGL_CALLS bootstrap_init={}",
              initialized == 1 ? "READY" : "LOADED_INIT_FAILED",
              initialized == 1 ? "PASS" : "FAIL");
    return initialized == 1;
#else
    return false;
#endif
}


bool loadNativeVulkanSpriteShaders() {
#if defined(GEODE_IS_ANDROID64)
    using LoadShadersFn = int (*)(const void*, std::size_t, const void*, std::size_t);
    auto loadShaders = reinterpret_cast<LoadShadersFn>(
        dlsym(RTLD_DEFAULT, "falkana_vk_load_sprite_shaders_v1"));
    if (!loadShaders) {
        log::error("FALKANA_VK_SHADER_MODULES status=FAIL reason=BRIDGE_EXPORT_MISSING");
        return false;
    }
    const auto resourceDir = Mod::get()->getResourcesDir() / "vulkan" / "shaders";
    auto vertexResult = utils::file::readBinary(resourceDir / "sprite.vert.spv");
    auto fragmentResult = utils::file::readBinary(resourceDir / "sprite.frag.spv");
    if (!vertexResult || !fragmentResult) {
        log::error("FALKANA_VK_SHADER_MODULES status=FAIL reason=SPIRV_RESOURCE_READ_FAILED path={}",
                   resourceDir.string());
        return false;
    }
    auto vertex = std::move(vertexResult).unwrap();
    auto fragment = std::move(fragmentResult).unwrap();
    const auto validSpirv = [](const auto& bytes) {
        if (bytes.size() < 20 || (bytes.size() % 4u) != 0u) return false;
        std::uint32_t magic = 0;
        std::memcpy(&magic, bytes.data(), sizeof(magic));
        return magic == 0x07230203u;
    };
    if (!validSpirv(vertex) || !validSpirv(fragment)) {
        log::error("FALKANA_VK_SHADER_MODULES status=FAIL reason=INVALID_SPIRV_HEADER vertex_bytes={} fragment_bytes={}",
                   vertex.size(), fragment.size());
        return false;
    }
    const bool loaded = loadShaders(vertex.data(), vertex.size(), fragment.data(), fragment.size()) == 1;
    log::info("FALKANA_VK_SHADER_MODULES status={} vertex_bytes={} fragment_bytes={} graphics_pipeline=NOT_CREATED",
              loaded ? "PASS" : "FAIL", vertex.size(), fragment.size());
    return loaded;
#else
    return false;
#endif
}

void logAngleSymbol(void* handle, const char* library, const char* symbol) {
    void* address = handle ? dlsym(handle, symbol) : nullptr;
    Dl_info info{};
    const char* owner = symbolOwner(address, info);
    log::info("FALKANA_ANGLE_RUNTIME_SYMBOL library={} symbol={} available={} owner={}",
              library, symbol, address ? "yes" : "no", owner);
}

void stageAndLoadAngleRuntime() {
#if defined(GEODE_IS_ANDROID64)
    auto* mod = Mod::get();
    if (!mod) {
        log::error("FALKANA_ANGLE_RUNTIME status=FAIL reason=MOD_HANDLE_UNAVAILABLE");
        return;
    }

    const auto resourceDir = mod->getResourcesDir() / "angle";
    const auto runtimeDir = mod->getTempDir() / "angle-runtime";
    if (!utils::file::createDirectoryAll(runtimeDir)) {
        log::error("FALKANA_ANGLE_RUNTIME status=FAIL reason=RUNTIME_DIRECTORY_CREATE_FAILED path={}",
                   runtimeDir.string());
        return;
    }

    // The four libraries are embedded in the .geode package by CI. Copy them
    // into Geode's app-private per-mod runtime directory before dlopen.
    for (const auto& library : kAngleRuntimeLibraries) {
        const auto source = resourceDir / library.name;
        const auto destination = runtimeDir / library.name;
        auto readResult = utils::file::readBinary(source);
        if (!readResult) {
            log::error("FALKANA_ANGLE_RUNTIME status=FAIL reason=RESOURCE_READ_FAILED file={} path={}",
                       library.name, source.string());
            return;
        }

        auto bytes = std::move(readResult).unwrap();
        if (bytes.size() != library.expectedSize || !isPinnedArm64Elf(bytes)) {
            log::error("FALKANA_ANGLE_RUNTIME status=FAIL reason=RESOURCE_VALIDATION_FAILED file={} bytes={} expected_bytes={} arm64_elf=no_or_invalid",
                       library.name, bytes.size(), library.expectedSize);
            return;
        }

        auto writeResult = utils::file::writeBinary(destination, bytes);
        if (!writeResult) {
            log::error("FALKANA_ANGLE_RUNTIME status=FAIL reason=RUNTIME_COPY_FAILED file={} path={}",
                       library.name, destination.string());
            return;
        }
        log::info("FALKANA_ANGLE_RUNTIME staged file={} bytes={} path={}",
                  library.name, bytes.size(), destination.string());
    }

    // Load only uniquely named ANGLE DSOs, locally scoped. This does not
    // interpose system GLES, create an EGL context, or change Cocos GOT slots.
    struct LoadedLibrary { const char* name; void* handle; };
    std::vector<LoadedLibrary> loaded;
    const char* loadOrder[] = {
        "libGLESv2_angle.so",
        "libEGL_angle.so",
        "libGLESv1_CM_angle.so",
        "libfeature_support_angle.so"
    };

    for (const char* name : loadOrder) {
        const auto path = runtimeDir / name;
        dlerror();
        void* handle = dlopen(path.string().c_str(), RTLD_NOW | RTLD_LOCAL);
        if (!handle) {
            const char* error = dlerror();
            log::error("FALKANA_ANGLE_RUNTIME load=FAIL file={} error={}",
                       name, error ? error : "unknown dlopen error");
            log::warn("FALKANA_ANGLE_RUNTIME no EGL/GLES dispatch changes were made; Cocos remains on its current driver");
            return;
        }
        gAngleRuntimeHandles.push_back(handle);
        loaded.push_back({name, handle});
        if (std::strcmp(name, "libEGL_angle.so") == 0) gAngleEglHandle = handle;
        if (std::strcmp(name, "libGLESv2_angle.so") == 0) gAngleGlesHandle = handle;
        log::info("FALKANA_ANGLE_RUNTIME load=PASS file={} path={}", name, path.string());
    }

    auto findHandle = [&loaded](const char* name) -> void* {
        for (const auto& item : loaded) {
            if (std::strcmp(item.name, name) == 0) return item.handle;
        }
        return nullptr;
    };

    logAngleSymbol(findHandle("libEGL_angle.so"), "libEGL_angle.so", "eglGetProcAddress");
    logAngleSymbol(findHandle("libEGL_angle.so"), "libEGL_angle.so", "eglGetDisplay");
    logAngleSymbol(findHandle("libEGL_angle.so"), "libEGL_angle.so", "eglInitialize");
    logAngleSymbol(findHandle("libEGL_angle.so"), "libEGL_angle.so", "eglCreateContext");
    logAngleSymbol(findHandle("libEGL_angle.so"), "libEGL_angle.so", "eglMakeCurrent");
    logAngleSymbol(findHandle("libGLESv2_angle.so"), "libGLESv2_angle.so", "glGetString");
    logAngleSymbol(findHandle("libGLESv2_angle.so"), "libGLESv2_angle.so", "glDrawElements");
    logAngleSymbol(findHandle("libGLESv2_angle.so"), "libGLESv2_angle.so", "glDrawArrays");

    // Resolve ANGLE entry points now, while the runtime is loaded. The selective
    // EGL router is armed after all system-original trampolines are installed;
    // only the validated game GLThread will receive ANGLE handles.
    if (!resolveAngleEglFunctions()) {
        gAngleHandoffEnabled.store(false);
        log::error("FALKANA_ANGLE_RUNTIME status=READY_FAILED reason=ANGLE_EGL_ENTRYPOINT_RESOLUTION");
    } else {
        log::info("FALKANA_ANGLE_RUNTIME status=READY_FOR_THREAD_SELECTIVE_ROUTING backend=VULKAN");
    }
    log::info("FALKANA_ANGLE_RUNTIME status=LIBRARIES_LOADED_BEFORE_ROUTER egl_context_created=no frame_presented=no");
#else
    log::info("FALKANA_ANGLE_RUNTIME status=SKIPPED reason=ANDROID64_ONLY");
#endif
}



bool patchCocosGlesRelocations();
bool rollbackGlesRelocationPatches(const char* reason);

#define FWD(ret, name, params, args, fallback) ret EGLAPIENTRY falkana_##name params { if (gAngleHandoffEnabled.load() && isAngleGameThread() && gAngle_##name) return gAngle_##name args; return gSystem_##name ? gSystem_##name args : fallback; }
EGLDisplay EGLAPIENTRY falkana_eglGetDisplay(EGLNativeDisplayType d) {
    const auto tid = static_cast<long long>(syscall(SYS_gettid));
    const auto threadName = currentThreadName();
    if (gAngleHandoffEnabled.load() && isGlSurfaceViewThreadName(threadName)) {
        long long expected = 0;
        (void)gGlThreadTid.compare_exchange_strong(expected, tid);
        long long firstExpected = 0;
        (void)gFirstGlThreadTid.compare_exchange_strong(firstExpected, tid);
        if (gGlThreadTid.load() == tid && gAngleGetPlatformDisplayExt) {
            // Cocos GLES GOT slots must be safely redirectable BEFORE its first
            // EGL display/context is created. Never create an ANGLE context if
            // the relocation patch cannot be committed: that would leave EGL
            // handles owned by ANGLE while Cocos GLES calls still target system GLES.
            if (!gAngleGlesDispatchReady.load()) {
                if (!patchCocosGlesRelocations()) {
                    gAngleHandoffEnabled.store(false);
                    if (!gGlesSystemFallbackSafe.load()) {
                        log::error("FALKANA_ANGLE_ROUTE status=BLOCKED reason=PARTIAL_GLES_PATCH_ROLLBACK_FAILED tid={}", tid);
                        return EGL_NO_DISPLAY;
                    }
                    log::error("FALKANA_ANGLE_ROUTE status=FALLBACK_TO_SYSTEM reason=GLES_RELOCATION_COMMIT_FAILED tid={}", tid);
                    return gSystem_eglGetDisplay ? gSystem_eglGetDisplay(d) : EGL_NO_DISPLAY;
                }
                // The relocation patch is already committed. Mark it ready here so
                // eglMakeCurrent does not attempt the same 85 writes a second time.
                gAngleGlesDispatchReady.store(true);
                log::info("FALKANA_ANGLE_GLES_PATCH status=COMMITTED slots=85");
            }
            const EGLint attrs[] = {FALKANA_EGL_PLATFORM_ANGLE_TYPE, FALKANA_EGL_PLATFORM_ANGLE_TYPE_VULKAN, EGL_NONE};
            EGLDisplay angleDisplay = gAngleGetPlatformDisplayExt(FALKANA_EGL_PLATFORM_ANGLE, reinterpret_cast<void*>(d), attrs);
            if (angleDisplay != EGL_NO_DISPLAY) {
                gAngleGameThreadRouting.store(true);
                if (gAngleEglGetDisplayCalls.fetch_add(1) == 0) log::info("FALKANA_ANGLE_EGL_CALL eglGetDisplay routed=ANGLE backend=VULKAN tid={} display={}", tid, static_cast<void*>(angleDisplay));
                return angleDisplay;
            }
            const bool restored = rollbackGlesRelocationPatches("ANGLE_GET_PLATFORM_DISPLAY_FAILED");
            gGlesSystemFallbackSafe.store(restored);
            gAngleHandoffEnabled.store(false);
            if (!restored) {
                log::error("FALKANA_ANGLE_ROUTE status=BLOCKED reason=GLES_ROLLBACK_FAILED stage=GET_PLATFORM_DISPLAY tid={}", tid);
                return EGL_NO_DISPLAY;
            }
            log::error("FALKANA_ANGLE_ROUTE status=FALLBACK_TO_SYSTEM stage=GET_PLATFORM_DISPLAY tid={}", tid);
        }
    }
    return gSystem_eglGetDisplay ? gSystem_eglGetDisplay(d) : EGL_NO_DISPLAY;
}
FWD(EGLBoolean,eglInitialize,(EGLDisplay d,EGLint* a,EGLint* b),(d,a,b),EGL_FALSE)
FWD(EGLBoolean,eglTerminate,(EGLDisplay d),(d),EGL_FALSE)
FWD(EGLBoolean,eglGetConfigs,(EGLDisplay d,EGLConfig* c,EGLint n,EGLint* count),(d,c,n,count),EGL_FALSE)
FWD(EGLBoolean,eglChooseConfig,(EGLDisplay d,const EGLint* a,EGLConfig* c,EGLint n,EGLint* count),(d,a,c,n,count),EGL_FALSE)
FWD(EGLBoolean,eglGetConfigAttrib,(EGLDisplay d,EGLConfig c,EGLint a,EGLint* v),(d,c,a,v),EGL_FALSE)
FWD(EGLSurface,eglCreateWindowSurface,(EGLDisplay d,EGLConfig c,EGLNativeWindowType w,const EGLint* a),(d,c,w,a),EGL_NO_SURFACE)
FWD(EGLSurface,eglCreatePbufferSurface,(EGLDisplay d,EGLConfig c,const EGLint* a),(d,c,a),EGL_NO_SURFACE)
FWD(EGLBoolean,eglDestroySurface,(EGLDisplay d,EGLSurface s),(d,s),EGL_FALSE)
FWD(EGLBoolean,eglQuerySurface,(EGLDisplay d,EGLSurface s,EGLint a,EGLint* v),(d,s,a,v),EGL_FALSE)FWD(EGLContext,eglCreateContext,(EGLDisplay d,EGLConfig c,EGLContext share,const EGLint* a),(d,c,share,a),EGL_NO_CONTEXT)
FWD(EGLBoolean,eglDestroyContext,(EGLDisplay d,EGLContext c),(d,c),EGL_FALSE)
FWD(EGLContext,eglGetCurrentContext,(),(),EGL_NO_CONTEXT)
FWD(EGLSurface,eglGetCurrentSurface,(EGLint w),(w),EGL_NO_SURFACE)
FWD(EGLDisplay,eglGetCurrentDisplay,(),(),EGL_NO_DISPLAY)
FWD(EGLBoolean,eglQueryContext,(EGLDisplay d,EGLContext c,EGLint a,EGLint* v),(d,c,a,v),EGL_FALSE)
FWD(EGLBoolean,eglWaitGL,(),(),EGL_FALSE)
FWD(EGLBoolean,eglWaitNative,(EGLint e),(e),EGL_FALSE)
FWD(EGLBoolean,eglCopyBuffers,(EGLDisplay d,EGLSurface s,EGLNativePixmapType p),(d,s,p),EGL_FALSE)
FWD(EGLint,eglGetError,(),(),EGL_NOT_INITIALIZED)
FWD(const char*,eglQueryString,(EGLDisplay d,EGLint n),(d,n),nullptr)
FWD(EGLBoolean,eglBindAPI,(EGLenum a),(a),EGL_FALSE)
FWD(EGLenum,eglQueryAPI,(),(),EGL_OPENGL_ES_API)
FWD(EGLBoolean,eglReleaseThread,(),(),EGL_FALSE)
FWD(EGLBoolean,eglSurfaceAttrib,(EGLDisplay d,EGLSurface s,EGLint a,EGLint v),(d,s,a,v),EGL_FALSE)
FWD(EGLBoolean,eglBindTexImage,(EGLDisplay d,EGLSurface s,EGLint b),(d,s,b),EGL_FALSE)
FWD(EGLBoolean,eglReleaseTexImage,(EGLDisplay d,EGLSurface s,EGLint b),(d,s,b),EGL_FALSE)
FWD(EGLBoolean,eglSwapInterval,(EGLDisplay d,EGLint i),(d,i),EGL_FALSE)
__eglMustCastToProperFunctionPointerType EGLAPIENTRY falkana_eglGetProcAddress(const char* n) {
    if (gAngleHandoffEnabled.load() && isAngleGameThread() && gAngle_eglGetProcAddress) return gAngle_eglGetProcAddress(n);
    return gSystem_eglGetProcAddress ? gSystem_eglGetProcAddress(n) : nullptr;
}
bool patchCocosGlesRelocations();
bool patchCocosEglRelocations();
bool rollbackCocosEglRelocations(const char* reason);

EGLBoolean EGLAPIENTRY falkana_eglMakeCurrent(EGLDisplay d,EGLSurface draw,EGLSurface read,EGLContext c) {
    if (!isAngleGameThread()) return gSystem_eglMakeCurrent ? gSystem_eglMakeCurrent(d, draw, read, c) : EGL_FALSE;
    if (!gAngle_eglMakeCurrent) return EGL_FALSE;
    EGLBoolean r = gAngle_eglMakeCurrent(d, draw, read, c);
    unsigned n = gAngleEglMakeCurrentCalls.fetch_add(1) + 1;
    if (n <= 4) log::info("FALKANA_ANGLE_EGL_CALL eglMakeCurrent call={} success={} display={} draw={} context={}", n, r == EGL_TRUE ? "yes" : "no", static_cast<void*>(d), static_cast<void*>(draw), static_cast<void*>(c));
    if (r == EGL_TRUE && c != EGL_NO_CONTEXT) {
        gCocosCurrentContext.store(reinterpret_cast<std::uintptr_t>(c));
        gCocosCurrentSurface.store(reinterpret_cast<std::uintptr_t>(draw));
        gCocosCurrentDisplay.store(reinterpret_cast<std::uintptr_t>(d));
        if (!gAngleGlesDispatchReady.load()) {
            if (!patchCocosGlesRelocations()) {
                log::error("FALKANA_ANGLE_HANDOFF status=STOPPED reason=UNEXPECTED_POST_PREFLIGHT_GLES_PATCH_FAILURE");
                return EGL_FALSE;
            }
            gAngleGlesDispatchReady.store(true);
            log::info("FALKANA_ANGLE_HANDOFF status=GLES_DISPATCH_READY timing=AFTER_ANGLE_EGL_MAKE_CURRENT_BEFORE_COCOS_RENDERER_CALLBACK");
        }
    }
    return r;
}
EGLBoolean EGLAPIENTRY falkana_eglSwapBuffers(EGLDisplay d,EGLSurface s) {
    if (!isAngleGameThread()) return gSystem_eglSwapBuffers ? gSystem_eglSwapBuffers(d, s) : EGL_FALSE;
    if (!gAngle_eglSwapBuffers) return EGL_FALSE;
    EGLBoolean r = gAngle_eglSwapBuffers(d, s);
    unsigned n = gAngleEglSwapCalls.fetch_add(1) + 1;
    if (n == 1 || n % 600 == 0) log::info("FALKANA_ANGLE_EGL_PRESENT swaps={} success={} egl_owner=ANGLE", n, r == EGL_TRUE ? "yes" : "no");
    return r;
}
template<class Fn, class Detour>
bool installAngleEglHook(const char* name, Detour detour, Fn& originalOut,
                         tulip::hook::AbstractFunction abstract,
                         std::vector<geode::Hook*>& installed) {
    void* target = dlsym(RTLD_DEFAULT, name);
    if (!target) return false;
    Dl_info info{};
    const char* owner = symbolOwner(target, info);
    if (!owner || !std::strstr(owner, "libEGL.so")) {
        log::error("FALKANA_ANGLE_EGL_HOOK unexpected_owner symbol={} owner={}", name, owner ? owner : "unknown");
        return false;
    }
    tulip::hook::WrapperMetadata metadata{
        .m_convention = geode::hook::createConvention(tulip::hook::TulipConvention::Default),
        .m_abstract = abstract
    };
    auto wrapped = geode::hook::createWrapper(target, metadata);
    if (wrapped.isErr()) {
        log::error("FALKANA_ANGLE_EGL_HOOK original_wrapper_failed symbol={} error={}", name, wrapped.unwrapErr());
        return false;
    }
    originalOut = reinterpret_cast<Fn>(wrapped.unwrap());
    auto hook = Mod::get()->hook(target, detour, std::string("Falkana selective ANGLE EGL ") + name,
                                 tulip::hook::TulipConvention::Default);
    if (hook.isErr()) {
        originalOut = nullptr;
        log::error("FALKANA_ANGLE_EGL_HOOK install_failed symbol={} error={}", name, hook.unwrapErr());
        return false;
    }
    installed.push_back(hook.unwrap());
    log::info("FALKANA_ANGLE_EGL_HOOK installed symbol={} mode=THREAD_SELECTIVE_SYSTEM_PASSTHROUGH", name);
    return true;
}
template<class Fn> bool resolveAngleEgl(Fn& fn,const char* name) {
    fn=reinterpret_cast<Fn>(dlsym(gAngleEglHandle,name));
    if(!fn && gAngle_eglGetProcAddress) fn=reinterpret_cast<Fn>(gAngle_eglGetProcAddress(name));
    if(!fn) log::error("FALKANA_ANGLE_EGL_RESOLVE missing={}",name);
    return fn!=nullptr;
}
bool resolveAngleEglFunctions() {
    if(!gAngleEglHandle) return false;
    if(!resolveAngleEgl(gAngle_eglGetProcAddress,"eglGetProcAddress")) return false;
#define RESOLVE(name) if(!resolveAngleEgl(gAngle_##name,#name)) return false
    RESOLVE(eglGetDisplay); RESOLVE(eglInitialize); RESOLVE(eglTerminate); RESOLVE(eglGetConfigs); RESOLVE(eglChooseConfig); RESOLVE(eglGetConfigAttrib); RESOLVE(eglCreateWindowSurface); RESOLVE(eglCreatePbufferSurface); RESOLVE(eglDestroySurface); RESOLVE(eglQuerySurface); RESOLVE(eglCreateContext); RESOLVE(eglDestroyContext); RESOLVE(eglMakeCurrent); RESOLVE(eglGetCurrentContext); RESOLVE(eglGetCurrentSurface); RESOLVE(eglGetCurrentDisplay); RESOLVE(eglQueryContext); RESOLVE(eglWaitGL); RESOLVE(eglWaitNative); RESOLVE(eglSwapBuffers); RESOLVE(eglCopyBuffers); RESOLVE(eglGetError); RESOLVE(eglQueryString); RESOLVE(eglBindAPI); RESOLVE(eglQueryAPI); RESOLVE(eglReleaseThread); RESOLVE(eglSurfaceAttrib); RESOLVE(eglBindTexImage); RESOLVE(eglReleaseTexImage); RESOLVE(eglSwapInterval);
#undef RESOLVE
    gAngleGlGetString=reinterpret_cast<AngleGlGetString>(dlsym(gAngleGlesHandle,"glGetString"));
    gAngleGetPlatformDisplayExt=reinterpret_cast<AngleGetPlatformDisplay>(gAngle_eglGetProcAddress("eglGetPlatformDisplayEXT"));
    if (!gAngleGetPlatformDisplayExt) log::error("FALKANA_ANGLE_EGL_RESOLVE missing=eglGetPlatformDisplayEXT; Vulkan backend selection is mandatory");
    return gAngleGlGetString!=nullptr && gAngleGetPlatformDisplayExt!=nullptr;
}

// Native Vulkan bring-up probe. This deliberately does not create an EGL/ANGLE
// context and does not touch the game's GLES dispatch. It validates the Android
// Vulkan loader, Vulkan 1.1 instance creation, physical-device selection, and a
// graphics-capable logical device with swapchain support. Surface/swapchain
// creation is deferred until the game's EGL ownership of its ANativeWindow can
// be relinquished safely by a real renderer handoff.
void runNativeVulkan11Probe() {
#if defined(GEODE_IS_ANDROID64)
    // This probe validates Vulkan 1.1 device bring-up only. It must never
    // create a VkSurfaceKHR for the game's ANativeWindow: the live renderer
    // backend is the sole owner allowed to create the Android Vulkan surface.
    log::info("FALKANA_NATIVE_VULKAN status=START requested_api=1.1 loader=libvulkan.so mode=DEVICE_ONLY_NO_WINDOW_OWNERSHIP");
    void* loader = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
    if (!loader) {
        const char* loaderError = dlerror();
        log::error("FALKANA_NATIVE_VULKAN status=FAIL stage=DLOPEN error={}", loaderError ? loaderError : "unknown");
        return;
    }
    auto load = [loader](const char* name) { return dlsym(loader, name); };
    auto enumerateVersion = reinterpret_cast<PFN_vkEnumerateInstanceVersion>(load("vkEnumerateInstanceVersion"));
    auto enumerateInstanceExtensions = reinterpret_cast<PFN_vkEnumerateInstanceExtensionProperties>(load("vkEnumerateInstanceExtensionProperties"));
    auto createInstance = reinterpret_cast<PFN_vkCreateInstance>(load("vkCreateInstance"));
    auto destroyInstanceGlobal = reinterpret_cast<PFN_vkDestroyInstance>(load("vkDestroyInstance"));
    auto enumeratePhysicalDevicesGlobal = reinterpret_cast<PFN_vkEnumeratePhysicalDevices>(load("vkEnumeratePhysicalDevices"));
    if (!enumerateVersion || !enumerateInstanceExtensions || !createInstance || !destroyInstanceGlobal ||
        !enumeratePhysicalDevicesGlobal) {
        log::error("FALKANA_NATIVE_VULKAN status=FAIL stage=LOADER_SYMBOLS missing=device_bringup_entrypoints");
        dlclose(loader);
        return;
    }
    std::uint32_t loaderVersion = VK_API_VERSION_1_0;
    VkResult result = enumerateVersion(&loaderVersion);
    if (result != VK_SUCCESS || loaderVersion < VK_API_VERSION_1_1) {
        log::error("FALKANA_NATIVE_VULKAN status=FAIL stage=LOADER_VERSION result={} loader_api={}.{}",
            static_cast<int>(result), VK_API_VERSION_MAJOR(loaderVersion), VK_API_VERSION_MINOR(loaderVersion));
        dlclose(loader);
        return;
    }
    std::uint32_t extensionCount = 0;
    result = enumerateInstanceExtensions(nullptr, &extensionCount, nullptr);
    if (result != VK_SUCCESS) {
        log::error("FALKANA_NATIVE_VULKAN status=FAIL stage=INSTANCE_EXTENSIONS result={}", static_cast<int>(result));
        dlclose(loader);
        return;
    }
    std::vector<VkExtensionProperties> extensions(extensionCount);
    if (extensionCount) result = enumerateInstanceExtensions(nullptr, &extensionCount, extensions.data());
    const auto hasInstanceExtension = [&extensions](const char* name) {
        return std::any_of(extensions.begin(), extensions.end(),
            [name](const VkExtensionProperties& ext) { return std::strcmp(ext.extensionName, name) == 0; });
    };
    if (result != VK_SUCCESS || !hasInstanceExtension(VK_KHR_SURFACE_EXTENSION_NAME) ||
        !hasInstanceExtension(VK_KHR_ANDROID_SURFACE_EXTENSION_NAME)) {
        log::error("FALKANA_NATIVE_VULKAN status=FAIL stage=ANDROID_SURFACE_EXTENSIONS surface={} android_surface={}",
            hasInstanceExtension(VK_KHR_SURFACE_EXTENSION_NAME) ? "yes" : "no",
            hasInstanceExtension(VK_KHR_ANDROID_SURFACE_EXTENSION_NAME) ? "yes" : "no");
        dlclose(loader);
        return;
    }
    const char* enabledInstanceExtensions[] = {
        VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_ANDROID_SURFACE_EXTENSION_NAME
    };
    VkApplicationInfo appInfo{VK_STRUCTURE_TYPE_APPLICATION_INFO};
    appInfo.pApplicationName = "Falkana Native Vulkan Device Probe";
    appInfo.applicationVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.pEngineName = "Falkana";
    appInfo.engineVersion = VK_MAKE_VERSION(0, 1, 0);
    appInfo.apiVersion = VK_API_VERSION_1_1;
    VkInstanceCreateInfo instanceInfo{VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO};
    instanceInfo.pApplicationInfo = &appInfo;
    instanceInfo.enabledExtensionCount = 2;
    instanceInfo.ppEnabledExtensionNames = enabledInstanceExtensions;
    VkInstance instance = VK_NULL_HANDLE;
    result = createInstance(&instanceInfo, nullptr, &instance);
    if (result != VK_SUCCESS || instance == VK_NULL_HANDLE) {
        log::error("FALKANA_NATIVE_VULKAN status=FAIL stage=CREATE_INSTANCE result={}", static_cast<int>(result));
        dlclose(loader);
        return;
    }
    auto getInstanceProcAddr = reinterpret_cast<PFN_vkGetInstanceProcAddr>(load("vkGetInstanceProcAddr"));
    auto destroyInstance = reinterpret_cast<PFN_vkDestroyInstance>(getInstanceProcAddr(instance, "vkDestroyInstance"));
    auto enumeratePhysicalDevices = reinterpret_cast<PFN_vkEnumeratePhysicalDevices>(getInstanceProcAddr(instance, "vkEnumeratePhysicalDevices"));
    auto getPhysicalDeviceProperties = reinterpret_cast<PFN_vkGetPhysicalDeviceProperties>(getInstanceProcAddr(instance, "vkGetPhysicalDeviceProperties"));
    auto getQueueFamilyProperties = reinterpret_cast<PFN_vkGetPhysicalDeviceQueueFamilyProperties>(getInstanceProcAddr(instance, "vkGetPhysicalDeviceQueueFamilyProperties"));
    auto enumerateDeviceExtensions = reinterpret_cast<PFN_vkEnumerateDeviceExtensionProperties>(getInstanceProcAddr(instance, "vkEnumerateDeviceExtensionProperties"));
    auto createDevice = reinterpret_cast<PFN_vkCreateDevice>(getInstanceProcAddr(instance, "vkCreateDevice"));
    if (!destroyInstance || !enumeratePhysicalDevices || !getPhysicalDeviceProperties ||
        !getQueueFamilyProperties || !enumerateDeviceExtensions || !createDevice) {
        log::error("FALKANA_NATIVE_VULKAN status=FAIL stage=INSTANCE_ENTRYPOINTS");
        if (destroyInstance) destroyInstance(instance, nullptr);
        else destroyInstanceGlobal(instance, nullptr);
        dlclose(loader);
        return;
    }
    std::uint32_t physicalCount = 0;
    result = enumeratePhysicalDevices(instance, &physicalCount, nullptr);
    std::vector<VkPhysicalDevice> physicalDevices(physicalCount);
    if (result == VK_SUCCESS && physicalCount)
        result = enumeratePhysicalDevices(instance, &physicalCount, physicalDevices.data());
    bool deviceReady = false;
    if (result == VK_SUCCESS) {
        for (VkPhysicalDevice physical : physicalDevices) {
            VkPhysicalDeviceProperties properties{};
            getPhysicalDeviceProperties(physical, &properties);
            if (properties.apiVersion < VK_API_VERSION_1_1) continue;
            std::uint32_t queueCount = 0;
            getQueueFamilyProperties(physical, &queueCount, nullptr);
            std::vector<VkQueueFamilyProperties> queues(queueCount);
            if (queueCount) getQueueFamilyProperties(physical, &queueCount, queues.data());
            std::uint32_t graphicsQueue = UINT32_MAX;
            for (std::uint32_t i = 0; i < queueCount; ++i) {
                if (queues[i].queueCount && (queues[i].queueFlags & VK_QUEUE_GRAPHICS_BIT)) {
                    graphicsQueue = i;
                    break;
                }
            }
            if (graphicsQueue == UINT32_MAX) continue;
            std::uint32_t deviceExtensionCount = 0;
            result = enumerateDeviceExtensions(physical, nullptr, &deviceExtensionCount, nullptr);
            if (result != VK_SUCCESS || !deviceExtensionCount) continue;
            std::vector<VkExtensionProperties> deviceExtensions(deviceExtensionCount);
            result = enumerateDeviceExtensions(physical, nullptr, &deviceExtensionCount, deviceExtensions.data());
            if (result != VK_SUCCESS) continue;
            const bool hasSwapchain = std::any_of(deviceExtensions.begin(), deviceExtensions.end(),
                [](const VkExtensionProperties& ext) { return std::strcmp(ext.extensionName, VK_KHR_SWAPCHAIN_EXTENSION_NAME) == 0; });
            if (!hasSwapchain) continue;
            const float priority = 1.0f;
            VkDeviceQueueCreateInfo queueInfo{VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO};
            queueInfo.queueFamilyIndex = graphicsQueue;
            queueInfo.queueCount = 1;
            queueInfo.pQueuePriorities = &priority;
            const char* enabledDeviceExtensions[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
            VkDeviceCreateInfo deviceInfo{VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO};
            deviceInfo.queueCreateInfoCount = 1;
            deviceInfo.pQueueCreateInfos = &queueInfo;
            deviceInfo.enabledExtensionCount = 1;
            deviceInfo.ppEnabledExtensionNames = enabledDeviceExtensions;
            VkDevice device = VK_NULL_HANDLE;
            result = createDevice(physical, &deviceInfo, nullptr, &device);
            if (result != VK_SUCCESS || device == VK_NULL_HANDLE) continue;
            auto getDeviceProcAddr = reinterpret_cast<PFN_vkGetDeviceProcAddr>(getInstanceProcAddr(instance, "vkGetDeviceProcAddr"));
            auto destroyDevice = getDeviceProcAddr ?
                reinterpret_cast<PFN_vkDestroyDevice>(getDeviceProcAddr(device, "vkDestroyDevice")) : nullptr;
            if (destroyDevice) {
                destroyDevice(device, nullptr);
                deviceReady = true;
                log::info("FALKANA_NATIVE_VULKAN status=PASS stage=DEVICE_BRINGUP api=1.1 device={} graphics_queue_family={} swapchain_extension=yes android_window_touched=no",
                    properties.deviceName, graphicsQueue);
                break;
            }
        }
    }
    if (!deviceReady)
        log::error("FALKANA_NATIVE_VULKAN status=FAIL stage=DEVICE_BRINGUP reason=NO_VULKAN_1_1_GRAPHICS_DEVICE_WITH_SWAPCHAIN");
    destroyInstance(instance, nullptr);
    dlclose(loader);
#else
    log::info("FALKANA_NATIVE_VULKAN status=SKIPPED reason=ANDROID64_ONLY");
#endif
}

// Isolated ANGLE validation: this owns a private pbuffer context on a worker
// thread. It never touches the game's EGLDisplay/EGLSurface/EGLContext and
// never patches Cocos GLES relocations. A PASS proves only that ANGLE's
// Vulkan-backed offscreen context can execute GL commands, not that Cocos
// has been redirected to ANGLE.
void runAnglePrivateVulkanProbe() {
#if defined(GEODE_IS_ANDROID64)
    log::info("FALKANA_ANGLE_PRIVATE_PROBE status=START backend=VULKAN surface=PBUFFER thread=WORKER");
    if (!resolveAngleEglFunctions()) {
        log::error("FALKANA_ANGLE_PRIVATE_PROBE status=FAIL stage=RESOLVE_ANGLE_EGL");
        return;
    }

    const EGLint displayAttrs[] = {
        FALKANA_EGL_PLATFORM_ANGLE_TYPE, FALKANA_EGL_PLATFORM_ANGLE_TYPE_VULKAN,
        EGL_NONE
    };
    EGLDisplay display = gAngleGetPlatformDisplayExt(
        FALKANA_EGL_PLATFORM_ANGLE, EGL_DEFAULT_DISPLAY, displayAttrs);
    if (display == EGL_NO_DISPLAY) {
        const EGLint err = gAngle_eglGetError ? gAngle_eglGetError() : EGL_NOT_INITIALIZED;
        log::error("FALKANA_ANGLE_PRIVATE_PROBE status=FAIL stage=GET_PLATFORM_DISPLAY egl_error=0x{:x}", err);
        return;
    }

    EGLint major = 0, minor = 0;
    if (gAngle_eglInitialize(display, &major, &minor) != EGL_TRUE) {
        const EGLint err = gAngle_eglGetError ? gAngle_eglGetError() : EGL_NOT_INITIALIZED;
        log::error("FALKANA_ANGLE_PRIVATE_PROBE status=FAIL stage=INITIALIZE egl_error=0x{:x}", err);
        return;
    }

    // Check whether this ANGLE/Vulkan display exposes a window-capable ES2
    // config compatible with the retail GLThread's observed RGBA8/depth24/stencil8
    // request. This is still a config-only probe: it does not touch the game's
    // ANativeWindow or create a game surface.
    EGLConfig windowConfig = nullptr;
    EGLint windowConfigCount = 0;
    const EGLint windowAttrs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 24, EGL_STENCIL_SIZE, 8,
        EGL_NONE
    };
    const EGLBoolean windowConfigOk = gAngle_eglChooseConfig(
        display, windowAttrs, &windowConfig, 1, &windowConfigCount);
    if (windowConfigOk == EGL_TRUE && windowConfigCount > 0 && windowConfig) {
        const EGLint keys[] = {EGL_CONFIG_ID, EGL_RED_SIZE, EGL_GREEN_SIZE, EGL_BLUE_SIZE,
            EGL_ALPHA_SIZE, EGL_DEPTH_SIZE, EGL_STENCIL_SIZE, EGL_SURFACE_TYPE,
            EGL_RENDERABLE_TYPE, EGL_NATIVE_VISUAL_ID, EGL_CONFORMANT};
        EGLint values[11]{};
        for (unsigned i = 0; i < 11; ++i) {
            if (!gAngle_eglGetConfigAttrib(display, windowConfig, keys[i], &values[i])) values[i] = -1;
        }
        log::info("FALKANA_ANGLE_WINDOW_CONFIG status=PASS config_id={} rgba={}/{}/{}/{} depth={} stencil={} surface_bits=0x{:x} renderable_bits=0x{:x} native_visual_id={} conformant=0x{:x} game_window_used=no",
            values[0], values[1], values[2], values[3], values[4], values[5], values[6],
            values[7], values[8], values[9], values[10]);
    } else {
        const EGLint err = gAngle_eglGetError ? gAngle_eglGetError() : EGL_NOT_INITIALIZED;
        log::error("FALKANA_ANGLE_WINDOW_CONFIG status=FAIL stage=CHOOSE_WINDOW_ES2_CONFIG returned={} egl_error=0x{:x}",
            windowConfigCount, err);
    }

    EGLConfig config = nullptr;
    EGLint configCount = 0;
    const EGLint configAttrs[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };
    if (gAngle_eglChooseConfig(display, configAttrs, &config, 1, &configCount) != EGL_TRUE || configCount < 1) {
        const EGLint err = gAngle_eglGetError ? gAngle_eglGetError() : EGL_NOT_INITIALIZED;
        gAngle_eglTerminate(display);
        log::error("FALKANA_ANGLE_PRIVATE_PROBE status=FAIL stage=CHOOSE_PBUFFER_CONFIG egl_error=0x{:x}", err);
        return;
    }

    if (gAngle_eglBindAPI(EGL_OPENGL_ES_API) != EGL_TRUE) {
        const EGLint err = gAngle_eglGetError ? gAngle_eglGetError() : EGL_NOT_INITIALIZED;
        gAngle_eglTerminate(display);
        log::error("FALKANA_ANGLE_PRIVATE_PROBE status=FAIL stage=BIND_GLES_API egl_error=0x{:x}", err);
        return;
    }

    const EGLint surfaceAttrs[] = { EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE };
    EGLSurface surface = gAngle_eglCreatePbufferSurface(display, config, surfaceAttrs);
    if (surface == EGL_NO_SURFACE) {
        const EGLint err = gAngle_eglGetError ? gAngle_eglGetError() : EGL_NOT_INITIALIZED;
        gAngle_eglTerminate(display);
        log::error("FALKANA_ANGLE_PRIVATE_PROBE status=FAIL stage=CREATE_PBUFFER egl_error=0x{:x}", err);
        return;
    }

    const EGLint contextAttrs[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    EGLContext context = gAngle_eglCreateContext(display, config, EGL_NO_CONTEXT, contextAttrs);
    if (context == EGL_NO_CONTEXT) {
        const EGLint err = gAngle_eglGetError ? gAngle_eglGetError() : EGL_NOT_INITIALIZED;
        gAngle_eglDestroySurface(display, surface);
        gAngle_eglTerminate(display);
        log::error("FALKANA_ANGLE_PRIVATE_PROBE status=FAIL stage=CREATE_CONTEXT egl_error=0x{:x}", err);
        return;
    }

    if (gAngle_eglMakeCurrent(display, surface, surface, context) != EGL_TRUE) {
        const EGLint err = gAngle_eglGetError ? gAngle_eglGetError() : EGL_NOT_INITIALIZED;
        gAngle_eglDestroyContext(display, context);
        gAngle_eglDestroySurface(display, surface);
        gAngle_eglTerminate(display);
        log::error("FALKANA_ANGLE_PRIVATE_PROBE status=FAIL stage=MAKE_CURRENT egl_error=0x{:x}", err);
        return;
    }

    using ClearColorFn = void (*)(float, float, float, float);
    using ClearFn = void (*)(unsigned int);
    using FinishFn = void (*)();
    auto clearColor = reinterpret_cast<ClearColorFn>(dlsym(gAngleGlesHandle, "glClearColor"));
    auto clear = reinterpret_cast<ClearFn>(dlsym(gAngleGlesHandle, "glClear"));
    auto finish = reinterpret_cast<FinishFn>(dlsym(gAngleGlesHandle, "glFinish"));
    const auto vendor = reinterpret_cast<const char*>(gAngleGlGetString(0x1F00));
    const auto renderer = reinterpret_cast<const char*>(gAngleGlGetString(0x1F01));
    const auto version = reinterpret_cast<const char*>(gAngleGlGetString(0x1F02));

    if (!clearColor || !clear || !finish || !renderer || !version) {
        log::error("FALKANA_ANGLE_PRIVATE_PROBE status=FAIL stage=GLES_ENTRYPOINTS_OR_CONTEXT");
    } else {
        clearColor(0.08f, 0.18f, 0.32f, 1.0f);
        clear(0x00004000u); // GL_COLOR_BUFFER_BIT
        finish();
        log::info("FALKANA_ANGLE_PRIVATE_PROBE status=PASS backend=VULKAN egl_version={}.{} vendor={} renderer={} gles_version={} pbuffer=16x16 clear_finish=PASS cocos_dispatch=UNCHANGED",
                  major, minor, vendor ? vendor : "unknown", renderer, version);
    }

    (void)gAngle_eglMakeCurrent(display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
    (void)gAngle_eglDestroyContext(display, context);
    (void)gAngle_eglDestroySurface(display, surface);
    (void)gAngle_eglTerminate(display);
#else
    log::info("FALKANA_ANGLE_PRIVATE_PROBE status=SKIPPED reason=ANDROID64_ONLY");
#endif
}

bool installAngleEglHooks() {
    if (!gAngleEglHandle || !gAngleGlesHandle || !gAngleGetPlatformDisplayExt) {
        log::error("FALKANA_ANGLE_EGL_HOOK status=BLOCKED reason=ANGLE_RUNTIME_NOT_READY");
        return false;
    }
    auto* mod = Mod::get();
    if (!mod) return false;
    auto& installed = gAngleEglHooks;
    installed.clear();
    bool ok = true;
#define INSTALL_EGL(name, signature) if (ok) ok = installAngleEglHook("egl" #name, &falkana_egl##name, gSystem_egl##name, tulip::hook::AbstractFunction::from<signature>(), installed)
    INSTALL_EGL(GetDisplay, EGLDisplay(EGLNativeDisplayType));
    INSTALL_EGL(Initialize, EGLBoolean(EGLDisplay, EGLint*, EGLint*));
    INSTALL_EGL(Terminate, EGLBoolean(EGLDisplay));
    INSTALL_EGL(GetConfigs, EGLBoolean(EGLDisplay, EGLConfig*, EGLint, EGLint*));
    INSTALL_EGL(ChooseConfig, EGLBoolean(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*));
    INSTALL_EGL(GetConfigAttrib, EGLBoolean(EGLDisplay, EGLConfig, EGLint, EGLint*));
    INSTALL_EGL(CreateWindowSurface, EGLSurface(EGLDisplay, EGLConfig, EGLNativeWindowType, const EGLint*));
    INSTALL_EGL(CreatePbufferSurface, EGLSurface(EGLDisplay, EGLConfig, const EGLint*));
    INSTALL_EGL(DestroySurface, EGLBoolean(EGLDisplay, EGLSurface));
    INSTALL_EGL(QuerySurface, EGLBoolean(EGLDisplay, EGLSurface, EGLint, EGLint*));
    INSTALL_EGL(CreateContext, EGLContext(EGLDisplay, EGLConfig, EGLContext, const EGLint*));
    INSTALL_EGL(DestroyContext, EGLBoolean(EGLDisplay, EGLContext));
    INSTALL_EGL(MakeCurrent, EGLBoolean(EGLDisplay, EGLSurface, EGLSurface, EGLContext));
    INSTALL_EGL(GetCurrentContext, EGLContext());
    INSTALL_EGL(GetCurrentSurface, EGLSurface(EGLint));
    INSTALL_EGL(GetCurrentDisplay, EGLDisplay());
    INSTALL_EGL(QueryContext, EGLBoolean(EGLDisplay, EGLContext, EGLint, EGLint*));
    INSTALL_EGL(WaitGL, EGLBoolean());
    INSTALL_EGL(WaitNative, EGLBoolean(EGLint));
    INSTALL_EGL(SwapBuffers, EGLBoolean(EGLDisplay, EGLSurface));
    INSTALL_EGL(CopyBuffers, EGLBoolean(EGLDisplay, EGLSurface, EGLNativePixmapType));
    INSTALL_EGL(GetError, EGLint());
    INSTALL_EGL(QueryString, const char*(EGLDisplay, EGLint));
    INSTALL_EGL(BindAPI, EGLBoolean(EGLenum));
    INSTALL_EGL(QueryAPI, EGLenum());
    INSTALL_EGL(ReleaseThread, EGLBoolean());
    INSTALL_EGL(SurfaceAttrib, EGLBoolean(EGLDisplay, EGLSurface, EGLint, EGLint));
    INSTALL_EGL(BindTexImage, EGLBoolean(EGLDisplay, EGLSurface, EGLint));
    INSTALL_EGL(ReleaseTexImage, EGLBoolean(EGLDisplay, EGLSurface, EGLint));
    INSTALL_EGL(SwapInterval, EGLBoolean(EGLDisplay, EGLint));
    INSTALL_EGL(GetProcAddress, __eglMustCastToProperFunctionPointerType(const char*));
#undef INSTALL_EGL
    if (!ok) {
        for (auto* hook : installed) (void)mod->disownHook(hook);
        installed.clear();
        log::error("FALKANA_ANGLE_EGL_HOOK status=FAILED_AND_ROLLED_BACK");
        return false;
    }
    gAngleHandoffEnabled.store(true);
    log::warn("FALKANA_ANGLE_EGL_HOOK status=ARMED hook_count={} policy=GLTHREAD_ANGLE_OTHER_THREADS_SYSTEM_EGL", installed.size());
    return true;
}
#undef FWD

void snapshotAtModLoad() {
    ModuleInfo module{};
    dl_iterate_phdr(findCocosModule, &module);

    auto getDisplay = reinterpret_cast<GetCurrentDisplay>(dlsym(RTLD_DEFAULT, "eglGetCurrentDisplay"));
    auto getContext = reinterpret_cast<GetCurrentContext>(dlsym(RTLD_DEFAULT, "eglGetCurrentContext"));
    auto getProc = dlsym(RTLD_DEFAULT, "eglGetProcAddress");

    Dl_info displayInfo{}, contextInfo{}, procInfo{};
    const char* displayOwner = symbolOwner(reinterpret_cast<void*>(getDisplay), displayInfo);
    const char* contextOwner = symbolOwner(reinterpret_cast<void*>(getContext), contextInfo);
    const char* procOwner = symbolOwner(getProc, procInfo);

    const auto display = getDisplay ? getDisplay() : nullptr;
    const auto context = getContext ? getContext() : nullptr;
    const auto stamp = modLoadedNs.load();
    const auto loaderTid = static_cast<long long>(syscall(SYS_gettid));
    const auto loaderName = currentThreadName();

    log::info("FALKANA_TIMING MOD_LOAD_SNAPSHOT monotonic_ns={} cocos_module_loaded={} cocos_path={}",
              stamp, module.found ? "yes" : "no",
              module.path.empty() ? "unknown" : module.path);
    log::info("FALKANA_TIMING MOD_LOAD_EGL_SYMBOLS getCurrentDisplay_owner={} getCurrentContext_owner={} getProcAddress_owner={}",
              displayOwner, contextOwner, procOwner);
    log::info("FALKANA_TIMING MOD_LOAD_CALLER_EGL display={} context={} context_present={}",
              static_cast<const void*>(display), static_cast<const void*>(context),
              context ? "yes" : "no");
    log::info("FALKANA_THREAD mod_load tid={} name={} glsurfaceview_name_candidate=no",
              loaderTid, loaderName);
    log::info("FALKANA_TIMING MOD_LOAD_NOTE context query is on the Geode loader callback thread; it does not inspect the separate GL render thread");
}

bool inModule(const ModuleInfo& m, std::uintptr_t p, std::size_t n) {
    return m.found && p >= m.low && p <= m.high && n <= m.high - p;
}

template <class T>
T* dynPtr(const ModuleInfo& m, ElfW(Addr) value, std::size_t count = 1) {
    const auto p = m.base + static_cast<std::uintptr_t>(value);
    return inModule(m, p, sizeof(T) * count) ? reinterpret_cast<T*>(p) : nullptr;
}

struct DynamicInfo {
    ElfW(Sym)* symtab = nullptr;
    const char* strtab = nullptr;
    std::size_t strsz = 0;
    ElfW(Rela)* rela = nullptr;
    std::size_t relasz = 0;
    ElfW(Rela)* jmprela = nullptr;
    std::size_t pltrelsz = 0;
    bool pltIsRela = false;
};

bool readDynamic(const ModuleInfo& m, DynamicInfo& d) {
    const ElfW(Phdr)* dynamicPhdr = nullptr;
    for (ElfW(Half) i = 0; i < m.phnum; ++i) {
        if (m.phdr[i].p_type == PT_DYNAMIC) {
            dynamicPhdr = &m.phdr[i];
            break;
        }
    }
    if (!dynamicPhdr) return false;
    auto* entries = reinterpret_cast<ElfW(Dyn)*>(m.base + dynamicPhdr->p_vaddr);
    const std::size_t maxEntries = dynamicPhdr->p_memsz / sizeof(ElfW(Dyn));
    ElfW(Addr) sym = 0, str = 0, rela = 0, jmp = 0;
    std::size_t relaSize = 0, pltSize = 0, strSize = 0;
    ElfW(Sword) pltRel = DT_REL;
    for (std::size_t i = 0; i < maxEntries && entries[i].d_tag != DT_NULL; ++i) {
        switch (entries[i].d_tag) {
            case DT_SYMTAB: sym = entries[i].d_un.d_ptr; break;
            case DT_STRTAB: str = entries[i].d_un.d_ptr; break;
            case DT_STRSZ: strSize = entries[i].d_un.d_val; break;
            case DT_RELA: rela = entries[i].d_un.d_ptr; break;
            case DT_RELASZ: relaSize = entries[i].d_un.d_val; break;
            case DT_JMPREL: jmp = entries[i].d_un.d_ptr; break;
            case DT_PLTRELSZ: pltSize = entries[i].d_un.d_val; break;
            case DT_PLTREL: pltRel = entries[i].d_un.d_val; break;
            default: break;
        }
    }
    d.symtab = dynPtr<ElfW(Sym)>(m, sym);
    d.strtab = dynPtr<char>(m, str);
    d.strsz = strSize;
    d.rela = relaSize && relaSize % sizeof(ElfW(Rela)) == 0
        ? dynPtr<ElfW(Rela)>(m, rela, relaSize / sizeof(ElfW(Rela))) : nullptr;
    d.relasz = relaSize;
    d.pltrelsz = pltSize;
    d.pltIsRela = pltRel == DT_RELA;
    d.jmprela = d.pltIsRela && pltSize && pltSize % sizeof(ElfW(Rela)) == 0
        ? dynPtr<ElfW(Rela)>(m, jmp, pltSize / sizeof(ElfW(Rela))) : nullptr;
    return d.symtab && d.strtab && d.strsz;
}

bool isGlesImport(const char* name) {
    return name && std::strncmp(name, "gl", 2) == 0;
}

struct EglImportTarget {
    const char* name;
    void* target;
};

std::vector<EglImportTarget> cocosEglImportTargets() {
    return {
        {"eglGetDisplay", reinterpret_cast<void*>(&falkana_eglGetDisplay)},
        {"eglInitialize", reinterpret_cast<void*>(&falkana_eglInitialize)},
        {"eglTerminate", reinterpret_cast<void*>(&falkana_eglTerminate)},
        {"eglGetConfigs", reinterpret_cast<void*>(&falkana_eglGetConfigs)},
        {"eglChooseConfig", reinterpret_cast<void*>(&falkana_eglChooseConfig)},
        {"eglGetConfigAttrib", reinterpret_cast<void*>(&falkana_eglGetConfigAttrib)},
        {"eglCreateWindowSurface", reinterpret_cast<void*>(&falkana_eglCreateWindowSurface)},
        {"eglCreatePbufferSurface", reinterpret_cast<void*>(&falkana_eglCreatePbufferSurface)},
        {"eglDestroySurface", reinterpret_cast<void*>(&falkana_eglDestroySurface)},
        {"eglQuerySurface", reinterpret_cast<void*>(&falkana_eglQuerySurface)},
        {"eglCreateContext", reinterpret_cast<void*>(&falkana_eglCreateContext)},
        {"eglDestroyContext", reinterpret_cast<void*>(&falkana_eglDestroyContext)},
        {"eglMakeCurrent", reinterpret_cast<void*>(&falkana_eglMakeCurrent)},
        {"eglGetCurrentContext", reinterpret_cast<void*>(&falkana_eglGetCurrentContext)},
        {"eglGetCurrentSurface", reinterpret_cast<void*>(&falkana_eglGetCurrentSurface)},
        {"eglGetCurrentDisplay", reinterpret_cast<void*>(&falkana_eglGetCurrentDisplay)},
        {"eglQueryContext", reinterpret_cast<void*>(&falkana_eglQueryContext)},
        {"eglWaitGL", reinterpret_cast<void*>(&falkana_eglWaitGL)},
        {"eglWaitNative", reinterpret_cast<void*>(&falkana_eglWaitNative)},
        {"eglSwapBuffers", reinterpret_cast<void*>(&falkana_eglSwapBuffers)},
        {"eglCopyBuffers", reinterpret_cast<void*>(&falkana_eglCopyBuffers)},
        {"eglGetError", reinterpret_cast<void*>(&falkana_eglGetError)},
        {"eglQueryString", reinterpret_cast<void*>(&falkana_eglQueryString)},
        {"eglBindAPI", reinterpret_cast<void*>(&falkana_eglBindAPI)},
        {"eglQueryAPI", reinterpret_cast<void*>(&falkana_eglQueryAPI)},
        {"eglReleaseThread", reinterpret_cast<void*>(&falkana_eglReleaseThread)},
        {"eglSurfaceAttrib", reinterpret_cast<void*>(&falkana_eglSurfaceAttrib)},
        {"eglBindTexImage", reinterpret_cast<void*>(&falkana_eglBindTexImage)},
        {"eglReleaseTexImage", reinterpret_cast<void*>(&falkana_eglReleaseTexImage)},
        {"eglSwapInterval", reinterpret_cast<void*>(&falkana_eglSwapInterval)},
        {"eglGetProcAddress", reinterpret_cast<void*>(&falkana_eglGetProcAddress)}
    };
}

void* findCocosEglDetour(const char* name, const std::vector<EglImportTarget>& targets) {
    for (const auto& item : targets) {
        if (std::strcmp(item.name, name) == 0) return item.target;
    }
    return nullptr;
}

bool patchCocosEglRelocations() {
    if (!gAngleEglHandle || !gAngleGlesHandle || !gAngleGetPlatformDisplayExt) {
        log::error("FALKANA_ANGLE_EGL_GOT_PATCH status=BLOCKED reason=ANGLE_RUNTIME_NOT_READY");
        return false;
    }
    ModuleInfo module{};
    dl_iterate_phdr(findCocosModule, &module);
    if (!module.found) {
        log::error("FALKANA_ANGLE_EGL_GOT_PATCH status=BLOCKED reason=COCOS_MODULE_NOT_FOUND");
        return false;
    }
    DynamicInfo dyn{};
    if (!readDynamic(module, dyn)) {
        log::error("FALKANA_ANGLE_EGL_GOT_PATCH status=BLOCKED reason=COCOS_DYNAMIC_TABLE_INVALID");
        return false;
    }

    const auto targets = cocosEglImportTargets();
    std::unordered_set<std::uintptr_t> seen;
    struct PendingEglPatch { std::uintptr_t slot; std::uintptr_t oldTarget; std::uintptr_t newTarget; std::string name; };
    std::vector<PendingEglPatch> pending;
    bool valid = true;
    auto collect = [&](const ElfW(Rela)& rel) {
        if (!valid) return;
        const auto type = ELF64_R_TYPE(rel.r_info);
        if (type != R_AARCH64_JUMP_SLOT && type != R_AARCH64_GLOB_DAT) return;
        const auto symIndex = ELF64_R_SYM(rel.r_info);
        if (!inModule(module, reinterpret_cast<std::uintptr_t>(dyn.symtab + symIndex), sizeof(ElfW(Sym)))) return;
        const auto nameOffset = dyn.symtab[symIndex].st_name;
        if (nameOffset >= dyn.strsz) return;
        const char* name = dyn.strtab + nameOffset;
        if (!name || std::strncmp(name, "egl", 3) != 0) return;
        const auto slot = module.base + static_cast<std::uintptr_t>(rel.r_offset);
        if (!inModule(module, slot, sizeof(std::uintptr_t)) || !seen.insert(slot).second) return;
        void* detour = findCocosEglDetour(name, targets);
        if (!detour) {
            log::error("FALKANA_ANGLE_EGL_GOT_PATCH status=BLOCKED reason=UNSUPPORTED_COCOS_EGL_IMPORT symbol={}", name);
            valid = false;
            return;
        }
        std::uintptr_t oldTarget = 0;
        std::memcpy(&oldTarget, reinterpret_cast<const void*>(slot), sizeof(oldTarget));
        pending.push_back({slot, oldTarget, reinterpret_cast<std::uintptr_t>(detour), name});
    };
    if (dyn.rela) for (std::size_t i = 0; i < dyn.relasz / sizeof(ElfW(Rela)) && valid; ++i) collect(dyn.rela[i]);
    if (dyn.jmprela) for (std::size_t i = 0; i < dyn.pltrelsz / sizeof(ElfW(Rela)) && valid; ++i) collect(dyn.jmprela[i]);
    if (!valid || pending.empty()) {
        log::error("FALKANA_ANGLE_EGL_GOT_PATCH status=BLOCKED reason=PREFLIGHT_FAILED slots={} supported_imports={}",
                   pending.size(), targets.size());
        return false;
    }

    for (const auto& item : pending) {
        geode::ByteVector bytes(sizeof(item.newTarget));
        std::memcpy(bytes.data(), &item.newTarget, sizeof(item.newTarget));
        auto result = Mod::get()->patch(reinterpret_cast<void*>(item.slot), bytes);
        if (!result) {
            log::error("FALKANA_ANGLE_EGL_GOT_PATCH status=FAILED symbol={} error={}", item.name, result.unwrapErr());
            for (auto* patch : gEglRelocationPatches) (void)patch->toggle(false);
            gEglRelocationPatches.clear();
            return false;
        }
        gEglRelocationPatches.push_back(result.unwrap());
    }
    log::info("FALKANA_ANGLE_EGL_GOT_PATCH status=PASS cocos_egl_slots={} scope=LIBCOCOS2DCPP_ONLY android_framework_egl=UNCHANGED",
              pending.size());
    return true;
}

bool rollbackCocosEglRelocations(const char* reason) {
    std::vector<geode::Patch*> stillActive;
    unsigned restored = 0, failed = 0;
    for (auto* patch : gEglRelocationPatches) {
        if (!patch) continue;
        auto result = patch->toggle(false);
        if (result) ++restored;
        else { ++failed; stillActive.push_back(patch); }
    }
    gEglRelocationPatches.swap(stillActive);
    log::warn("FALKANA_ANGLE_EGL_GOT_ROLLBACK reason={} restored={} failed={} retained_active={}",
              reason, restored, failed, gEglRelocationPatches.size());
    return failed == 0;
}

struct GlesDrawImportAudit {
    unsigned arrays_slots = 0;
    unsigned elements_slots = 0;
    unsigned arrays_system = 0;
    unsigned elements_system = 0;
    unsigned arrays_angle = 0;
    unsigned elements_angle = 0;
    unsigned arrays_other = 0;
    unsigned elements_other = 0;
    unsigned arrays_unresolved = 0;
    unsigned elements_unresolved = 0;
};

void inspectRelocation(const ModuleInfo& m, const DynamicInfo& d,
                       const ElfW(Rela)& rel, std::unordered_set<std::uintptr_t>& seen,
                       unsigned& total, unsigned& resolved, unsigned& angle,
                       unsigned& system, unsigned& unknown, GlesDrawImportAudit& draws) {
    const auto type = ELF64_R_TYPE(rel.r_info);
    if (type != R_AARCH64_JUMP_SLOT && type != R_AARCH64_GLOB_DAT) return;
    const auto symIndex = ELF64_R_SYM(rel.r_info);
    if (!inModule(m, reinterpret_cast<std::uintptr_t>(d.symtab + symIndex), sizeof(ElfW(Sym)))) return;
    const auto nameOffset = d.symtab[symIndex].st_name;
    if (nameOffset >= d.strsz) return;
    const char* name = d.strtab + nameOffset;
    if (!isGlesImport(name)) return;
    const bool isArrays = std::strcmp(name, "glDrawArrays") == 0;
    const bool isElements = std::strcmp(name, "glDrawElements") == 0;
    const auto slotAddress = m.base + static_cast<std::uintptr_t>(rel.r_offset);
    if (!inModule(m, slotAddress, sizeof(std::uintptr_t)) || !seen.insert(slotAddress).second) return;

    ++total;
    if (isArrays) ++draws.arrays_slots;
    if (isElements) ++draws.elements_slots;
    std::uintptr_t target = 0;
    std::memcpy(&target, reinterpret_cast<const void*>(slotAddress), sizeof(target));
    Dl_info owner{};
    const bool hasOwner = target && dladdr(reinterpret_cast<void*>(target), &owner) != 0;
    const char* path = hasOwner && owner.dli_fname ? owner.dli_fname : "unresolved";
    if (hasOwner) {
        ++resolved;
        if (std::strstr(path, "libGLESv2_angle.so")) {
            ++angle;
            if (isArrays) ++draws.arrays_angle;
            if (isElements) ++draws.elements_angle;
        } else if (std::strstr(path, "libGLESv2.so")) {
            ++system;
            if (isArrays) ++draws.arrays_system;
            if (isElements) ++draws.elements_system;
        } else {
            ++unknown;
            if (isArrays) ++draws.arrays_other;
            if (isElements) ++draws.elements_other;
        }
    } else {
        if (isArrays) ++draws.arrays_unresolved;
        if (isElements) ++draws.elements_unresolved;
    }
    log::info("FALKANA_GOT symbol={} owner={} address=0x{:x}", name, path,
              static_cast<unsigned long long>(target));
}

void auditCocosGlesGot() {
    ModuleInfo module{};
    dl_iterate_phdr(findCocosModule, &module);
    if (!module.found) {
        log::warn("FALKANA_GOT libcocos2dcpp.so not found in loaded modules");
        return;
    }
    DynamicInfo dyn{};
    if (!readDynamic(module, dyn)) {
        log::warn("FALKANA_GOT could not safely parse Cocos dynamic relocation tables");
        return;
    }
    std::unordered_set<std::uintptr_t> seen;
    unsigned total = 0, resolved = 0, angle = 0, system = 0, unknown = 0;
    GlesDrawImportAudit draws{};
    if (dyn.rela) {
        const auto count = dyn.relasz / sizeof(ElfW(Rela));
        for (std::size_t i = 0; i < count; ++i)
            inspectRelocation(module, dyn, dyn.rela[i], seen, total, resolved, angle, system, unknown, draws);
    }
    if (dyn.jmprela) {
        const auto count = dyn.pltrelsz / sizeof(ElfW(Rela));
        for (std::size_t i = 0; i < count; ++i)
            inspectRelocation(module, dyn, dyn.jmprela[i], seen, total, resolved, angle, system, unknown, draws);
    }
    log::info("FALKANA_GOT SUMMARY cocos_gles_slots={} resolved={} angle={} system_gles={} other_owner={} unresolved={}",
              total, resolved, angle, system, unknown, total - resolved);
    log::info("FALKANA_GLES_DRAW_IMPORT_AUDIT glDrawArrays_slots={} system={} angle={} other={} unresolved={} glDrawElements_slots={} system={} angle={} other={} unresolved={} runtime_calls=NOT_COUNTED capture_coverage=NOT_PROVEN",
        draws.arrays_slots, draws.arrays_system, draws.arrays_angle, draws.arrays_other, draws.arrays_unresolved,
        draws.elements_slots, draws.elements_system, draws.elements_angle, draws.elements_other, draws.elements_unresolved);
    log::info("FALKANA_GOT audit_complete dispatch_ready={} ; owner counts cover function relocations found in loaded Cocos ELF tables", gAngleGlesDispatchReady.load() ? "yes" : "no");
}


bool rollbackGlesRelocationPatches(const char* reason);

void rollbackAngleEglHooks() {
    auto* mod = Mod::get();
    if (mod) {
        for (auto* hook : gAngleEglHooks) (void)mod->disownHook(hook);
    }
    const auto count = gAngleEglHooks.size();
    gAngleEglHooks.clear();
    const bool glesRestored = rollbackGlesRelocationPatches("ANGLE_EGL_HANDOFF_ROLLBACK");
    const bool eglRestored = rollbackCocosEglRelocations("ANGLE_EGL_HANDOFF_ROLLBACK");
    gAngleHandoffEnabled.store(false);
    log::warn("FALKANA_ANGLE_HANDOFF status=ROLLED_BACK reason=EGL_LIFECYCLE_NOT_REDIRECTED hook_count={} egl_patches_restored={} gles_patches_restored={}",
              count, eglRestored ? "yes" : "no", glesRestored ? "yes" : "no");
}

struct MemoryMapInfo {
    std::uintptr_t begin = 0;
    std::uintptr_t end = 0;
    char permissions[5] = "????";
    bool found = false;
};

MemoryMapInfo findMemoryMapForAddress(std::uintptr_t address) {
    MemoryMapInfo result{};
    FILE* maps = std::fopen("/proc/self/maps", "r");
    if (!maps) return result;
    char line[512]{};
    while (std::fgets(line, sizeof(line), maps)) {
        unsigned long long begin = 0, end = 0;
        char perms[5]{};
        if (std::sscanf(line, "%llx-%llx %4s", &begin, &end, perms) != 3) continue;
        if (address >= begin && address < end) {
            result.begin = static_cast<std::uintptr_t>(begin);
            result.end = static_cast<std::uintptr_t>(end);
            std::memcpy(result.permissions, perms, sizeof(result.permissions));
            result.found = true;
            break;
        }
    }
    std::fclose(maps);
    return result;
}

bool isCocosRelroAddress(const ModuleInfo& module, std::uintptr_t address) {
#if defined(PT_GNU_RELRO)
    for (ElfW(Half) i = 0; i < module.phnum; ++i) {
        const auto& header = module.phdr[i];
        if (header.p_type != PT_GNU_RELRO) continue;
        const auto begin = module.base + static_cast<std::uintptr_t>(header.p_vaddr);
        const auto end = begin + static_cast<std::uintptr_t>(header.p_memsz);
        if (address >= begin && address < end) return true;
    }
#endif
    return false;
}
bool rollbackGlesRelocationPatches(const char* reason) {
    const long rawPageSize = sysconf(_SC_PAGESIZE);
    const std::uintptr_t pageSize = rawPageSize > 0 ? static_cast<std::uintptr_t>(rawPageSize) : 4096u;
    struct PageState { std::uintptr_t page; int protection; };
    std::vector<PageState> pages;
    for (const auto& record : gGlesRelocationPatches) {
        const auto page = record.slot & ~(pageSize - 1u);
        if (std::any_of(pages.begin(), pages.end(), [page](const PageState& p) { return p.page == page; })) continue;
        const auto mapping = findMemoryMapForAddress(record.slot);
        if (!mapping.found || mapping.permissions[2] == 'x') return false;
        int protection = PROT_READ;
        if (mapping.permissions[1] == 'w') protection |= PROT_WRITE;
        pages.push_back({page, protection});
    }
    std::size_t opened = 0;
    for (const auto& page : pages) {
        if (mprotect(reinterpret_cast<void*>(page.page), pageSize, page.protection | PROT_WRITE) != 0) {
            for (std::size_t i = 0; i < opened; ++i)
                (void)mprotect(reinterpret_cast<void*>(pages[i].page), pageSize, pages[i].protection);
            log::error("FALKANA_ANGLE_GLES_PATCH_ROLLBACK open_failed errno={}", errno);
            return false;
        }
        ++opened;
    }
    for (const auto& record : gGlesRelocationPatches) {
        auto* slot = reinterpret_cast<std::uintptr_t*>(record.slot);
        __atomic_store_n(slot, record.oldTarget, __ATOMIC_RELEASE);
    }
    bool restored = true;
    for (const auto& page : pages)
        if (mprotect(reinterpret_cast<void*>(page.page), pageSize, page.protection) != 0) restored = false;
    if (restored) {
        const auto count = gGlesRelocationPatches.size();
        gGlesRelocationPatches.clear();
        gAngleGlesDispatchReady.store(false);
        log::warn("FALKANA_ANGLE_GLES_PATCH_ROLLBACK reason={} restored={} failed=0 retained_active=0", reason, count);
    } else {
        log::error("FALKANA_ANGLE_GLES_PATCH_ROLLBACK reason={} protection_restore_failed records_retained={}", reason, gGlesRelocationPatches.size());
    }
    return restored;
}


struct PendingGlesPatch {
    std::uintptr_t slot;
    std::uintptr_t oldTarget;
    std::uintptr_t newTarget;
    std::string name;
};

bool collectGlesPatch(const ModuleInfo& m, const DynamicInfo& d, const ElfW(Rela)& rel,
                      std::unordered_set<std::uintptr_t>& seen,
                      std::vector<PendingGlesPatch>& pending) {
    const auto type = ELF64_R_TYPE(rel.r_info);
    if (type != R_AARCH64_JUMP_SLOT && type != R_AARCH64_GLOB_DAT) return true;
    const auto symIndex = ELF64_R_SYM(rel.r_info);
    if (!inModule(m, reinterpret_cast<std::uintptr_t>(d.symtab + symIndex), sizeof(ElfW(Sym)))) return true;
    const auto nameOffset = d.symtab[symIndex].st_name;
    if (nameOffset >= d.strsz) return true;
    const char* name = d.strtab + nameOffset;
    if (!isGlesImport(name)) return true;
    const auto slot = m.base + static_cast<std::uintptr_t>(rel.r_offset);
    if (!inModule(m, slot, sizeof(std::uintptr_t)) || !seen.insert(slot).second) return true;

    void* target = dlsym(gAngleGlesHandle, name);
    if (!target && gAngle_eglGetProcAddress)
        target = reinterpret_cast<void*>(gAngle_eglGetProcAddress(name));
    Dl_info ownerInfo{};
    const char* owner = symbolOwner(target, ownerInfo);
    if (!target || !owner || !std::strstr(owner, "angle")) {
        log::error("FALKANA_ANGLE_GLES_PATCH missing_or_non_angle_symbol={} owner={}", name, owner);
        return false;
    }
    std::uintptr_t oldTarget = 0;
    std::memcpy(&oldTarget, reinterpret_cast<const void*>(slot), sizeof(oldTarget));
    pending.push_back({slot, oldTarget, reinterpret_cast<std::uintptr_t>(target), name});
    return true;
}

bool patchCocosGlesRelocations() {
    if (gAngleGlesDispatchReady.load()) return true;
    ModuleInfo module{};
    dl_iterate_phdr(findCocosModule, &module);
    if (!module.found) {
        log::error("FALKANA_ANGLE_GLES_PATCH Cocos module unavailable");
        return false;
    }
    DynamicInfo dyn{};
    if (!readDynamic(module, dyn)) {
        log::error("FALKANA_ANGLE_GLES_PATCH dynamic relocation tables unavailable");
        return false;
    }
    std::unordered_set<std::uintptr_t> seen;
    std::vector<PendingGlesPatch> pending;
    bool valid = true;
    if (dyn.rela) {
        const auto count = dyn.relasz / sizeof(ElfW(Rela));
        for (std::size_t i = 0; i < count && valid; ++i)
            valid = collectGlesPatch(module, dyn, dyn.rela[i], seen, pending);
    }
    if (dyn.jmprela) {
        const auto count = dyn.pltrelsz / sizeof(ElfW(Rela));
        for (std::size_t i = 0; i < count && valid; ++i)
            valid = collectGlesPatch(module, dyn, dyn.jmprela[i], seen, pending);
    }
    if (!valid || pending.size() != 85) { log::error("FALKANA_ANGLE_GLES_PATCH preflight_failed slots={} expected=85", pending.size()); return false; }

    const long pageSizeRaw = sysconf(_SC_PAGESIZE);
    const std::uintptr_t pageSize = pageSizeRaw > 0 ? static_cast<std::uintptr_t>(pageSizeRaw) : 4096u;
    std::unordered_set<std::uintptr_t> inspectedPages;
    unsigned relroSlots = 0, readOnlySlots = 0, unmappedSlots = 0;
    for (const auto& item : pending) {
        const auto mapping = findMemoryMapForAddress(item.slot);
        const bool inRelro = isCocosRelroAddress(module, item.slot);
        if (inRelro) ++relroSlots;
        if (!mapping.found) ++unmappedSlots;
        else if (mapping.permissions[1] != 'w') ++readOnlySlots;
        const auto page = item.slot & ~(pageSize - 1u);
        if (inspectedPages.insert(page).second) {
            log::info("FALKANA_GLES_PAGE_DIAGNOSTIC page=0x{:x} map_found={} map_start=0x{:x} map_end=0x{:x} perms={} relro={} page_size={}",
                static_cast<unsigned long long>(page), mapping.found ? "yes" : "no",
                static_cast<unsigned long long>(mapping.begin),
                static_cast<unsigned long long>(mapping.end),
                mapping.found ? mapping.permissions : "????",
                inRelro ? "yes" : "no", static_cast<unsigned long long>(pageSize));
        }
    }
    log::info("FALKANA_GLES_MEMORY_PREFLIGHT slots={} unique_pages={} relro_slots={} read_only_slots={} unmapped_slots={} policy=NO_WRITE_UNLESS_ALL_SLOTS_WRITABLE",
        pending.size(), inspectedPages.size(), relroSlots, readOnlySlots, unmappedSlots);

    if (unmappedSlots != 0) {
        log::error("FALKANA_ANGLE_GLES_PATCH aborted_before_write reason=UNMAPPED_SLOT unmapped_slots={}", unmappedSlots);
        return false;
    }

    // RELRO GOT pages are made writable only for the bounded pointer-update
    // transaction. No page is ever granted execute permission, and each page's
    // exact original protection is restored before the route can be enabled.
    struct PageState { std::uintptr_t page; int originalProtection; };
    std::vector<PageState> pages;
    for (const auto& item : pending) {
        const auto page = item.slot & ~(pageSize - 1u);
        if (std::any_of(pages.begin(), pages.end(), [page](const PageState& p) { return p.page == page; })) continue;
        const auto mapping = findMemoryMapForAddress(item.slot);
        if (!mapping.found || mapping.permissions[2] == 'x') {
            log::error("FALKANA_ANGLE_GLES_PATCH aborted_before_write reason=UNSAFE_PAGE page=0x{:x} perms={}",
                static_cast<unsigned long long>(page), mapping.found ? mapping.permissions : "????");
            return false;
        }
        int protection = PROT_READ;
        if (mapping.permissions[1] == 'w') protection |= PROT_WRITE;
        if (mapping.permissions[2] == 'x') protection |= PROT_EXEC;
        pages.push_back({page, protection});
    }

    std::size_t writablePages = 0;
    for (const auto& page : pages) {
        if (mprotect(reinterpret_cast<void*>(page.page), pageSize, page.originalProtection | PROT_WRITE) != 0) {
            const int error = errno;
            for (std::size_t i = 0; i < writablePages; ++i)
                (void)mprotect(reinterpret_cast<void*>(pages[i].page), pageSize, pages[i].originalProtection);
            log::error("FALKANA_ANGLE_GLES_PATCH aborted_before_write reason=RELRO_MPROTECT_FAILED page=0x{:x} errno={}",
                static_cast<unsigned long long>(page.page), error);
            return false;
        }
        ++writablePages;
    }

    for (const auto& item : pending) {
        auto* slot = reinterpret_cast<std::uintptr_t*>(item.slot);
        __atomic_store_n(slot, item.newTarget, __ATOMIC_RELEASE);
    }

    bool protectionsRestored = true;
    for (const auto& page : pages) {
        if (mprotect(reinterpret_cast<void*>(page.page), pageSize, page.originalProtection) != 0) {
            protectionsRestored = false;
            log::error("FALKANA_ANGLE_GLES_PATCH restore_protection_failed page=0x{:x} errno={}",
                static_cast<unsigned long long>(page.page), errno);
        }
    }
    if (!protectionsRestored) {
        // Re-open all transaction pages, restore the original function pointers,
        // then make a final best-effort restoration of their original protections.
        bool rollbackWritable = true;
        for (const auto& page : pages)
            if (mprotect(reinterpret_cast<void*>(page.page), pageSize, page.originalProtection | PROT_WRITE) != 0)
                rollbackWritable = false;
        if (rollbackWritable) {
            for (const auto& item : pending) {
                auto* slot = reinterpret_cast<std::uintptr_t*>(item.slot);
                __atomic_store_n(slot, item.oldTarget, __ATOMIC_RELEASE);
            }
        }
        bool finalRestore = true;
        for (const auto& page : pages)
            if (mprotect(reinterpret_cast<void*>(page.page), pageSize, page.originalProtection) != 0)
                finalRestore = false;
        gGlesSystemFallbackSafe.store(rollbackWritable && finalRestore);
        log::error("FALKANA_ANGLE_GLES_PATCH transaction_aborted rollback_writable={} final_protection_restore={}",
            rollbackWritable ? "yes" : "no", finalRestore ? "yes" : "no");
        return false;
    }

    for (const auto& item : pending)
        gGlesRelocationPatches.push_back({item.slot, item.oldTarget, item.newTarget});
    log::info("FALKANA_ANGLE_GLES_PATCH status=PASS slots={} pages={} relro_pages_temporarily_writable={} final_permissions=RESTORED",
        pending.size(), pages.size(), pages.size());
    return true;
}


// Read-only inventory of Cocos EGL imports. This establishes which lifecycle
// calls can be selectively intercepted at the Cocos ELF boundary without
// touching Android HWUI/Skia EGL callers. No slots are modified here.
void auditCocosEglGot() {
    ModuleInfo module{};
    dl_iterate_phdr(findCocosModule, &module);
    if (!module.found) {
        log::warn("FALKANA_EGL_GOT libcocos2dcpp.so not found");
        return;
    }
    DynamicInfo dyn{};
    if (!readDynamic(module, dyn)) {
        log::warn("FALKANA_EGL_GOT dynamic relocation tables unavailable");
        return;
    }
    std::unordered_set<std::uintptr_t> seen;
    unsigned total = 0, resolved = 0, system = 0, angle = 0, unknown = 0;
    auto inspect = [&](const ElfW(Rela)& rel) {
        const auto type = ELF64_R_TYPE(rel.r_info);
        if (type != R_AARCH64_JUMP_SLOT && type != R_AARCH64_GLOB_DAT) return;
        const auto symIndex = ELF64_R_SYM(rel.r_info);
        if (!inModule(module, reinterpret_cast<std::uintptr_t>(dyn.symtab + symIndex), sizeof(ElfW(Sym)))) return;
        const auto nameOffset = dyn.symtab[symIndex].st_name;
        if (nameOffset >= dyn.strsz) return;
        const char* name = dyn.strtab + nameOffset;
        if (!name || std::strncmp(name, "egl", 3) != 0) return;
        const auto slot = module.base + static_cast<std::uintptr_t>(rel.r_offset);
        if (!inModule(module, slot, sizeof(std::uintptr_t)) || !seen.insert(slot).second) return;
        ++total;
        std::uintptr_t target = 0;
        std::memcpy(&target, reinterpret_cast<const void*>(slot), sizeof(target));
        Dl_info owner{};
        const bool hasOwner = target && dladdr(reinterpret_cast<void*>(target), &owner) != 0;
        const char* path = hasOwner && owner.dli_fname ? owner.dli_fname : "unresolved";
        if (hasOwner) {
            ++resolved;
            if (std::strstr(path, "libEGL_angle.so")) ++angle;
            else if (std::strstr(path, "libEGL.so")) ++system;
            else ++unknown;
        }
        log::info("FALKANA_EGL_GOT symbol={} owner={} slot=0x{:x}", name, path,
                  static_cast<unsigned long long>(slot));
    };
    if (dyn.rela) for (std::size_t i = 0; i < dyn.relasz / sizeof(ElfW(Rela)); ++i) inspect(dyn.rela[i]);
    if (dyn.jmprela) for (std::size_t i = 0; i < dyn.pltrelsz / sizeof(ElfW(Rela)); ++i) inspect(dyn.jmprela[i]);
    log::info("FALKANA_EGL_GOT SUMMARY cocos_egl_slots={} resolved={} system_egl={} angle_egl={} other_owner={} unresolved={} policy=READ_ONLY",
              total, resolved, system, angle, unknown, total - resolved);
}


void inspectCurrentContext() {
    auto getDisplay = reinterpret_cast<GetCurrentDisplay>(dlsym(RTLD_DEFAULT, "eglGetCurrentDisplay"));
    auto getContext = reinterpret_cast<GetCurrentContext>(dlsym(RTLD_DEFAULT, "eglGetCurrentContext"));
    auto getSurface = reinterpret_cast<GetCurrentSurface>(dlsym(RTLD_DEFAULT, "eglGetCurrentSurface"));
    auto queryApi = reinterpret_cast<QueryApi>(dlsym(RTLD_DEFAULT, "eglQueryAPI"));
    auto queryString = reinterpret_cast<QueryString>(dlsym(RTLD_DEFAULT, "eglQueryString"));
    auto getString = gAngleHandoffEnabled.load() ? reinterpret_cast<GetString>(gAngleGlGetString) : reinterpret_cast<GetString>(dlsym(RTLD_DEFAULT, "glGetString"));
    auto getProc = reinterpret_cast<GetProcAddress>(dlsym(RTLD_DEFAULT, "eglGetProcAddress"));
    if (!getDisplay || !getContext || !getSurface || !queryString || !getString) {
        log::warn("FALKANA_PROBE passive EGL/GL query exports unavailable");
        return;
    }

    const auto display = getDisplay();
    const auto context = getContext();
    const auto drawSurface = getSurface(FALKANA_EGL_DRAW);
    const auto clientApi = queryApi ? queryApi() : 0;
    const auto threadId = static_cast<long long>(syscall(SYS_gettid));
    const auto threadName = currentThreadName();
    const bool glThreadNameCandidate = isGlSurfaceViewThreadName(threadName);
    log::info("FALKANA_GLTHREAD tid={} name={} glsurfaceview_name_candidate={} display={} context={} draw_surface={} client_api=0x{:x}",
              threadId, threadName, glThreadNameCandidate ? "yes" : "no",
              display, context, drawSurface, clientApi);
    if (!display || !context) {
        log::warn("FALKANA_PROBE no current EGL context on Cocos render thread");
        return;
    }

    const auto eglVendor = queryString(display, FALKANA_EGL_VENDOR);
    const auto eglVersion = queryString(display, FALKANA_EGL_VERSION);
    const auto glVendor = reinterpret_cast<const char*>(getString(FALKANA_GL_VENDOR));
    const auto glRenderer = reinterpret_cast<const char*>(getString(FALKANA_GL_RENDERER));
    const auto glVersion = reinterpret_cast<const char*>(getString(FALKANA_GL_VERSION));
    log::info("FALKANA_PROBE EGL_vendor={} EGL_version={}", eglVendor ? eglVendor : "unknown",
              eglVersion ? eglVersion : "unknown");
    log::info("FALKANA_PROBE GL_vendor={} renderer={} version={}", glVendor ? glVendor : "unknown",
              glRenderer ? glRenderer : "unknown", glVersion ? glVersion : "unknown");

    // Compare passive loader lookup with EGL proc lookup; neither pointer is called or patched.
    const char* probeNames[] = {"glDrawElements", "glDrawArrays", "glBindTexture", "glUseProgram"};
    for (const char* name : probeNames) {
        void* direct = gAngleHandoffEnabled.load() ? dlsym(gAngleGlesHandle, name) : dlsym(RTLD_DEFAULT, name);
        void* viaEgl = getProc ? getProc(name) : nullptr;
        Dl_info directInfo{}, eglInfo{};
        const char* directOwner = symbolOwner(direct, directInfo);
        const char* eglOwner = symbolOwner(viaEgl, eglInfo);
        log::info("FALKANA_PROC symbol={} dlsym_owner={} egl_proc_owner={} same_address={}",
                  name, directOwner, eglOwner,
                  direct && viaEgl && direct == viaEgl ? "yes" : "no");
    }
}

void auditLoadedAngleLibraries() {
#if defined(RTLD_NOLOAD)
    struct LibraryProbe {
        const char* name;
        const char* symbols[4];
    };
    static const LibraryProbe probes[] = {
        {"libEGL_angle.so", {"eglGetDisplay", "eglInitialize", "eglCreateContext", "eglMakeCurrent"}},
        {"libGLESv2_angle.so", {"glGetString", "glDrawElements", "glDrawArrays", nullptr}},
        {"libGLESv1_CM_angle.so", {"glGetString", "glDrawArrays", nullptr, nullptr}},
        {"libfeature_support_angle.so", {nullptr, nullptr, nullptr, nullptr}}
    };

    for (const auto& probe : probes) {
        // RTLD_NOLOAD is deliberately used: this checks an existing mapping only.
        // It must not load ANGLE or run its constructors as part of this diagnostic.
        void* handle = dlopen(probe.name, RTLD_NOW | RTLD_NOLOAD);
        if (!handle) {
            log::info("FALKANA_ANGLE_LIBRARY name={} loaded=no mode=RTLD_NOLOAD_ONLY", probe.name);
            continue;
        }

        log::info("FALKANA_ANGLE_LIBRARY name={} loaded=yes mode=RTLD_NOLOAD_ONLY", probe.name);

        for (const char* symbol : probe.symbols) {
            if (!symbol) continue;
            void* address = dlsym(handle, symbol);
            Dl_info symbolInfo{};
            const char* owner = symbolOwner(address, symbolInfo);
            log::info("FALKANA_ANGLE_SYMBOL library={} symbol={} available={} owner={}",
                      probe.name, symbol, address ? "yes" : "no", owner);
        }
        dlclose(handle);
    }
#else
    log::warn("FALKANA_ANGLE_LIBRARY RTLD_NOLOAD is unavailable on this platform; no load attempt was made");
#endif
}

void falkanaNativeOnPause(void* env, void* thiz) {
    auto* director = cocos2d::CCDirector::sharedDirector();
    if (!env || !thiz || !director) {
        static std::atomic<unsigned> skipped{0};
        const unsigned count = skipped.fetch_add(1) + 1;
        log::warn("FALKANA_PAUSE_GUARD action=SKIP_NATIVE_PAUSE reason={} env={} receiver={} director={} count={}",
                  !env ? "JNI_ENV_NULL" : (!thiz ? "JNI_RECEIVER_NULL" : "COCOS_DIRECTOR_NULL"),
                  env, thiz, static_cast<void*>(director), count);
        return;
    }
    if (gOriginalNativeOnPause) gOriginalNativeOnPause(env, thiz);
}

void installPauseSafetyGuard() {
#if defined(GEODE_IS_ANDROID)
    constexpr const char* symbol = "Java_org_cocos2dx_lib_Cocos2dxRenderer_nativeOnPause";
    void* target = dlsym(RTLD_DEFAULT, symbol);
    if (!target) {
        log::warn("FALKANA_PAUSE_GUARD status=SKIPPED reason=JNI_SYMBOL_NOT_FOUND symbol={}", symbol);
        return;
    }
    Dl_info info{};
    const char* owner = symbolOwner(target, info);
    if (!owner || !std::strstr(owner, "libcocos2dcpp.so")) {
        log::warn("FALKANA_PAUSE_GUARD status=SKIPPED reason=UNEXPECTED_SYMBOL_OWNER owner={}", owner ? owner : "unknown");
        return;
    }
    tulip::hook::WrapperMetadata metadata{
        .m_convention = geode::hook::createConvention(tulip::hook::TulipConvention::Default),
        .m_abstract = tulip::hook::AbstractFunction::from<void(void*, void*)>()
    };
    auto wrapped = geode::hook::createWrapper(target, metadata);
    if (wrapped.isErr()) {
        log::error("FALKANA_PAUSE_GUARD status=FAILED reason=ORIGINAL_WRAPPER_FAILED error={}", wrapped.unwrapErr());
        return;
    }
    gOriginalNativeOnPause = reinterpret_cast<NativePauseFn>(wrapped.unwrap());
    auto hook = Mod::get()->hook(target, &falkanaNativeOnPause,
                                 "Falkana Cocos nativeOnPause null guard",
                                 tulip::hook::TulipConvention::Default);
    if (hook.isErr()) {
        gOriginalNativeOnPause = nullptr;
        log::error("FALKANA_PAUSE_GUARD status=FAILED reason=HOOK_INSTALL_FAILED error={}", hook.unwrapErr());
        return;
    }
    gPauseLifecycleHooks.push_back(hook.unwrap());
    log::info("FALKANA_PAUSE_GUARD status=INSTALLED owner={} policy=SKIP_ONLY_IF_JNI_OR_COCOS_DIRECTOR_NULL", owner);
#endif
}

void installTouchSafetyGuard() {
#if defined(GEODE_IS_ANDROID)
    // Geode's Android JNI touch path dispatches through
    // CCDirector::sharedDirector()->getOpenGLView() without null checks.
    // Stop only touch events while that Cocos target is unavailable.
    gTouchSafetyListener = geode::AndroidRichInputEvent().listen(
        [](std::int64_t timestamp, int deviceId, int eventSource, geode::AndroidRichInput input) -> bool {
            const auto* touch = std::get_if<geode::AndroidTouchInput>(&input);
            if (!touch) return false;

            auto* director = cocos2d::CCDirector::sharedDirector();
            auto* view = director ? director->getOpenGLView() : nullptr;
            if (director && view) return false;

            static std::atomic<unsigned> suppressed{0};
            const unsigned event = suppressed.fetch_add(1) + 1;
            if (event <= 16) {
                log::warn(
                    "FALKANA_TOUCH_GUARD action=SUPPRESS reason={} event={} timestamp={} device_id={} source={} touch_type={} touch_count={} director={} view={}",
                    director ? "OPENGL_VIEW_NULL" : "DIRECTOR_NULL",
                    event, timestamp, deviceId, eventSource,
                    static_cast<int>(touch->type()), touch->touches().size(),
                    static_cast<void*>(director), static_cast<void*>(view)
                );
            }
            return true; // ListenerResult::Stop: prevent Geode's unsafe Cocos dereference.
        },
        1000000
    );
    log::info("FALKANA_TOUCH_GUARD status=INSTALLED priority=1000000 policy=DROP_TOUCH_ONLY_WHEN_DIRECTOR_OR_OPENGL_VIEW_NULL");
#endif
}

}

// Passive first-stage scene inventory: observe real CCSprite submissions while
// preserving the stock GLES draw. This records texture identity/dimensions only;
// it deliberately does not read GLES texture storage or alter draw state.
namespace {
std::atomic<std::uint64_t> gObservedSpriteDraws{0};
std::atomic<std::uint64_t> gObservedSpriteNullTextures{0};
std::atomic<std::uint64_t> gObservedBatchDraws{0};
std::atomic<std::uint64_t> gObservedBatchQuads{0};
std::atomic<std::uint64_t> gObservedParticleDraws{0};
std::atomic<std::uint64_t> gObservedParticleQuads{0};
std::atomic<std::uint64_t> gObservedParticleBatchDraws{0};
std::atomic<std::uint64_t> gObservedParticleBatchQuads{0};
std::atomic<std::uint64_t> gObservedDrawNodeTriangles{0};
std::atomic<std::uint64_t> gObservedLayerColorDraws{0};
std::atomic<std::uint64_t> gObservedProgressTimerTriangles{0};
std::atomic<std::uint64_t> gObservedMotionStreakSegments{0};
std::atomic<std::uint64_t> gObservedGridBlits{0};
std::atomic<std::uint64_t> gCapturedGridTriangles{0};
std::atomic<std::uint64_t> gGridCaptureFailures{0};
std::atomic<std::uint64_t> gObservedRenderTextureBegins{0};
std::atomic<std::uint64_t> gObservedRenderTextureEnds{0};
std::atomic<std::uint64_t> gRejectedCustomShaderDraws{0};
std::atomic<std::uint64_t> gCapturedCustomShaderPrograms{0};
std::atomic<std::uint64_t> gCustomShaderSourceBytes{0};
std::atomic<std::uint64_t> gCustomShaderCompileSuccesses{0};
std::atomic<std::uint64_t> gCustomShaderCompileFailures{0};
struct FalkanaCapturedShaderSource {
    std::uint64_t vertexHash = 0;
    std::uint64_t fragmentHash = 0;
    std::size_t vertexBytes = 0;
    std::size_t fragmentBytes = 0;
    std::string vertexSource;
    std::string fragmentSource;
    std::vector<std::uint8_t> vertexSpirv;
    std::vector<std::uint8_t> fragmentSpirv;
    bool backendShaderRegistered = false;
    bool translationFailed = false;
    std::string vertexError;
    std::string fragmentError;
};
std::mutex gCustomShaderSourceMutex;
std::unordered_map<cocos2d::CCGLProgram*, FalkanaCapturedShaderSource> gCustomShaderSources;
std::atomic<std::uint64_t> gVulkanSuppressedGlesDraws{0};
std::mutex gSpriteTextureInventoryMutex;
std::unordered_set<unsigned int> gSpriteTextureNames;
constexpr std::size_t kMaxLoggedSpriteTextures = 32;

// Stable per-initialization identity for texture resources. GL names and object
// addresses can be recycled; the generation distinguishes reinitializations
// and pointer reuse without dereferencing stale pointers on the render path.
std::mutex gTextureGenerationMutex;
std::unordered_map<std::uintptr_t, std::uint64_t> gTextureGenerations;
struct TextureReadbackAttemptState {
    std::uint8_t attempts = 0;
    std::uint64_t lastFrame = 0;
};
std::unordered_map<std::uint64_t, TextureReadbackAttemptState> gTextureReadbackAttempts;
std::atomic<std::uint64_t> gTextureRetryFrame{0};
constexpr std::uint8_t kTextureReadbackMaxAttempts = 4;
std::unordered_map<std::uint64_t, std::vector<std::uint8_t>> gCapturedRgba8Textures;
std::unordered_map<std::uint64_t, std::pair<std::uint32_t, std::uint32_t>> gCapturedRgba8Dimensions;
std::unordered_set<std::uint64_t> gVulkanUploadedTextureGenerations;
std::size_t gCapturedRgba8Bytes = 0;
// This is a transient CPU staging budget, not a permanent texture cache.
// Successfully uploaded generations release their RGBA8 staging bytes immediately.
constexpr std::size_t kTextureCaptureBudgetBytes = 96u * 1024u * 1024u;
constexpr std::size_t kTextureCaptureMaxSingleBytes = 64u * 1024u * 1024u;
std::atomic<std::uint64_t> gNextTextureGeneration{1};
std::atomic<std::uint64_t> gTextureCaptureSuccesses{0};
std::atomic<std::uint64_t> gTextureCaptureBudgetDrops{0};

std::uint64_t findOrRegisterTextureGeneration(CCTexture2D* texture) {
    if (!texture) return 0;
    const auto key = reinterpret_cast<std::uintptr_t>(texture);
    std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
    const auto existing = gTextureGenerations.find(key);
    if (existing != gTextureGenerations.end()) return existing->second;
    const auto generation = gNextTextureGeneration.fetch_add(1, std::memory_order_relaxed);
    try {
        gTextureGenerations.emplace(key, generation);
    } catch (...) {
        return 0;
    }
    return generation;
}

bool claimTextureReadbackAttempt(std::uint64_t generation) {
    if (!generation) return false;
    const auto frame = gTextureRetryFrame.load(std::memory_order_acquire);
    std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
    try {
        auto& state = gTextureReadbackAttempts[generation];
        if (state.lastFrame == frame || state.attempts >= kTextureReadbackMaxAttempts)
            return false;
        state.lastFrame = frame;
        ++state.attempts;
        return true;
    } catch (...) {
        return false;
    }
}

std::uint64_t registerTextureGeneration(CCTexture2D* texture) {
    if (!texture) return 0;
    const auto key = reinterpret_cast<std::uintptr_t>(texture);
    const auto generation = gNextTextureGeneration.fetch_add(1, std::memory_order_relaxed);
    std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
    const auto old = gTextureGenerations.find(key);
    if (old != gTextureGenerations.end()) {
        const auto captured = gCapturedRgba8Textures.find(old->second);
        if (captured != gCapturedRgba8Textures.end()) {
            gCapturedRgba8Bytes -= captured->second.size();
            gCapturedRgba8Textures.erase(captured);
        }
        gCapturedRgba8Dimensions.erase(old->second);
        gVulkanUploadedTextureGenerations.erase(old->second);
        gTextureReadbackAttempts.erase(old->second);
    }
    gTextureGenerations[key] = generation;
    return generation;
}

bool retainRgba8Texture(std::uint64_t generation, std::uint32_t width, std::uint32_t height,
                        std::vector<std::uint8_t>&& bytes) {
    if (!generation || !width || !height || bytes.empty() ||
        width > std::numeric_limits<std::size_t>::max() / 4u / height ||
        bytes.size() != static_cast<std::size_t>(width) * height * 4u) return false;
    std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
    if (bytes.size() > kTextureCaptureBudgetBytes - gCapturedRgba8Bytes) {
        gTextureCaptureBudgetDrops.fetch_add(1, std::memory_order_relaxed);
        return false;
    }
    const auto byteCount = bytes.size();
    bool bytesInserted = false;
    try {
        bytesInserted = gCapturedRgba8Textures.emplace(generation, std::move(bytes)).second;
        if (!bytesInserted) return false;
        const auto dimensionsInserted = gCapturedRgba8Dimensions.emplace(
            generation, std::make_pair(width, height)).second;
        if (!dimensionsInserted) {
            gCapturedRgba8Textures.erase(generation);
            return false;
        }
    } catch (...) {
        if (bytesInserted) gCapturedRgba8Textures.erase(generation);
        gCapturedRgba8Dimensions.erase(generation);
        gTextureCaptureBudgetDrops.fetch_add(1, std::memory_order_relaxed);
        return false;
    }
    gCapturedRgba8Bytes += byteCount;
    gTextureCaptureSuccesses.fetch_add(1, std::memory_order_relaxed);
    return true;
}

std::size_t capturedRgba8Bytes() {
    std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
    return gCapturedRgba8Bytes;
}

bool uploadRetainedRgba8Texture(std::uint64_t generation, std::uint32_t width,
                                std::uint32_t height) {
    std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
    const auto it = gCapturedRgba8Textures.find(generation);
    if (it == gCapturedRgba8Textures.end()) return false;
    auto upload = reinterpret_cast<FalkanaVkUploadTextureFn>(
        dlsym(RTLD_DEFAULT, "falkana_vk_upload_rgba8_texture_v1"));
    if (!upload) return false;
    const bool uploaded = upload(generation, width, height, it->second.data(), it->second.size()) == 1;
    if (!uploaded) return false;
    // Record backend ownership before releasing the CPU staging copy. If the
    // bookkeeping allocation fails, keep the bytes so a later replay can retry.
    try {
        gVulkanUploadedTextureGenerations.insert(generation);
    } catch (...) {
        log::error("FALKANA_VK_TEXTURE_TRACKING status=FAILED generation={} reason=ALLOCATION_FAILURE backend_upload=SUCCEEDED staging=RETAINED", generation);
        return false;
    }

    // The Vulkan backend has synchronously copied the supplied bytes into its
    // upload resources. Retaining every successful RGBA8 image permanently
    // exhausted the 64 MiB budget and caused most later scene textures to be
    // rejected. Keep only failed/pending uploads in the CPU staging cache.
    const auto uploadedBytes = it->second.size();
    gCapturedRgba8Textures.erase(it);
    gCapturedRgba8Dimensions.erase(generation);
    gCapturedRgba8Bytes = uploadedBytes <= gCapturedRgba8Bytes
        ? gCapturedRgba8Bytes - uploadedBytes : 0u;
    return true;
}

bool isVulkanTextureUploaded(std::uint64_t generation) {
    if (generation == FALKANA_VK_SOLID_WHITE_TEXTURE_GENERATION_V1) return true;
    if (!generation) return false;
    { std::lock_guard<std::mutex> targetLock(gFalkanaRenderTargetMutex);
      for (const auto& entry : gFalkanaRenderTargetTextures) if (entry.second == generation) return true; }
    std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
    return gVulkanUploadedTextureGenerations.find(generation) != gVulkanUploadedTextureGenerations.end();
}

// Textures created before the Vulkan device becomes ready remain retained in
// the bounded RGBA8 capture cache. Replay them once the surface startup succeeds.
void uploadPendingRgba8Textures() {
    std::vector<std::tuple<std::uint64_t, std::uint32_t, std::uint32_t>> pending;
    try {
        {
            std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
            pending.reserve(gCapturedRgba8Dimensions.size());
            for (const auto& entry : gCapturedRgba8Dimensions) {
                if (gVulkanUploadedTextureGenerations.find(entry.first) ==
                    gVulkanUploadedTextureGenerations.end()) {
                    pending.emplace_back(entry.first, entry.second.first, entry.second.second);
                }
            }
        }
    } catch (...) {
        log::error("FALKANA_VK_TEXTURE_REPLAY status=DEFERRED reason=HOST_ALLOCATION_FAILURE");
        return;
    }
    std::size_t uploaded = 0;
    std::size_t failed = 0;
    for (const auto& item : pending) {
        if (uploadRetainedRgba8Texture(std::get<0>(item), std::get<1>(item), std::get<2>(item)))
            ++uploaded;
        else
            ++failed;
    }
    log::info("FALKANA_VK_TEXTURE_REPLAY retained={} uploaded_now={} failed={} policy=RGBA8_ONLY", pending.size(), uploaded, failed);
}

std::uint64_t findTextureGeneration(const CCTexture2D* texture) {
    if (!texture) return 0;
    const auto key = reinterpret_cast<std::uintptr_t>(texture);
    std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
    const auto it = gTextureGenerations.find(key);
    return it == gTextureGenerations.end() ? 0 : it->second;
}

// Bounded, POD-only snapshots of the actual CCSprite draw submissions.
// Pointers are identity tokens only; the Vulkan consumer must validate lifetime
// and texture-generation before dereferencing or reusing any object.
struct FalkanaSpriteVertex {
    float x = 0.f, y = 0.f, z = 0.f;
    std::uint8_t red = 255, green = 255, blue = 255, alpha = 255;
    float u = 0.f, v = 0.f;
};

struct FalkanaSpriteDrawRecord {
    std::uintptr_t sprite = 0;
    std::uintptr_t texture = 0;
    std::uint64_t textureGeneration = 0;
    std::uint32_t glTexture = 0;
    std::uint32_t textureWidth = 0;
    std::uint32_t textureHeight = 0;
    float positionX = 0.f, positionY = 0.f;
    float scaleX = 1.f, scaleY = 1.f;
    float rotation = 0.f;
    float anchorX = 0.f, anchorY = 0.f;
    float contentWidth = 0.f, contentHeight = 0.f;
    // CCSprite texture rectangle is expressed in source texture pixels.
    float textureRectX = 0.f, textureRectY = 0.f;
    float textureRectWidth = 0.f, textureRectHeight = 0.f;
    // Preserve the exact Cocos blend factors for Vulkan pipeline mapping.
    std::uint32_t blendSrc = 0, blendDst = 0;
    // 0=quad sprite, 1=indexed grid triangle; sequence order is shared.
    std::uint32_t drawKind = 0;
    std::uint64_t renderTargetGeneration = 0;
    std::uint64_t shaderProgramId = 0;
    // Exact Cocos quad order: top-left, bottom-left, top-right, bottom-right.
    FalkanaSpriteVertex vertices[4]{};
    float vertexZ = 0.f;
    std::uint32_t zOrder = 0;
    std::uint8_t red = 255, green = 255, blue = 255, opacity = 255;
    std::uint8_t flipX = 0, flipY = 0;
    std::uint8_t transformValid = 0;
    std::uint32_t stencilMode = 0;
    std::uint32_t stencilReference = 0;
    std::uint32_t stencilCompareMask = 0xffu;
    std::uint32_t stencilWriteMask = 0xffu;
    std::uint32_t stencilCompareOp = GL_ALWAYS;
    std::uint32_t stencilFailOp = GL_KEEP;
    std::uint32_t stencilDepthFailOp = GL_KEEP;
    std::uint32_t stencilPassOp = GL_KEEP;
    // Current Vulkan pipeline supports full writes or the explicit stencil-mask pass only.
    std::uint32_t colorWriteMask = 0x0fu;
    std::uint32_t scissorEnabled = 0;
    std::int32_t scissorX = 0;
    std::int32_t scissorY = 0;
    std::int32_t scissorWidth = 0;
    std::int32_t scissorHeight = 0;
};
constexpr std::size_t kSpriteSnapshotCapacity = 16384;
std::array<FalkanaSpriteDrawRecord, kSpriteSnapshotCapacity> gSpriteDrawSnapshots{};
// Writers and frame readers share this mutex so the POD snapshot payload is never raced.
std::mutex gSpriteSnapshotMutex;
std::atomic<std::uint64_t> gSpriteSnapshotSequence{0};
// Draw callbacks that cannot emit a Vulkan snapshot invalidate that Cocos frame.
std::atomic<std::uint64_t> gVulkanCaptureFailureSequence{0};
void markVulkanCaptureFailure(const char* reason) {
    const auto count = gVulkanCaptureFailureSequence.fetch_add(1, std::memory_order_relaxed) + 1;
    if (count <= 16 || count % 120 == 0)
        log::warn("FALKANA_VK_CAPTURE_FAILURE count={} reason={}", count, reason ? reason : "unknown");
}
std::atomic<std::uint64_t> gSpriteSnapshotOverwrites{0};
std::atomic<std::uint64_t> gSpriteSnapshotsWithoutTextureGeneration{0};
std::atomic<std::uint64_t> gValidatedSpriteFrames{0};
std::mutex gPendingVulkanFrameMutex;
std::vector<FalkanaVkSpriteV1> gPendingVulkanFrame;
std::atomic<std::uint64_t> gPendingVulkanFrameNumber{0};
std::atomic<std::uint64_t> gVulkanPresentedFrames{0};
std::atomic<bool> gVulkanHasPresentedFrame{false};
std::atomic<std::uint64_t> gVulkanPresentFailures{0};
std::atomic<std::uint64_t> gVulkanNoCaptureFrames{0};
std::atomic<bool> gVulkanSurfaceStartInProgress{false};
std::atomic<bool> gVulkanSurfaceStarted{false};
std::atomic<unsigned> gVulkanSurfaceStartAttempts{0};
std::atomic<bool> gVulkanSurfaceOwnershipBlockerReported{false};

// Create a Vulkan surface/swapchain only after the real Cocos draw thread,
// EGL context and EGL surface have been correlated. This does not submit or
// present a Vulkan frame; GLES remains the live presentation owner.
void tryStartVulkanSurfaceAfterThreadValidation() {
    if (!gCocosThreadCorrelationValidated.load(std::memory_order_acquire) ||
        gVulkanSurfaceStarted.load(std::memory_order_acquire)) return;
    auto requested = reinterpret_cast<FalkanaVkStartupRequestedFn>(
        dlsym(RTLD_DEFAULT, "falkana_vk_startup_requested_v1"));
    if (!requested || requested() != 1) return;

    // Do not create WSI from this per-frame callback: after EGL releases its
    // old surface, gVulkanNativeWindow may still refer to the retired window.
    // The only authorized start point is observeEglCreateWindowSurface, which
    // receives the replacement ANativeWindow before EGL can claim it and can
    // atomically choose Vulkan WSI plus a Cocos pbuffer.
    const bool eglReleased =
        gGameEglContextUnbound.load(std::memory_order_acquire) &&
        gGameEglSurfaceDestroyed.load(std::memory_order_acquire);
    if (eglReleased) {
        bool expected = false;
        if (gVulkanSurfaceOwnershipBlockerReported.compare_exchange_strong(
                expected, true, std::memory_order_acq_rel)) {
            log::info("FALKANA_VK_SURFACE_START status=WAITING_FOR_REPLACEMENT_WINDOW reason=EGL_RELEASE_CONFIRMED action=DEFER_TO_GLTHREAD_SURFACE_CREATE_CALLBACK policy=NO_STALE_NATIVE_WINDOW");
        }
        return;
    }

    bool expected = false;
    if (gVulkanSurfaceOwnershipBlockerReported.compare_exchange_strong(
            expected, true, std::memory_order_acq_rel)) {
        log::warn("FALKANA_VK_SURFACE_START status=BLOCKED reason=EGL_STILL_OWNS_GAME_WINDOW context_unbound={} surface_destroyed={} policy=NO_COMPETING_WSI",
            gGameEglContextUnbound.load(std::memory_order_acquire) ? "yes" : "no",
            gGameEglSurfaceDestroyed.load(std::memory_order_acquire) ? "yes" : "no");
    }
}

bool isSupportedCocosBlendFactor(std::uint32_t factor, bool sourceFactor) {
    switch (factor) {
        case 0x0000u: case 0x0001u:
        case 0x0300u: case 0x0301u: case 0x0302u: case 0x0303u:
        case 0x0304u: case 0x0305u: case 0x0306u: case 0x0307u:
            return true;
        // Vulkan permits SRC_ALPHA_SATURATE only as the source color factor.
        // Accepting it as a destination factor creates an invalid pipeline.
        case 0x0308u: // GL_SRC_ALPHA_SATURATE
            return sourceFactor;
        default:
            return false;
    }
}

// Build an ordered ABI batch from one original Cocos drawScene call.
// This is staging/validation only; presentation stays on GLES until the
// complete scene and surface ownership are verified on the device.
void clearPendingVulkanFrame() {
    std::lock_guard<std::mutex> lock(gPendingVulkanFrameMutex);
    gPendingVulkanFrame.clear();
    gPendingVulkanFrameNumber.store(0, std::memory_order_release);
}

bool isVulkanSpriteProgramSupported(cocos2d::CCGLProgram* program) {
    if (!program) return false;
    auto* cache = cocos2d::CCShaderCache::sharedShaderCache();
    auto* supported = cache ? cache->programForKey(kCCShader_PositionTextureColor) : nullptr;
    if (supported && program == supported) return true;
    std::lock_guard<std::mutex> lock(gCustomShaderSourceMutex);
    const auto it = gCustomShaderSources.find(program);
    return it != gCustomShaderSources.end() && it->second.backendShaderRegistered;
}
bool isVulkanSpriteShaderSupported(cocos2d::CCNode* node) {
    return node && isVulkanSpriteProgramSupported(node->getShaderProgram());
}
std::uint64_t vulkanCustomShaderProgramId(cocos2d::CCGLProgram* program) {
    if (!program) return 0u;
    auto* cache = cocos2d::CCShaderCache::sharedShaderCache();
    auto* stock = cache ? cache->programForKey(kCCShader_PositionTextureColor) : nullptr;
    if (program == stock) return 0u;
    std::lock_guard<std::mutex> lock(gCustomShaderSourceMutex);
    const auto it = gCustomShaderSources.find(program);
    return it != gCustomShaderSources.end() && it->second.backendShaderRegistered
        ? static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(program)) : 0u;
}
void rejectUnsupportedSpriteShader(cocos2d::CCNode* node, const char* drawable) {
    if (!gVulkanCaptureEnabled.load(std::memory_order_acquire) || gVulkanRenderTextureDepth > 0) return;
    if (!isVulkanSpriteShaderSupported(node)) {
        gRejectedCustomShaderDraws.fetch_add(1, std::memory_order_relaxed);
        markVulkanCaptureFailure(drawable);
    }
}

void validateCapturedSpriteFrame(std::uint64_t firstSequence, std::uint64_t firstFailureSequence) {
    clearPendingVulkanFrame();
    gVulkanSceneCoverageReady.store(false, std::memory_order_release);
    if (!gVulkanCaptureEnabled.load(std::memory_order_acquire) || gVulkanRenderTextureDepth > 0) return;
    const auto endSequence = gSpriteSnapshotSequence.load(std::memory_order_acquire);
    const auto endFailureSequence = gVulkanCaptureFailureSequence.load(std::memory_order_acquire);
    const auto captureFailures = endFailureSequence - firstFailureSequence;
    if (captureFailures != 0) {
        log::warn("FALKANA_VK_FRAME_STAGE status=INCOMPLETE reason=UNSNAPSHOTTED_DRAW_CALLBACK failures={}", captureFailures);
        return;
    }
    if (endSequence <= firstSequence) return;
    const auto count = endSequence - firstSequence;
    if (count > kSpriteSnapshotCapacity) {
        log::warn("FALKANA_VK_FRAME_STAGE status=INCOMPLETE reason=SNAPSHOT_RING_OVERFLOW count={} capacity={}",
                  count, kSpriteSnapshotCapacity);
        return;
    }

    std::size_t renderTargetRecords = 0;
    std::size_t missingGeneration = 0;
    std::size_t invalidTransform = 0;
    std::size_t unsupportedBlend = 0;
    std::size_t unsupportedColorMask = 0;
    std::vector<FalkanaVkSpriteV1> batch;
    try {
        batch.reserve(static_cast<std::size_t>(count));
    } catch (...) {
        log::warn("FALKANA_VK_FRAME_STAGE status=INCOMPLETE reason=HOST_ALLOCATION_FAILURE count={}", count);
        return;
    }
    {
        std::lock_guard<std::mutex> lock(gSpriteSnapshotMutex);
        for (std::uint64_t sequence = firstSequence; sequence < endSequence; ++sequence) {
            const auto& snapshot = gSpriteDrawSnapshots[
                static_cast<std::size_t>(sequence % kSpriteSnapshotCapacity)];
            if (snapshot.renderTargetGeneration != 0) { ++renderTargetRecords; continue; }
            if (!snapshot.textureGeneration || !isVulkanTextureUploaded(snapshot.textureGeneration)) {
                ++missingGeneration;
                continue;
            }
            if (!snapshot.transformValid) {
                ++invalidTransform;
                continue;
            }
            // Common Cocos blend factors are mapped to cached Vulkan
            // graphics-pipeline variants. Unsupported extension/constant
            // factors remain excluded rather than being rendered incorrectly.
            if (!isSupportedCocosBlendFactor(snapshot.blendSrc, true) ||
                !isSupportedCocosBlendFactor(snapshot.blendDst, false)) {
                ++unsupportedBlend;
                continue;
            }
            // Partial GL channel masks are not represented by the Vulkan pipeline ABI.
            // All-off is allowed only for the explicit stencil-mask pass.
            if (snapshot.colorWriteMask != 0x0fu &&
                !(snapshot.colorWriteMask == 0u && snapshot.stencilMode == 1u)) {
                ++unsupportedColorMask;
                continue;
            }
            FalkanaVkSpriteV1 sprite{};
            sprite.texture_generation = snapshot.textureGeneration;
            sprite.blend_src = snapshot.blendSrc;
            sprite.blend_dst = snapshot.blendDst;
            sprite.draw_kind = snapshot.drawKind;
            sprite.shader_program_id = snapshot.shaderProgramId;
            sprite.stencil_mode = snapshot.stencilMode;
            sprite.stencil_reference = snapshot.stencilReference;
            sprite.stencil_compare_mask = snapshot.stencilCompareMask;
            sprite.stencil_write_mask = snapshot.stencilWriteMask;
            sprite.stencil_compare_op = snapshot.stencilCompareOp;
            sprite.stencil_fail_op = snapshot.stencilFailOp;
            sprite.stencil_depth_fail_op = snapshot.stencilDepthFailOp;
            sprite.stencil_pass_op = snapshot.stencilPassOp;
            sprite.scissor_enabled = snapshot.scissorEnabled;
            sprite.scissor_x = snapshot.scissorX;
            sprite.scissor_y = snapshot.scissorY;
            sprite.scissor_width = snapshot.scissorWidth;
            sprite.scissor_height = snapshot.scissorHeight;
            for (std::size_t vertex = 0; vertex < 4; ++vertex) {
                const auto& source = snapshot.vertices[vertex];
                auto& target = sprite.vertices[vertex];
                target.x = source.x;
                target.y = source.y;
                target.u = source.u;
                target.v = source.v;
                target.r = source.red;
                target.g = source.green;
                target.b = source.blue;
                target.a = source.alpha;
            }
            batch.emplace_back(sprite);
        }
    }

    const auto frame = gValidatedSpriteFrames.fetch_add(1, std::memory_order_relaxed) + 1;
    const bool completeSnapshot = missingGeneration == 0 && invalidTransform == 0 &&
        unsupportedBlend == 0 && unsupportedColorMask == 0 && batch.size() + renderTargetRecords == count;
    // This is an opt-in device handoff test, not a claim of final visual parity.
    // Require every captured record in this Cocos frame to have a Vulkan texture,
    // transform, and supported blend mapping before allowing the next-window test.
    const std::size_t stagedCount = batch.size();
    gVulkanSceneCoverageReady.store(completeSnapshot && stagedCount != 0,
                                    std::memory_order_release);

    // Keep the Vulkan image advancing when an individual texture or drawable
    // cannot be represented. Previously one missing texture invalidated the
    // entire frame, leaving the previous loading/menu frame frozen onscreen.
    const bool hasRenderableSprites = stagedCount != 0;
    if (hasRenderableSprites) {
        std::lock_guard<std::mutex> lock(gPendingVulkanFrameMutex);
        gPendingVulkanFrame.swap(batch);
        gPendingVulkanFrameNumber.store(frame, std::memory_order_release);
    }
    if (frame <= 8 || frame % 120 == 0 || !completeSnapshot) {
        log::info("FALKANA_VK_FRAME_STAGE frame={} source_records={} staged={} missing_texture_generation={} invalid_transform={} unsupported_blend={} unsupported_color_mask={} capture_complete={} batch_staged={} scene_coverage=UNVERIFIED sprite_draws={} batch_draws={} batch_quads={} particle_draws={} particle_quads={} particle_batch_draws={} particle_batch_quads={} drawnode_triangles={} layer_color_draws={} progress_timer_triangles={} motionstreak_segments={} gles_draws_suppressed={} vk_queue_submit=NO present=NO render_path=CAPTURE_ONLY",
                  frame, count, stagedCount, missingGeneration, invalidTransform, unsupportedBlend,
                  unsupportedColorMask, completeSnapshot ? "yes" : "no", hasRenderableSprites ? "yes" : "no",
                  gObservedSpriteDraws.load(), gObservedBatchDraws.load(), gObservedBatchQuads.load(),
                  gObservedParticleDraws.load(), gObservedParticleQuads.load(),
                  gObservedParticleBatchDraws.load(), gObservedParticleBatchQuads.load(),
                  gObservedDrawNodeTriangles.load(), gObservedLayerColorDraws.load(),
                  gObservedProgressTimerTriangles.load(), gObservedMotionStreakSegments.load(),
                  gVulkanSuppressedGlesDraws.load());
        log::info("FALKANA_VK_UNSUPPORTED_PATHS grid_blits={} grid_triangles_captured={} grid_capture_failures={} render_texture_begin={} render_texture_end={} render_texture_backend=GLES_FBO custom_shader_draws={} ordered_draw_stream=SPRITE_PLUS_GRID_TRIANGLE_SINGLE_PASS policy=KEEP_GLES_OWNER",
                  gObservedGridBlits.load(), gCapturedGridTriangles.load(), gGridCaptureFailures.load(),
                  gObservedRenderTextureBegins.load(), gObservedRenderTextureEnds.load(), gRejectedCustomShaderDraws.load());
    }
}

void renderValidatedVulkanFrameAfterEglSwap(EGLSurface surface) {
    if (!gVulkanTakeoverActive.load(std::memory_order_acquire) ||
        !gVulkanSurfaceStarted.load(std::memory_order_acquire) ||
        reinterpret_cast<std::uintptr_t>(surface) !=
            gVulkanPbufferSurface.load(std::memory_order_acquire)) return;

    // Never present a partial scene: missing textures, unsupported blend state,
    // snapshot overflow, or invalid transforms must keep GLES as the owner.
    // This also prevents a partial Vulkan frame from authorizing GLES suppression.
    if (!gVulkanSceneCoverageReady.load(std::memory_order_acquire)) {
        gVulkanHasPresentedFrame.store(false, std::memory_order_release);
        const auto skipped = gVulkanIncompleteSceneFrames.fetch_add(1, std::memory_order_relaxed) + 1;
        if (skipped <= 8 || skipped % 120 == 0) {
            log::warn("FALKANA_VK_PRESENT status=SKIPPED reason=SCENE_COVERAGE_INCOMPLETE skipped_total={} policy=KEEP_GLES_OWNER",
                skipped);
        }
        return;
    }

    std::vector<FalkanaVkSpriteV1> frame;
    std::uint64_t frameNumber = 0;
    {
        std::lock_guard<std::mutex> lock(gPendingVulkanFrameMutex);
        frame.swap(gPendingVulkanFrame);
        frameNumber = gPendingVulkanFrameNumber.exchange(0, std::memory_order_acq_rel);
    }
    if (frame.empty()) {
        gVulkanHasPresentedFrame.store(false, std::memory_order_release);
        const auto skipped = gVulkanNoCaptureFrames.fetch_add(1, std::memory_order_relaxed) + 1;
        if (skipped <= 8 || skipped % 120 == 0) {
            log::warn("FALKANA_VK_PRESENT status=SKIPPED reason=NO_COMPLETE_CAPTURED_FRAME skipped_total={}", skipped);
        }
        return;
    }

    auto render = reinterpret_cast<FalkanaVkRenderDrawsFn>(
        dlsym(RTLD_DEFAULT, "falkana_vk_render_draws_v1"));
    if (!render) {
        gVulkanHasPresentedFrame.store(false, std::memory_order_release);
        log::error("FALKANA_VK_PRESENT status=FAILED reason=RENDER_EXPORT_NOT_VISIBLE");
        return;
    }
    const bool presented = render(frame.data(), frame.size()) == 1;
    // A takeover request is not proof that Vulkan owns presentation. Only
    // suppress GLES after the backend reports successful queue submit/present.
    gVulkanHasPresentedFrame.store(presented, std::memory_order_release);
    const auto resultCount = presented
        ? gVulkanPresentedFrames.fetch_add(1, std::memory_order_relaxed) + 1
        : gVulkanPresentFailures.fetch_add(1, std::memory_order_relaxed) + 1;
    if (resultCount <= 8 || resultCount % 120 == 0) {
        log::info("FALKANA_VK_PRESENT frame={} ordered_draws={} present_api={} result_count={} visual_validation=REQUIRED handoff=EXPERIMENTAL_PBUFFER_AFTER_EGL_SWAP",
            frameNumber, frame.size(), presented ? "PASS" : "FAIL", resultCount);
    }
}

}

// Forward declaration at the same (global) scope as the readback implementation.
bool captureAndUploadGlTexture(std::uint64_t generation, GLuint textureName,
                               unsigned int width, unsigned int height,
                               GLenum& framebufferStatus);
std::uint64_t ensureVulkanTextureReady(CCTexture2D* texture);


// Capture the Cocos GL stencil state after the original draw. Cocos' standard
// ClippingNode mask pass disables color writes and uses GL_INVERT on stencil
// failure; the following child pass uses GL_EQUAL/GL_NOTEQUAL with color writes.
void captureVulkanStencilState(FalkanaSpriteDrawRecord& snapshot) {
    // Scissor is independent of stencil and must be captured for every drawable.
    snapshot.scissorEnabled = glIsEnabled(GL_SCISSOR_TEST) ? 1u : 0u;
    if (snapshot.scissorEnabled) {
        GLint box[4] = {0, 0, 0, 0};
        glGetIntegerv(GL_SCISSOR_BOX, box);
        snapshot.scissorX = box[0];
        snapshot.scissorY = box[1];
        snapshot.scissorWidth = std::max(0, box[2]);
        snapshot.scissorHeight = std::max(0, box[3]);
    }
    GLboolean colorMask[4] = {GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE};
    glGetBooleanv(GL_COLOR_WRITEMASK, colorMask);
    snapshot.colorWriteMask =
        (colorMask[0] == GL_TRUE ? 0x1u : 0u) |
        (colorMask[1] == GL_TRUE ? 0x2u : 0u) |
        (colorMask[2] == GL_TRUE ? 0x4u : 0u) |
        (colorMask[3] == GL_TRUE ? 0x8u : 0u);
    if (!glIsEnabled(GL_STENCIL_TEST)) return;
    GLint stencilFail = GL_KEEP, stencilDepthFail = GL_KEEP, stencilPass = GL_KEEP, stencilFunc = GL_ALWAYS;
    GLint reference = 0, compareMask = 0xff, writeMask = 0xff;
    glGetIntegerv(GL_STENCIL_FAIL, &stencilFail);
    glGetIntegerv(GL_STENCIL_PASS_DEPTH_FAIL, &stencilDepthFail);
    glGetIntegerv(GL_STENCIL_PASS_DEPTH_PASS, &stencilPass);
    glGetIntegerv(GL_STENCIL_FUNC, &stencilFunc);
    glGetIntegerv(GL_STENCIL_REF, &reference);
    glGetIntegerv(GL_STENCIL_VALUE_MASK, &compareMask);
    glGetIntegerv(GL_STENCIL_WRITEMASK, &writeMask);
    const bool colorDisabled = colorMask[0] == GL_FALSE && colorMask[1] == GL_FALSE &&
        colorMask[2] == GL_FALSE && colorMask[3] == GL_FALSE;
    snapshot.stencilFailOp = static_cast<std::uint32_t>(stencilFail);
    snapshot.stencilDepthFailOp = static_cast<std::uint32_t>(stencilDepthFail);
    snapshot.stencilPassOp = static_cast<std::uint32_t>(stencilPass);
    snapshot.stencilCompareOp = static_cast<std::uint32_t>(stencilFunc);
    const bool writesStencil = stencilFail != GL_KEEP || stencilDepthFail != GL_KEEP || stencilPass != GL_KEEP;
    if (colorDisabled && writesStencil) {
        snapshot.stencilMode = 1u;
    } else if (stencilFunc != GL_ALWAYS || writesStencil) {
        // Stencil can be updated while color writes remain enabled (for example
        // GL_ALWAYS + GL_REPLACE). It still needs a stencil-enabled Vulkan pipeline.
        snapshot.stencilMode = 2u;
    }
    snapshot.stencilReference = static_cast<std::uint32_t>(reference);
    snapshot.stencilCompareMask = static_cast<std::uint32_t>(compareMask);
    snapshot.stencilWriteMask = static_cast<std::uint32_t>(writeMask);
}

// Capture the original Cocos GLSL ES byte arrays and submit them to the
// runtime shaderc compiler. Compilation is a separate step from pipeline creation:
// a successful SPIR-V result is not yet a drawable Vulkan program.
std::uint64_t falkanaShaderSourceHash(const char* source) {
    if (!source) return 0;
    std::uint64_t hash = 1469598103934665603ull;
    for (const auto* p = reinterpret_cast<const unsigned char*>(source); *p; ++p) {
        hash ^= *p;
        hash *= 1099511628211ull;
    }
    return hash;
}

// Observe every Cocos shader bind, including custom node classes that do not
// inherit from the sprite hooks. Only the exact stock textured-color program
// currently matches the Vulkan sprite fragment/vertex pipeline.
using FalkanaVkCompileGlslFn = int (*)(std::uint32_t, const char*, std::size_t,
    void*, std::size_t, std::size_t*, char*, std::size_t);
using FalkanaVkRegisterCustomShaderFn = int (*)(std::uint64_t, const void*, std::size_t, const void*, std::size_t);

bool compileCapturedShaderToSpirv(std::uint32_t stage, const std::string& source,
                                  std::vector<std::uint8_t>& spirv, std::string& error) {
    auto compile = reinterpret_cast<FalkanaVkCompileGlslFn>(
        dlsym(RTLD_DEFAULT, "falkana_vk_compile_glsl_to_spirv_v1"));
    if (!compile) {
        error = "runtime shaderc bridge export unavailable";
        return false;
    }
    std::size_t required = 0;
    char diagnostic[2048]{};
    (void)compile(stage, source.data(), source.size(), nullptr, 0,
                  &required, diagnostic, sizeof(diagnostic));
    if (!required || required > 4u * 1024u * 1024u) {
        error = diagnostic[0] ? diagnostic : "shaderc returned invalid SPIR-V size";
        return false;
    }
    try {
        spirv.resize(required);
    } catch (...) {
        error = "SPIR-V output allocation failed";
        return false;
    }
    if (!compile(stage, source.data(), source.size(), spirv.data(), spirv.size(),
                 &required, diagnostic, sizeof(diagnostic))) {
        spirv.clear();
        error = diagnostic[0] ? diagnostic : "shaderc compilation failed";
        return false;
    }
    std::uint32_t spirvMagic = 0;
    if (spirv.size() >= sizeof(spirvMagic))
        std::memcpy(&spirvMagic, spirv.data(), sizeof(spirvMagic));
    if (required != spirv.size() || required < 20u ||
        (required % 4u) != 0u || spirvMagic != 0x07230203u) {
        spirv.clear();
        error = "shaderc returned malformed SPIR-V";
        return false;
    }
    return true;
}

bool registerCapturedCustomShader(cocos2d::CCGLProgram* program) {
    if (!program) return false;
    auto registerShader = reinterpret_cast<FalkanaVkRegisterCustomShaderFn>(
        dlsym(RTLD_DEFAULT, "falkana_vk_register_custom_shader_v1"));
    if (!registerShader) return false;
    std::lock_guard<std::mutex> lock(gCustomShaderSourceMutex);
    auto it = gCustomShaderSources.find(program);
    if (it == gCustomShaderSources.end()) return false;
    auto& record = it->second;
    if (record.backendShaderRegistered) return true;
    if (record.translationFailed) return false;
    if (record.vertexSpirv.empty() || record.fragmentSpirv.empty()) {
        std::string vertexError, fragmentError;
        if (!compileCapturedShaderToSpirv(FALKANA_VK_SHADER_VERTEX_V1, record.vertexSource,
                                          record.vertexSpirv, vertexError) ||
            !compileCapturedShaderToSpirv(FALKANA_VK_SHADER_FRAGMENT_V1, record.fragmentSource,
                                          record.fragmentSpirv, fragmentError)) {
            record.translationFailed = true;
            record.vertexError = vertexError;
            record.fragmentError = fragmentError;
            log::warn("FALKANA_CUSTOM_SHADER_TRANSLATION status=FAILED_LAZY cached=yes vertex_error={} fragment_error={}",
                vertexError.empty() ? "none" : vertexError,
                fragmentError.empty() ? "none" : fragmentError);
            return false;
        }
    }
    const auto id = static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(program));
    if (!registerShader(id, record.vertexSpirv.data(), record.vertexSpirv.size(),
                        record.fragmentSpirv.data(), record.fragmentSpirv.size())) return false;
    record.backendShaderRegistered = true;
    log::info("FALKANA_CUSTOM_SHADER_BACKEND status=SHADER_MODULES_REGISTERED program={} vertex_bytes={} fragment_bytes={} pipeline=LAZY_ON_FIRST_DRAW interface=SPRITE_POSITION_UV_COLOR_TEXTURE",
        id, record.vertexSpirv.size(), record.fragmentSpirv.size());
    return true;
}

class $modify(FalkanaProbeGLProgram, CCGLProgram) {
    bool initWithVertexShaderByteArray(const char* vertexSource, const char* fragmentSource) {
        const bool initialized = CCGLProgram::initWithVertexShaderByteArray(vertexSource, fragmentSource);
        if (initialized && vertexSource && fragmentSource) {
            FalkanaCapturedShaderSource record{};
            record.vertexHash = falkanaShaderSourceHash(vertexSource);
            record.fragmentHash = falkanaShaderSourceHash(fragmentSource);
            record.vertexBytes = std::strlen(vertexSource);
            record.fragmentBytes = std::strlen(fragmentSource);
            record.vertexSource.assign(vertexSource, record.vertexBytes);
            record.fragmentSource.assign(fragmentSource, record.fragmentBytes);
            if (!isVulkanSpriteProgramSupported(this)) {
                {
                    std::lock_guard<std::mutex> lock(gCustomShaderSourceMutex);
                    gCustomShaderSources[this] = record;
                }
                gCapturedCustomShaderPrograms.fetch_add(1, std::memory_order_relaxed);
                gCustomShaderSourceBytes.fetch_add(record.vertexBytes + record.fragmentBytes,
                    std::memory_order_relaxed);
                if (gVulkanCaptureEnabled.load(std::memory_order_acquire)) {
                    std::vector<std::uint8_t> vertexSpirv;
                    std::vector<std::uint8_t> fragmentSpirv;
                    std::string vertexError, fragmentError;
                    const bool vertexCompiled = compileCapturedShaderToSpirv(
                        FALKANA_VK_SHADER_VERTEX_V1, record.vertexSource, vertexSpirv, vertexError);
                    const bool fragmentCompiled = compileCapturedShaderToSpirv(
                        FALKANA_VK_SHADER_FRAGMENT_V1, record.fragmentSource, fragmentSpirv, fragmentError);
                    const bool bothCompiled = vertexCompiled && fragmentCompiled;
                    if (bothCompiled) {
                        {
                            std::lock_guard<std::mutex> lock(gCustomShaderSourceMutex);
                            auto& stored = gCustomShaderSources[this];
                            stored = record;
                            stored.vertexSpirv = std::move(vertexSpirv);
                            stored.fragmentSpirv = std::move(fragmentSpirv);
                        }
                        gCustomShaderCompileSuccesses.fetch_add(1, std::memory_order_relaxed);
                        const bool registered = registerCapturedCustomShader(this);
                        log::info("FALKANA_CUSTOM_SHADER_TRANSLATION compile=SPIRV_READY pipeline={} program_id={} vertex_error=none fragment_error=none",
                            registered ? "REGISTERED" : "PENDING_DEVICE_READY",
                            static_cast<std::uint64_t>(reinterpret_cast<std::uintptr_t>(this)));
                    } else {
                        gCustomShaderCompileFailures.fetch_add(1, std::memory_order_relaxed);
                        {
                            std::lock_guard<std::mutex> lock(gCustomShaderSourceMutex);
                            auto& stored = gCustomShaderSources[this];
                            stored = record;
                            stored.translationFailed = true;
                            stored.vertexError = vertexError;
                            stored.fragmentError = fragmentError;
                        }
                        log::warn("FALKANA_CUSTOM_SHADER_TRANSLATION compile=FAILED cached=yes vertex_spirv_bytes={} fragment_spirv_bytes={} vertex_error={} fragment_error={}",
                            vertexSpirv.size(), fragmentSpirv.size(),
                            vertexError.empty() ? "none" : vertexError,
                            fragmentError.empty() ? "none" : fragmentError);
                    }
                }
            }
        }
        return initialized;
    }

    void use() {
        if (gVulkanCaptureEnabled.load(std::memory_order_acquire) &&
            gVulkanRenderTextureDepth == 0 && !isVulkanSpriteProgramSupported(this)) {
            (void)registerCapturedCustomShader(this);
        }
        CCGLProgram::use();
    }
};

// Convert Cocos grid triangles into ordered Vulkan draw records. Each triangle
// keeps its three original vertices and is tagged as an indexed-triangle command;
// sprites and grid commands are submitted together in one render pass/present.
bool captureGridTriangles(CCTexture2D* texture, cocos2d::CCGLProgram* shaderProgram,
                           GLvoid* rawTexCoords, GLvoid* rawVertices, GLushort* indices,
                           const cocos2d::CCSize& gridSize, const char* source) {
    if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return true;
    if (!texture || !rawTexCoords || !rawVertices || !indices ||
        !std::isfinite(gridSize.width) || !std::isfinite(gridSize.height) ||
        gridSize.width < 1.f || gridSize.height < 1.f ||
        std::floor(gridSize.width) != gridSize.width ||
        std::floor(gridSize.height) != gridSize.height) {
        markVulkanCaptureFailure(source);
        return false;
    }

    const auto columns = static_cast<std::size_t>(gridSize.width);
    const auto rows = static_cast<std::size_t>(gridSize.height);
    const auto maxSize = std::numeric_limits<std::size_t>::max();
    if (columns == maxSize || rows == maxSize ||
        columns > maxSize / rows ||
        (columns + 1u) > maxSize / (rows + 1u)) {
        markVulkanCaptureFailure("grid dimensions overflow");
        return false;
    }
    const std::size_t vertexCount = (columns + 1u) * (rows + 1u);
    const std::size_t cells = columns * rows;
    if (cells > maxSize / 6u) {
        markVulkanCaptureFailure("grid index count overflow");
        return false;
    }
    const std::size_t indexCount = cells * 6u;
    if (!vertexCount || !indexCount || indexCount / 3u > kSpriteSnapshotCapacity) {
        markVulkanCaptureFailure("grid mesh exceeds bounded frame snapshot capacity");
        return false;
    }

    auto* texCoords = static_cast<const ccTex2F*>(rawTexCoords);
    auto* vertices = static_cast<const ccVertex3F*>(rawVertices);
    const auto generation = ensureVulkanTextureReady(texture);
    auto* director = CCDirector::sharedDirector();
    const auto origin = director ? director->getVisibleOrigin() : cocos2d::CCPoint{};
    const auto visible = director ? director->getVisibleSize() : cocos2d::CCSize{};
    if (!generation || !director || visible.width <= 0.f || visible.height <= 0.f) {
        markVulkanCaptureFailure("grid texture upload or Cocos visible-space unavailable");
        return false;
    }

    GLint blendSrc = GL_ONE, blendDst = GL_ZERO;
    GLint blendSrcAlpha = GL_ONE, blendDstAlpha = GL_ZERO;
    glGetIntegerv(GL_BLEND_SRC_RGB, &blendSrc);
    glGetIntegerv(GL_BLEND_DST_RGB, &blendDst);
    glGetIntegerv(GL_BLEND_SRC_ALPHA, &blendSrcAlpha);
    glGetIntegerv(GL_BLEND_DST_ALPHA, &blendDstAlpha);
    // The current Vulkan pipeline ABI carries one source/destination pair for
    // both color and alpha. Never silently flatten glBlendFuncSeparate state:
    // a grid rendered with different alpha factors would otherwise diverge.
    if (blendSrcAlpha != blendSrc || blendDstAlpha != blendDst) {
        markVulkanCaptureFailure("grid uses separate RGB/alpha blend factors unsupported by current Vulkan pipeline ABI");
        return false;
    }
    std::vector<FalkanaSpriteDrawRecord> triangles;
    try {
        triangles.reserve(indexCount / 3u);
        for (std::size_t i = 0; i < indexCount; i += 3u) {
            const auto ia = static_cast<std::size_t>(indices[i]);
            const auto ib = static_cast<std::size_t>(indices[i + 1u]);
            const auto ic = static_cast<std::size_t>(indices[i + 2u]);
            if (ia >= vertexCount || ib >= vertexCount || ic >= vertexCount) {
                markVulkanCaptureFailure("grid index references vertex outside grid allocation");
                return false;
            }
            const std::size_t ids[3] = {ia, ib, ic};
            FalkanaSpriteDrawRecord record{};
            record.texture = reinterpret_cast<std::uintptr_t>(texture);
            record.textureGeneration = generation;
            record.glTexture = texture->getName();
            record.textureWidth = texture->getPixelsWide();
            record.textureHeight = texture->getPixelsHigh();
            record.blendSrc = static_cast<std::uint32_t>(blendSrc);
            record.blendDst = static_cast<std::uint32_t>(blendDst);
            record.drawKind = 1u;
            record.shaderProgramId = vulkanCustomShaderProgramId(shaderProgram);
            record.transformValid = 1u;
            for (std::size_t v = 0; v < 3u; ++v) {
                const auto& src = vertices[ids[v]];
                const auto& uv = texCoords[ids[v]];
                auto& dst = record.vertices[v];
                if (!std::isfinite(src.x) || !std::isfinite(src.y) ||
                    !std::isfinite(uv.u) || !std::isfinite(uv.v)) {
                    markVulkanCaptureFailure("grid contains non-finite vertex or UV");
                    return false;
                }
                dst.x = 2.f * (src.x - origin.x) / visible.width - 1.f;
                dst.y = 2.f * (src.y - origin.y) / visible.height - 1.f;
                dst.z = src.z;
                dst.u = uv.u;
                dst.v = uv.v;
                dst.red = dst.green = dst.blue = dst.alpha = 255u;
            }
            record.vertices[3] = record.vertices[2]; // degenerate second strip triangle
            captureVulkanStencilState(record);
            triangles.emplace_back(record);
        }
    } catch (...) {
        markVulkanCaptureFailure("grid triangle snapshot allocation failed");
        return false;
    }

    {
        std::lock_guard<std::mutex> lock(gSpriteSnapshotMutex);
        for (const auto& record : triangles) {
            const auto sequence = gSpriteSnapshotSequence.fetch_add(1, std::memory_order_relaxed);
            gSpriteDrawSnapshots[static_cast<std::size_t>(sequence % kSpriteSnapshotCapacity)] = record;
        }
    }
    gCapturedGridTriangles.fetch_add(static_cast<std::uint64_t>(triangles.size()), std::memory_order_relaxed);
    return true;
}

// Concrete Grid3D and TiledGrid3D hooks below capture their indexed triangles.
// Do not reject the abstract base hook: doing so would invalidate a successfully
// captured subclass when Cocos dispatches through the base implementation.

class $modify(FalkanaProbeGrid3D, CCGrid3D) {
    void blit() {
        CCGrid3D::blit();
        if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return;
        gObservedGridBlits.fetch_add(1, std::memory_order_relaxed);
        if (!isVulkanSpriteProgramSupported(m_pShaderProgram) ||
            !captureGridTriangles(m_pTexture, m_pShaderProgram, m_pTexCoordinates, m_pVertices, m_pIndices,
                                  m_sGridSize, "CCGrid3D mesh capture failed")) {
            gGridCaptureFailures.fetch_add(1, std::memory_order_relaxed);
            markVulkanCaptureFailure("CCGrid3D shader or mesh state is not representable");
        }
    }
};

class $modify(FalkanaProbeTiledGrid3D, CCTiledGrid3D) {
    void blit() {
        CCTiledGrid3D::blit();
        if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return;
        gObservedGridBlits.fetch_add(1, std::memory_order_relaxed);
        if (!isVulkanSpriteProgramSupported(m_pShaderProgram) ||
            !captureGridTriangles(m_pTexture, m_pShaderProgram, m_pTexCoordinates, m_pVertices, m_pIndices,
                                  m_sGridSize, "CCTiledGrid3D mesh capture failed")) {
            gGridCaptureFailures.fetch_add(1, std::memory_order_relaxed);
            markVulkanCaptureFailure("CCTiledGrid3D shader or mesh state is not representable");
        }
    }
};

class $modify(FalkanaProbeRenderTexture, CCRenderTexture) {
    void begin() {
        const bool capture = gVulkanCaptureEnabled.load(std::memory_order_acquire);
        if (capture) {
            gObservedRenderTextureBegins.fetch_add(1, std::memory_order_relaxed);
            ++gVulkanRenderTextureDepth;
        }
        CCRenderTexture::begin();
        if (!capture) return;
        auto* outputSprite = getSprite();
        auto* outputTexture = outputSprite ? outputSprite->getTexture() : nullptr;
        const auto width = outputTexture ? outputTexture->getPixelsWide() : 0u;
        const auto height = outputTexture ? outputTexture->getPixelsHigh() : 0u;
        const auto generation = outputTexture ? findOrRegisterTextureGeneration(outputTexture) : 0u;
        auto create = reinterpret_cast<FalkanaVkCreateRenderTargetFn>(
            dlsym(RTLD_DEFAULT, "falkana_vk_create_render_target_v1"));
        if (!generation || !width || !height || !create || create(generation, width, height) != 1) {
            gFalkanaRenderTargetStack.push_back({});
            markVulkanCaptureFailure("Vulkan RenderTexture target creation failed");
            return;
        }
        {
            std::lock_guard<std::mutex> lock(gFalkanaRenderTargetMutex);
            gFalkanaRenderTargetTextures[reinterpret_cast<std::uintptr_t>(outputTexture)] = generation;
        }
        gFalkanaRenderTargetStack.push_back({generation,
            gSpriteSnapshotSequence.load(std::memory_order_acquire), width, height});
        log::info("FALKANA_VK_RENDER_TARGET status=CREATED generation={} size={}x{} source=CCRenderTexture::begin",
            generation, width, height);
    }
    void end() {
        const bool capture = gVulkanCaptureEnabled.load(std::memory_order_acquire);
        const auto scope = (!gFalkanaRenderTargetStack.empty()) ? gFalkanaRenderTargetStack.back() : FalkanaRenderTargetScope{};
        CCRenderTexture::end();
        if (!capture) return;
        gObservedRenderTextureEnds.fetch_add(1, std::memory_order_relaxed);
        if (gVulkanRenderTextureDepth > 0) --gVulkanRenderTextureDepth;
        else markVulkanCaptureFailure("CCRenderTexture end without matching begin");
        if (!gFalkanaRenderTargetStack.empty()) gFalkanaRenderTargetStack.pop_back();
        if (!scope.generation) return;
        const auto endSequence = gSpriteSnapshotSequence.load(std::memory_order_acquire);
        if (endSequence < scope.firstSequence || endSequence - scope.firstSequence > kSpriteSnapshotCapacity) {
            markVulkanCaptureFailure("RenderTexture snapshot range overflow");
            return;
        }
        std::vector<FalkanaVkSpriteV1> draws;
        try { draws.reserve(static_cast<std::size_t>(endSequence - scope.firstSequence)); }
        catch (...) { markVulkanCaptureFailure("RenderTexture Vulkan batch allocation failed"); return; }
        {
            std::lock_guard<std::mutex> lock(gSpriteSnapshotMutex);
            for (auto seq=scope.firstSequence; seq<endSequence; ++seq) {
                const auto& snap=gSpriteDrawSnapshots[static_cast<std::size_t>(seq % kSpriteSnapshotCapacity)];
                if (snap.renderTargetGeneration != scope.generation) continue;
                if (!snap.textureGeneration || !snap.transformValid ||
                    !isSupportedCocosBlendFactor(snap.blendSrc,true) ||
                    !isSupportedCocosBlendFactor(snap.blendDst,false) ||
                    (snap.colorWriteMask != 0x0fu &&
                     !(snap.colorWriteMask == 0u && snap.stencilMode == 1u))) {
                    markVulkanCaptureFailure("RenderTexture contains an unsupported Vulkan drawable");
                    draws.clear();
                    break;
                }
                FalkanaVkSpriteV1 d{};
                d.texture_generation=snap.textureGeneration; d.blend_src=snap.blendSrc;
                d.blend_dst=snap.blendDst; d.draw_kind=snap.drawKind; d.shader_program_id=snap.shaderProgramId;
                d.stencil_mode=snap.stencilMode; d.stencil_reference=snap.stencilReference;
                d.stencil_compare_mask=snap.stencilCompareMask; d.stencil_write_mask=snap.stencilWriteMask;
                d.stencil_compare_op=snap.stencilCompareOp; d.stencil_fail_op=snap.stencilFailOp;
                d.stencil_depth_fail_op=snap.stencilDepthFailOp; d.stencil_pass_op=snap.stencilPassOp;
                d.scissor_enabled=snap.scissorEnabled; d.scissor_x=snap.scissorX; d.scissor_y=snap.scissorY;
                d.scissor_width=snap.scissorWidth; d.scissor_height=snap.scissorHeight;
                for (std::size_t v=0; v<4; ++v) {
                    d.vertices[v].x=snap.vertices[v].x; d.vertices[v].y=snap.vertices[v].y;
                    d.vertices[v].u=snap.vertices[v].u; d.vertices[v].v=snap.vertices[v].v;
                    d.vertices[v].r=snap.vertices[v].red; d.vertices[v].g=snap.vertices[v].green;
                    d.vertices[v].b=snap.vertices[v].blue; d.vertices[v].a=snap.vertices[v].alpha;
                }
                draws.emplace_back(d);
            }
        }
        auto render = reinterpret_cast<FalkanaVkRenderToTargetFn>(
            dlsym(RTLD_DEFAULT, "falkana_vk_render_to_target_v1"));
        if (!render || draws.empty() || render(scope.generation, draws.data(), draws.size()) != 1) {
            markVulkanCaptureFailure("Vulkan RenderTexture draw submission failed");
            auto destroy = reinterpret_cast<FalkanaVkDestroyRenderTargetFn>(
                dlsym(RTLD_DEFAULT, "falkana_vk_destroy_render_target_v1"));
            if (destroy) destroy(scope.generation);
            std::lock_guard<std::mutex> lock(gFalkanaRenderTargetMutex);
            auto* out=getSprite();
            auto* tex=out ? out->getTexture() : nullptr;
            if (tex) gFalkanaRenderTargetTextures.erase(reinterpret_cast<std::uintptr_t>(tex));
            return;
        }
        log::info("FALKANA_VK_RENDER_TARGET status=RENDERED generation={} draws={} path=VULKAN_OFFSCREEN",
            scope.generation, draws.size());
    }
};

class $modify(FalkanaProbeSprite, CCSprite) {
    void draw() {
        const bool suppressGles = gVulkanTakeoverActive.load(std::memory_order_acquire) &&
            gVulkanHasPresentedFrame.load(std::memory_order_acquire);
        if (!suppressGles) CCSprite::draw();
        else gVulkanSuppressedGlesDraws.fetch_add(1, std::memory_order_relaxed);
        if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return;
        auto* activeProgram = getShaderProgram();
        if (!isVulkanSpriteProgramSupported(activeProgram)) {
            rejectUnsupportedSpriteShader(this, "CCSprite custom shader has no registered Vulkan pipeline");
            return;
        }

        const auto drawNumber = gObservedSpriteDraws.fetch_add(1, std::memory_order_relaxed) + 1;
        auto* texture = getTexture();
        if (!texture) {
            gObservedSpriteNullTextures.fetch_add(1, std::memory_order_relaxed);
            markVulkanCaptureFailure("CCSprite texture is null");
            return;
        }

        const auto textureName = static_cast<unsigned int>(texture->getName());
        const auto width = texture->getPixelsWide();
        const auto height = texture->getPixelsHigh();

        // Capture the sprite's live render state after the stock draw. The
        // getters are from the exact 2.2081 Geode bindings; no GL state is read
        // or modified and the original GLES submission remains authoritative.
        FalkanaSpriteDrawRecord snapshot{};
        snapshot.sprite = reinterpret_cast<std::uintptr_t>(this);
        snapshot.shaderProgramId = vulkanCustomShaderProgramId(activeProgram);
        snapshot.texture = reinterpret_cast<std::uintptr_t>(texture);
        snapshot.textureGeneration = ensureVulkanTextureReady(texture);
        snapshot.glTexture = textureName;
        snapshot.textureWidth = width;
        snapshot.textureHeight = height;
        const auto& position = getPosition();
        const auto& anchor = getAnchorPoint();
        const auto& content = getContentSize();
        const auto& color = getDisplayedColor();
        snapshot.positionX = position.x;
        snapshot.positionY = position.y;
        snapshot.scaleX = getScaleX();
        snapshot.scaleY = getScaleY();
        snapshot.rotation = getRotation();
        snapshot.anchorX = anchor.x;
        snapshot.anchorY = anchor.y;
        snapshot.contentWidth = content.width;
        snapshot.contentHeight = content.height;
        const auto& textureRect = m_obRect;
        snapshot.textureRectX = textureRect.origin.x;
        snapshot.textureRectY = textureRect.origin.y;
        snapshot.textureRectWidth = textureRect.size.width;
        snapshot.textureRectHeight = textureRect.size.height;
        const auto blend = m_sBlendFunc;
        snapshot.blendSrc = static_cast<std::uint32_t>(blend.src);
        snapshot.blendDst = static_cast<std::uint32_t>(blend.dst);

        // CCSprite::getQuad() exposes the actual four vertices submitted by
        // Cocos, including per-corner color and normalized texture coordinates.
        const auto quad = getQuad();
        auto* director = CCDirector::sharedDirector();
        const bool inVulkanRenderTarget = gVulkanRenderTextureDepth > 0;
        if (inVulkanRenderTarget && (gFalkanaRenderTargetStack.empty() || !gFalkanaRenderTargetStack.back().generation)) return;
        if (inVulkanRenderTarget) snapshot.renderTargetGeneration = gFalkanaRenderTargetStack.back().generation;
        const auto visibleOrigin = director ? director->getVisibleOrigin() : cocos2d::CCPoint{};
        const auto visibleSize = director ? director->getVisibleSize() : cocos2d::CCSize{};
        const bool canProject = director && visibleSize.width > 0.f && visibleSize.height > 0.f;
        const auto copyVertex = [&](FalkanaSpriteVertex& out, const ccV3F_C4B_T2F& in) {
            out.z = in.vertices.z;
            if (inVulkanRenderTarget || canProject) {
                const auto world = convertToWorldSpace(cocos2d::CCPoint(in.vertices.x, in.vertices.y));
                if (canProject) {
                    out.x = 2.f * (world.x - visibleOrigin.x) / visibleSize.width - 1.f;
                    out.y = 1.f - 2.f * (world.y - visibleOrigin.y) / visibleSize.height;
                    snapshot.transformValid = 1;
                } else {
                    out.x = in.vertices.x;
                    out.y = in.vertices.y;
                }
            } else if (canProject) {
                const auto world = convertToWorldSpace(cocos2d::CCPoint(in.vertices.x, in.vertices.y));
                out.x = 2.f * (world.x - visibleOrigin.x) / visibleSize.width - 1.f;
                out.y = 1.f - 2.f * (world.y - visibleOrigin.y) / visibleSize.height;
                snapshot.transformValid = 1;
            } else {
                out.x = in.vertices.x;
                out.y = in.vertices.y;
            }
            out.red = in.colors.r;
            out.green = in.colors.g;
            out.blue = in.colors.b;
            out.alpha = in.colors.a;
            out.u = in.texCoords.u;
            out.v = in.texCoords.v;
        };
        copyVertex(snapshot.vertices[0], quad.tl);
        copyVertex(snapshot.vertices[1], quad.bl);
        copyVertex(snapshot.vertices[2], quad.tr);
        copyVertex(snapshot.vertices[3], quad.br);
        snapshot.vertexZ = getVertexZ();
        snapshot.zOrder = static_cast<std::uint32_t>(getZOrder());
        snapshot.red = color.r;
        snapshot.green = color.g;
        snapshot.blue = color.b;
        snapshot.opacity = getDisplayedOpacity();
        snapshot.flipX = isFlipX() ? 1u : 0u;
        snapshot.flipY = isFlipY() ? 1u : 0u;
        captureVulkanStencilState(snapshot);
        std::uint64_t sequence = 0;
        // Sequence allocation and slot publication share one lock so concurrent
        // draw callbacks cannot publish records out of sequence or race readers.
        {
            std::lock_guard<std::mutex> lock(gSpriteSnapshotMutex);
            sequence = gSpriteSnapshotSequence.fetch_add(1, std::memory_order_relaxed);
            const auto slot = static_cast<std::size_t>(sequence % kSpriteSnapshotCapacity);
            gSpriteDrawSnapshots[slot] = snapshot;
        }
        if (snapshot.textureGeneration == 0) {
            gSpriteSnapshotsWithoutTextureGeneration.fetch_add(1, std::memory_order_relaxed);
        }
        if (sequence >= kSpriteSnapshotCapacity) {
            gSpriteSnapshotOverwrites.fetch_add(1, std::memory_order_relaxed);
        }
        if (drawNumber <= 8) {
            log::info(
                "FALKANA_SPRITE_SNAPSHOT seq={} sprite={} texture_ptr={} texture_generation={} gl_name={} tex={}x{} pos=({:.3f},{:.3f}) scale=({:.3f},{:.3f}) rotation={:.3f} anchor=({:.3f},{:.3f}) content={}x{} uv_rect=({:.3f},{:.3f},{:.3f},{:.3f}) blend=({}, {}) z={} vertex_z={:.3f} rgba={},{},{},{} flip={},{} transform_valid={}",
                sequence, reinterpret_cast<void*>(snapshot.sprite),
                reinterpret_cast<void*>(snapshot.texture), snapshot.textureGeneration, snapshot.glTexture,
                snapshot.textureWidth, snapshot.textureHeight,
                snapshot.positionX, snapshot.positionY, snapshot.scaleX, snapshot.scaleY,
                snapshot.rotation, snapshot.anchorX, snapshot.anchorY,
                snapshot.contentWidth, snapshot.contentHeight,
                snapshot.textureRectX, snapshot.textureRectY,
                snapshot.textureRectWidth, snapshot.textureRectHeight,
                snapshot.blendSrc, snapshot.blendDst, snapshot.zOrder,
                snapshot.vertexZ, snapshot.red, snapshot.green, snapshot.blue,
                snapshot.opacity, snapshot.flipX, snapshot.flipY, snapshot.transformValid
            );
        }

        if (drawNumber <= 8) {
            for (std::size_t vertexIndex = 0; vertexIndex < 4; ++vertexIndex) {
                const auto& vertex = snapshot.vertices[vertexIndex];
                log::info(
                    "FALKANA_SPRITE_VERTEX seq={} corner={} pos=({:.3f},{:.3f},{:.3f}) rgba={},{},{},{} uv=({:.6f},{:.6f})",
                    sequence, vertexIndex, vertex.x, vertex.y, vertex.z,
                    vertex.red, vertex.green, vertex.blue, vertex.alpha, vertex.u, vertex.v
                );
            }
        }

        bool firstSeen = false;
        std::size_t inventorySize = 0;
        {
            std::lock_guard<std::mutex> lock(gSpriteTextureInventoryMutex);
            firstSeen = gSpriteTextureNames.insert(textureName).second;
            inventorySize = gSpriteTextureNames.size();
        }

        if (firstSeen && inventorySize <= kMaxLoggedSpriteTextures) {
            log::info(
                "FALKANA_SPRITE_TEXTURE first_seen={} gl_name={} pixels={}x{} inventory={} capture=METADATA_ONLY pixel_readback=DISABLED",
                drawNumber, textureName, width, height, inventorySize
            );
        }
        if (drawNumber == 1 || drawNumber == 120 || drawNumber == 600 ||
            drawNumber == 1800 || drawNumber == 3600) {
            log::info(
                "FALKANA_SPRITE_INVENTORY draws={} unique_gl_textures={} null_textures={} snapshots={} snapshot_capacity={} snapshot_overwrites={} missing_texture_generation={} policy=STOCK_GLES_PRESERVED_VULKAN_DATA_CAPTURE",
                drawNumber, inventorySize, gObservedSpriteNullTextures.load(),
                gSpriteSnapshotSequence.load(), kSpriteSnapshotCapacity,
                gSpriteSnapshotOverwrites.load(), gSpriteSnapshotsWithoutTextureGeneration.load()
            );
        }
    }
};

// CCSpriteBatchNode bypasses CCSprite::draw() for its descendants and submits
// the TextureAtlas quad array in one draw. Capture those exact quads after the
// stock GLES draw so the Vulkan scene inventory does not silently omit levels'
 // most heavily batched geometry.
class $modify(FalkanaProbeBatchNode, CCSpriteBatchNode) {
    void draw() {
        const bool suppressGles = gVulkanTakeoverActive.load(std::memory_order_acquire) &&
            gVulkanHasPresentedFrame.load(std::memory_order_acquire);
        if (!suppressGles) CCSpriteBatchNode::draw();
        else gVulkanSuppressedGlesDraws.fetch_add(1, std::memory_order_relaxed);
        if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return;
        rejectUnsupportedSpriteShader(this, "CCSpriteBatchNode custom shader is not mapped to Vulkan pipeline");
        if (!isVulkanSpriteShaderSupported(this)) return;

        const auto batchNumber = gObservedBatchDraws.fetch_add(1, std::memory_order_relaxed) + 1;
        auto* atlas = getTextureAtlas();
        auto* texture = getTexture();
        if (!atlas || !texture) {
            markVulkanCaptureFailure("CCSpriteBatchNode atlas or texture is null");
            return;
        }

        const auto totalQuads = atlas->getTotalQuads();
        const auto* quads = atlas->getQuads();
        if (!quads || totalQuads == 0) return;

        const auto textureName = static_cast<unsigned int>(texture->getName());
        const auto width = texture->getPixelsWide();
        const auto height = texture->getPixelsHigh();
        const auto generation = ensureVulkanTextureReady(texture);
        const auto blend = getBlendFunc();
        auto* director = CCDirector::sharedDirector();
        const auto visibleOrigin = director ? director->getVisibleOrigin() : cocos2d::CCPoint{};
        const auto visibleSize = director ? director->getVisibleSize() : cocos2d::CCSize{};
        const bool canProject = director && visibleSize.width > 0.f && visibleSize.height > 0.f;
        auto* descendants = getDescendants();

        for (unsigned int index = 0; index < totalQuads; ++index) {
            const auto& quad = quads[index];
            FalkanaSpriteDrawRecord snapshot{};
            if (gVulkanRenderTextureDepth > 0 && !gFalkanaRenderTargetStack.empty()) snapshot.renderTargetGeneration = gFalkanaRenderTargetStack.back().generation;
            snapshot.sprite = descendants && index < descendants->count()
                ? reinterpret_cast<std::uintptr_t>(descendants->objectAtIndex(index))
                : reinterpret_cast<std::uintptr_t>(this);
            snapshot.texture = reinterpret_cast<std::uintptr_t>(texture);
            snapshot.textureGeneration = generation;
            snapshot.glTexture = textureName;
            snapshot.textureWidth = width;
            snapshot.textureHeight = height;
            snapshot.blendSrc = static_cast<std::uint32_t>(blend.src);
            snapshot.blendDst = static_cast<std::uint32_t>(blend.dst);
            snapshot.zOrder = index;

            const auto copyVertex = [&](FalkanaSpriteVertex& out, const ccVertex3F& position,
                                        const ccColor4B& color, const ccTex2F& uv) {
                out.z = position.z;
                if (canProject) {
                    const auto world = convertToWorldSpace(cocos2d::CCPoint(position.x, position.y));
                    out.x = 2.f * (world.x - visibleOrigin.x) / visibleSize.width - 1.f;
                    out.y = 1.f - 2.f * (world.y - visibleOrigin.y) / visibleSize.height;
                    snapshot.transformValid = 1;
                } else {
                    out.x = position.x;
                    out.y = position.y;
                }
                out.red = color.r;
                out.green = color.g;
                out.blue = color.b;
                out.alpha = color.a;
                out.u = uv.u;
                out.v = uv.v;
            };
            copyVertex(snapshot.vertices[0], quad.tl.vertices, quad.tl.colors, quad.tl.texCoords);
            copyVertex(snapshot.vertices[1], quad.bl.vertices, quad.bl.colors, quad.bl.texCoords);
            copyVertex(snapshot.vertices[2], quad.tr.vertices, quad.tr.colors, quad.tr.texCoords);
            copyVertex(snapshot.vertices[3], quad.br.vertices, quad.br.colors, quad.br.texCoords);
            snapshot.vertexZ = quad.tl.vertices.z;
            snapshot.red = quad.tl.colors.r;
            snapshot.green = quad.tl.colors.g;
            snapshot.blue = quad.tl.colors.b;
            snapshot.opacity = quad.tl.colors.a;
            captureVulkanStencilState(snapshot);

            std::uint64_t sequence = 0;
            {
                std::lock_guard<std::mutex> lock(gSpriteSnapshotMutex);
                sequence = gSpriteSnapshotSequence.fetch_add(1, std::memory_order_relaxed);
                const auto slot = static_cast<std::size_t>(sequence % kSpriteSnapshotCapacity);
                gSpriteDrawSnapshots[slot] = snapshot;
            }
            if (generation == 0)
                gSpriteSnapshotsWithoutTextureGeneration.fetch_add(1, std::memory_order_relaxed);
            if (sequence >= kSpriteSnapshotCapacity)
                gSpriteSnapshotOverwrites.fetch_add(1, std::memory_order_relaxed);
            gObservedBatchQuads.fetch_add(1, std::memory_order_relaxed);
        }

        if (batchNumber <= 8 || batchNumber % 120 == 0) {
            log::info("FALKANA_BATCH_SNAPSHOT batch={} quads={} texture_generation={} texture={}x{} blend=({}, {}) policy=STOCK_GLES_PRESERVED",
                batchNumber, totalQuads, generation, width, height,
                static_cast<std::uint32_t>(blend.src), static_cast<std::uint32_t>(blend.dst));
        }
    }
};

// Particle systems render their own quad arrays and do not pass through
// CCSprite::draw() or CCSpriteBatchNode. Capture the active particle quads after
// the original draw while preserving Cocos as the live renderer.
class $modify(FalkanaProbeParticleQuad, CCParticleSystemQuad) {
    void draw() {
        const bool suppressGles = gVulkanTakeoverActive.load(std::memory_order_acquire) &&
            gVulkanHasPresentedFrame.load(std::memory_order_acquire);
        if (!suppressGles) CCParticleSystemQuad::draw();
        else gVulkanSuppressedGlesDraws.fetch_add(1, std::memory_order_relaxed);
        if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return;
        rejectUnsupportedSpriteShader(this, "CCParticleSystemQuad custom shader is not mapped to Vulkan pipeline");
        if (!isVulkanSpriteShaderSupported(this)) return;

        const auto drawNumber = gObservedParticleDraws.fetch_add(1, std::memory_order_relaxed) + 1;
        auto* texture = getTexture();
        if (!texture) {
            markVulkanCaptureFailure("CCParticleSystemQuad texture is null");
            return;
        }
        if (!m_pQuads) return;

        const auto particleCount = getParticleCount();
        if (particleCount == 0) return;
        if (particleCount > m_uAllocatedParticles) {
            log::warn("FALKANA_PARTICLE_SNAPSHOT status=SKIPPED reason=COUNT_EXCEEDS_ALLOCATION active={} allocated={}",
                particleCount, m_uAllocatedParticles);
            return;
        }

        const auto textureName = static_cast<unsigned int>(texture->getName());
        const auto width = texture->getPixelsWide();
        const auto height = texture->getPixelsHigh();
        const auto generation = ensureVulkanTextureReady(texture);
        const auto blend = getBlendFunc();
        auto* director = CCDirector::sharedDirector();
        const auto visibleOrigin = director ? director->getVisibleOrigin() : cocos2d::CCPoint{};
        const auto visibleSize = director ? director->getVisibleSize() : cocos2d::CCSize{};
        const bool canProject = director && visibleSize.width > 0.f && visibleSize.height > 0.f;

        for (unsigned int index = 0; index < particleCount; ++index) {
            const auto& quad = m_pQuads[index];
            FalkanaSpriteDrawRecord snapshot{};
            if (gVulkanRenderTextureDepth > 0 && !gFalkanaRenderTargetStack.empty()) snapshot.renderTargetGeneration = gFalkanaRenderTargetStack.back().generation;
            snapshot.sprite = reinterpret_cast<std::uintptr_t>(this);
            snapshot.shaderProgramId = vulkanCustomShaderProgramId(getShaderProgram());
            snapshot.texture = reinterpret_cast<std::uintptr_t>(texture);
            snapshot.textureGeneration = generation;
            snapshot.glTexture = textureName;
            snapshot.textureWidth = width;
            snapshot.textureHeight = height;
            snapshot.blendSrc = static_cast<std::uint32_t>(blend.src);
            snapshot.blendDst = static_cast<std::uint32_t>(blend.dst);
            snapshot.zOrder = index;

            const auto copyVertex = [&](FalkanaSpriteVertex& out, const ccVertex3F& position,
                                        const ccColor4B& color, const ccTex2F& uv) {
                out.z = position.z;
                if (canProject) {
                    const auto world = convertToWorldSpace(cocos2d::CCPoint(position.x, position.y));
                    out.x = 2.f * (world.x - visibleOrigin.x) / visibleSize.width - 1.f;
                    out.y = 1.f - 2.f * (world.y - visibleOrigin.y) / visibleSize.height;
                    snapshot.transformValid = 1;
                } else {
                    out.x = position.x;
                    out.y = position.y;
                }
                out.red = color.r;
                out.green = color.g;
                out.blue = color.b;
                out.alpha = color.a;
                out.u = uv.u;
                out.v = uv.v;
            };
            copyVertex(snapshot.vertices[0], quad.tl.vertices, quad.tl.colors, quad.tl.texCoords);
            copyVertex(snapshot.vertices[1], quad.bl.vertices, quad.bl.colors, quad.bl.texCoords);
            copyVertex(snapshot.vertices[2], quad.tr.vertices, quad.tr.colors, quad.tr.texCoords);
            copyVertex(snapshot.vertices[3], quad.br.vertices, quad.br.colors, quad.br.texCoords);
            snapshot.vertexZ = quad.tl.vertices.z;
            snapshot.red = quad.tl.colors.r;
            snapshot.green = quad.tl.colors.g;
            snapshot.blue = quad.tl.colors.b;
            snapshot.opacity = quad.tl.colors.a;
            captureVulkanStencilState(snapshot);

            std::uint64_t sequence = 0;
            {
                std::lock_guard<std::mutex> lock(gSpriteSnapshotMutex);
                sequence = gSpriteSnapshotSequence.fetch_add(1, std::memory_order_relaxed);
                const auto slot = static_cast<std::size_t>(sequence % kSpriteSnapshotCapacity);
                gSpriteDrawSnapshots[slot] = snapshot;
            }
            if (generation == 0)
                gSpriteSnapshotsWithoutTextureGeneration.fetch_add(1, std::memory_order_relaxed);
            if (sequence >= kSpriteSnapshotCapacity)
                gSpriteSnapshotOverwrites.fetch_add(1, std::memory_order_relaxed);
            gObservedParticleQuads.fetch_add(1, std::memory_order_relaxed);
        }

        if (drawNumber <= 8 || drawNumber % 120 == 0) {
            log::info("FALKANA_PARTICLE_SNAPSHOT draw={} active_quads={} texture_generation={} texture={}x{} blend=({}, {}) policy=STOCK_GLES_PRESERVED",
                drawNumber, particleCount, generation, width, height,
                static_cast<std::uint32_t>(blend.src), static_cast<std::uint32_t>(blend.dst));
        }
    }
};

// Batched particle systems render from CCParticleBatchNode's own texture atlas,
// so their quads need a separate hook from individual particle systems.
class $modify(FalkanaProbeParticleBatchNode, CCParticleBatchNode) {
    void draw() {
        const bool suppressGles = gVulkanTakeoverActive.load(std::memory_order_acquire) &&
            gVulkanHasPresentedFrame.load(std::memory_order_acquire);
        if (!suppressGles) CCParticleBatchNode::draw();
        else gVulkanSuppressedGlesDraws.fetch_add(1, std::memory_order_relaxed);
        if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return;
        rejectUnsupportedSpriteShader(this, "CCParticleBatchNode custom shader is not mapped to Vulkan pipeline");
        if (!isVulkanSpriteShaderSupported(this)) return;

        const auto drawNumber = gObservedParticleBatchDraws.fetch_add(1, std::memory_order_relaxed) + 1;
        auto* atlas = getTextureAtlas();
        auto* texture = getTexture();
        if (!atlas || !texture) {
            markVulkanCaptureFailure("CCParticleBatchNode atlas or texture is null");
            return;
        }

        const auto totalQuads = atlas->getTotalQuads();
        const auto* quads = atlas->getQuads();
        if (!quads || totalQuads == 0) return;

        const auto textureName = static_cast<unsigned int>(texture->getName());
        const auto width = texture->getPixelsWide();
        const auto height = texture->getPixelsHigh();
        const auto generation = ensureVulkanTextureReady(texture);
        const auto blend = getBlendFunc();
        auto* director = CCDirector::sharedDirector();
        const auto visibleOrigin = director ? director->getVisibleOrigin() : cocos2d::CCPoint{};
        const auto visibleSize = director ? director->getVisibleSize() : cocos2d::CCSize{};
        const bool canProject = director && visibleSize.width > 0.f && visibleSize.height > 0.f;

        for (unsigned int index = 0; index < totalQuads; ++index) {
            const auto& quad = quads[index];
            FalkanaSpriteDrawRecord snapshot{};
            if (gVulkanRenderTextureDepth > 0 && !gFalkanaRenderTargetStack.empty()) snapshot.renderTargetGeneration = gFalkanaRenderTargetStack.back().generation;
            snapshot.sprite = reinterpret_cast<std::uintptr_t>(this);
            snapshot.shaderProgramId = vulkanCustomShaderProgramId(getShaderProgram());
            snapshot.texture = reinterpret_cast<std::uintptr_t>(texture);
            snapshot.textureGeneration = generation;
            snapshot.glTexture = textureName;
            snapshot.textureWidth = width;
            snapshot.textureHeight = height;
            snapshot.blendSrc = static_cast<std::uint32_t>(blend.src);
            snapshot.blendDst = static_cast<std::uint32_t>(blend.dst);
            snapshot.zOrder = index;

            const auto copyVertex = [&](FalkanaSpriteVertex& out, const ccVertex3F& position,
                                        const ccColor4B& color, const ccTex2F& uv) {
                out.z = position.z;
                if (canProject) {
                    const auto world = convertToWorldSpace(cocos2d::CCPoint(position.x, position.y));
                    out.x = 2.f * (world.x - visibleOrigin.x) / visibleSize.width - 1.f;
                    out.y = 1.f - 2.f * (world.y - visibleOrigin.y) / visibleSize.height;
                    snapshot.transformValid = 1;
                } else {
                    out.x = position.x;
                    out.y = position.y;
                }
                out.red = color.r;
                out.green = color.g;
                out.blue = color.b;
                out.alpha = color.a;
                out.u = uv.u;
                out.v = uv.v;
            };
            copyVertex(snapshot.vertices[0], quad.tl.vertices, quad.tl.colors, quad.tl.texCoords);
            copyVertex(snapshot.vertices[1], quad.bl.vertices, quad.bl.colors, quad.bl.texCoords);
            copyVertex(snapshot.vertices[2], quad.tr.vertices, quad.tr.colors, quad.tr.texCoords);
            copyVertex(snapshot.vertices[3], quad.br.vertices, quad.br.colors, quad.br.texCoords);
            snapshot.vertexZ = quad.tl.vertices.z;
            snapshot.red = quad.tl.colors.r;
            snapshot.green = quad.tl.colors.g;
            snapshot.blue = quad.tl.colors.b;
            snapshot.opacity = quad.tl.colors.a;
            captureVulkanStencilState(snapshot);

            std::uint64_t sequence = 0;
            {
                std::lock_guard<std::mutex> lock(gSpriteSnapshotMutex);
                sequence = gSpriteSnapshotSequence.fetch_add(1, std::memory_order_relaxed);
                const auto slot = static_cast<std::size_t>(sequence % kSpriteSnapshotCapacity);
                gSpriteDrawSnapshots[slot] = snapshot;
            }
            if (generation == 0)
                gSpriteSnapshotsWithoutTextureGeneration.fetch_add(1, std::memory_order_relaxed);
            if (sequence >= kSpriteSnapshotCapacity)
                gSpriteSnapshotOverwrites.fetch_add(1, std::memory_order_relaxed);
            gObservedParticleBatchQuads.fetch_add(1, std::memory_order_relaxed);
        }

        if (drawNumber <= 8 || drawNumber % 120 == 0) {
            log::info("FALKANA_PARTICLE_BATCH_SNAPSHOT draw={} quads={} texture_generation={} texture={}x{} blend=({}, {}) policy=STOCK_GLES_PRESERVED",
                drawNumber, totalQuads, generation, width, height,
                static_cast<std::uint32_t>(blend.src), static_cast<std::uint32_t>(blend.dst));
        }
    }
};

// CCDrawNode stores already-expanded triangle geometry in a CPU buffer. Turn
// each triangle into a degenerate quad for the shared Vulkan sprite pipeline,
// sampling the reserved 1x1 white texture.
class $modify(FalkanaProbeDrawNode, CCDrawNode) {
    void draw() {
        const bool suppressGles = gVulkanTakeoverActive.load(std::memory_order_acquire) &&
            gVulkanHasPresentedFrame.load(std::memory_order_acquire);
        if (!suppressGles) CCDrawNode::draw();
        else gVulkanSuppressedGlesDraws.fetch_add(1, std::memory_order_relaxed);
        if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return;
        if (!m_pBuffer || m_nBufferCount < 3) return;

        auto* director = CCDirector::sharedDirector();
        const auto visibleOrigin = director ? director->getVisibleOrigin() : cocos2d::CCPoint{};
        const auto visibleSize = director ? director->getVisibleSize() : cocos2d::CCSize{};
        const bool canProject = director && visibleSize.width > 0.f && visibleSize.height > 0.f;
        const auto blend = getBlendFunc();
        const auto triangleCount = static_cast<unsigned int>(m_nBufferCount) / 3u;

        for (unsigned int triangle = 0; triangle < triangleCount; ++triangle) {
            FalkanaSpriteDrawRecord snapshot{};
            if (gVulkanRenderTextureDepth > 0 && !gFalkanaRenderTargetStack.empty()) snapshot.renderTargetGeneration = gFalkanaRenderTargetStack.back().generation;
            snapshot.sprite = reinterpret_cast<std::uintptr_t>(this);
            snapshot.shaderProgramId = vulkanCustomShaderProgramId(getShaderProgram());
            snapshot.textureGeneration = FALKANA_VK_SOLID_WHITE_TEXTURE_GENERATION_V1;
            snapshot.textureWidth = 1;
            snapshot.textureHeight = 1;
            snapshot.blendSrc = static_cast<std::uint32_t>(blend.src);
            snapshot.blendDst = static_cast<std::uint32_t>(blend.dst);
            snapshot.zOrder = triangle;

            const auto copyVertex = [&](FalkanaSpriteVertex& out, const ccV2F_C4B_T2F& source) {
                if (canProject) {
                    const auto world = convertToWorldSpace(cocos2d::CCPoint(
                        source.vertices.x, source.vertices.y));
                    out.x = 2.f * (world.x - visibleOrigin.x) / visibleSize.width - 1.f;
                    out.y = 1.f - 2.f * (world.y - visibleOrigin.y) / visibleSize.height;
                    snapshot.transformValid = 1;
                } else {
                    out.x = source.vertices.x;
                    out.y = source.vertices.y;
                }
                out.z = 0.f;
                out.red = source.colors.r;
                out.green = source.colors.g;
                out.blue = source.colors.b;
                out.alpha = source.colors.a;
                out.u = 0.5f;
                out.v = 0.5f;
            };

            const auto base = triangle * 3u;
            copyVertex(snapshot.vertices[0], m_pBuffer[base]);
            copyVertex(snapshot.vertices[1], m_pBuffer[base + 1u]);
            copyVertex(snapshot.vertices[2], m_pBuffer[base + 2u]);
            snapshot.vertices[3] = snapshot.vertices[2];
            snapshot.vertexZ = 0.f;
            captureVulkanStencilState(snapshot);

            std::uint64_t sequence = 0;
            {
                std::lock_guard<std::mutex> lock(gSpriteSnapshotMutex);
                sequence = gSpriteSnapshotSequence.fetch_add(1, std::memory_order_relaxed);
                const auto slot = static_cast<std::size_t>(sequence % kSpriteSnapshotCapacity);
                gSpriteDrawSnapshots[slot] = snapshot;
            }
            if (sequence >= kSpriteSnapshotCapacity)
                gSpriteSnapshotOverwrites.fetch_add(1, std::memory_order_relaxed);
            gObservedDrawNodeTriangles.fetch_add(1, std::memory_order_relaxed);
        }
    }
};

// CCLayerColor and CCLayerGradient submit a four-vertex color quad without
// a texture. Preserve their per-corner colors through the reserved white texel.
class $modify(FalkanaProbeLayerColor, CCLayerColor) {
    void draw() {
        const bool suppressGles = gVulkanTakeoverActive.load(std::memory_order_acquire) &&
            gVulkanHasPresentedFrame.load(std::memory_order_acquire);
        if (!suppressGles) CCLayerColor::draw();
        else gVulkanSuppressedGlesDraws.fetch_add(1, std::memory_order_relaxed);
        if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return;
        auto* director = CCDirector::sharedDirector();
        const auto visibleOrigin = director ? director->getVisibleOrigin() : cocos2d::CCPoint{};
        const auto visibleSize = director ? director->getVisibleSize() : cocos2d::CCSize{};
        const bool canProject = director && visibleSize.width > 0.f && visibleSize.height > 0.f;
        const auto blend = getBlendFunc();

        FalkanaSpriteDrawRecord snapshot{};
        if (gVulkanRenderTextureDepth > 0 && !gFalkanaRenderTargetStack.empty()) snapshot.renderTargetGeneration = gFalkanaRenderTargetStack.back().generation;
        snapshot.sprite = reinterpret_cast<std::uintptr_t>(this);
        snapshot.textureGeneration = FALKANA_VK_SOLID_WHITE_TEXTURE_GENERATION_V1;
        snapshot.textureWidth = 1;
        snapshot.textureHeight = 1;
        snapshot.blendSrc = static_cast<std::uint32_t>(blend.src);
        snapshot.blendDst = static_cast<std::uint32_t>(blend.dst);

        const auto toByte = [](float value) {
            return static_cast<std::uint8_t>(std::clamp(value * 255.f, 0.f, 255.f));
        };
        for (std::size_t i = 0; i < 4; ++i) {
            const auto& position = m_pSquareVertices[i];
            const auto& color = m_pSquareColors[i];
            auto& out = snapshot.vertices[i];
            if (canProject) {
                const auto world = convertToWorldSpace(cocos2d::CCPoint(position.x, position.y));
                out.x = 2.f * (world.x - visibleOrigin.x) / visibleSize.width - 1.f;
                out.y = 1.f - 2.f * (world.y - visibleOrigin.y) / visibleSize.height;
                snapshot.transformValid = 1;
            } else {
                out.x = position.x;
                out.y = position.y;
            }
            out.z = 0.f;
            out.red = toByte(color.r);
            out.green = toByte(color.g);
            out.blue = toByte(color.b);
            out.alpha = toByte(color.a);
            out.u = 0.5f;
            out.v = 0.5f;
        }
        snapshot.vertexZ = 0.f;
        snapshot.red = snapshot.vertices[0].red;
        snapshot.green = snapshot.vertices[0].green;
        snapshot.blue = snapshot.vertices[0].blue;
        snapshot.opacity = snapshot.vertices[0].alpha;
        captureVulkanStencilState(snapshot);

        std::uint64_t sequence = 0;
        {
            std::lock_guard<std::mutex> lock(gSpriteSnapshotMutex);
            sequence = gSpriteSnapshotSequence.fetch_add(1, std::memory_order_relaxed);
            const auto slot = static_cast<std::size_t>(sequence % kSpriteSnapshotCapacity);
            gSpriteDrawSnapshots[slot] = snapshot;
        }
        if (sequence >= kSpriteSnapshotCapacity)
            gSpriteSnapshotOverwrites.fetch_add(1, std::memory_order_relaxed);
        gObservedLayerColorDraws.fetch_add(1, std::memory_order_relaxed);
    }
};

// ProgressTimer can draw either a radial fan or a bar strip. Triangulating
// the generated vertex fan covers both forms while retaining the sprite atlas.
class $modify(FalkanaProbeProgressTimer, CCProgressTimer) {
    void draw() {
        const bool suppressGles = gVulkanTakeoverActive.load(std::memory_order_acquire) &&
            gVulkanHasPresentedFrame.load(std::memory_order_acquire);
        if (!suppressGles) CCProgressTimer::draw();
        else gVulkanSuppressedGlesDraws.fetch_add(1, std::memory_order_relaxed);
        if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return;
        rejectUnsupportedSpriteShader(this, "CCProgressTimer custom shader is not mapped to Vulkan pipeline");
        if (!isVulkanSpriteShaderSupported(this)) return;
        if (!m_pSprite || !m_pVertexData || m_nVertexDataCount < 3) return;
        auto* texture = m_pSprite->getTexture();
        if (!texture) {
            markVulkanCaptureFailure("CCProgressTimer texture is null");
            return;
        }

        auto* director = CCDirector::sharedDirector();
        const auto visibleOrigin = director ? director->getVisibleOrigin() : cocos2d::CCPoint{};
        const auto visibleSize = director ? director->getVisibleSize() : cocos2d::CCSize{};
        const bool canProject = director && visibleSize.width > 0.f && visibleSize.height > 0.f;
        const auto blend = m_pSprite->getBlendFunc();
        const auto textureGeneration = ensureVulkanTextureReady(texture);
        const auto triangleCount = static_cast<unsigned int>(m_nVertexDataCount - 2);

        for (unsigned int triangle = 0; triangle < triangleCount; ++triangle) {
            FalkanaSpriteDrawRecord snapshot{};
            if (gVulkanRenderTextureDepth > 0 && !gFalkanaRenderTargetStack.empty()) snapshot.renderTargetGeneration = gFalkanaRenderTargetStack.back().generation;
            snapshot.sprite = reinterpret_cast<std::uintptr_t>(this);
            snapshot.shaderProgramId = vulkanCustomShaderProgramId(getShaderProgram());
            snapshot.texture = reinterpret_cast<std::uintptr_t>(texture);
            snapshot.textureGeneration = textureGeneration;
            snapshot.glTexture = static_cast<unsigned int>(texture->getName());
            snapshot.textureWidth = texture->getPixelsWide();
            snapshot.textureHeight = texture->getPixelsHigh();
            snapshot.blendSrc = static_cast<std::uint32_t>(blend.src);
            snapshot.blendDst = static_cast<std::uint32_t>(blend.dst);
            snapshot.zOrder = triangle;

            const auto copyVertex = [&](FalkanaSpriteVertex& out, const ccV2F_C4B_T2F& source) {
                if (canProject) {
                    const auto world = convertToWorldSpace(cocos2d::CCPoint(
                        source.vertices.x, source.vertices.y));
                    out.x = 2.f * (world.x - visibleOrigin.x) / visibleSize.width - 1.f;
                    out.y = 1.f - 2.f * (world.y - visibleOrigin.y) / visibleSize.height;
                    snapshot.transformValid = 1;
                } else {
                    out.x = source.vertices.x;
                    out.y = source.vertices.y;
                }
                out.z = 0.f;
                out.red = source.colors.r;
                out.green = source.colors.g;
                out.blue = source.colors.b;
                out.alpha = source.colors.a;
                out.u = source.texCoords.u;
                out.v = source.texCoords.v;
            };

            copyVertex(snapshot.vertices[0], m_pVertexData[0]);
            copyVertex(snapshot.vertices[1], m_pVertexData[triangle + 1u]);
            copyVertex(snapshot.vertices[2], m_pVertexData[triangle + 2u]);
            snapshot.vertices[3] = snapshot.vertices[2];
            snapshot.vertexZ = 0.f;
            captureVulkanStencilState(snapshot);

            std::uint64_t sequence = 0;
            {
                std::lock_guard<std::mutex> lock(gSpriteSnapshotMutex);
                sequence = gSpriteSnapshotSequence.fetch_add(1, std::memory_order_relaxed);
                const auto slot = static_cast<std::size_t>(sequence % kSpriteSnapshotCapacity);
                gSpriteDrawSnapshots[slot] = snapshot;
            }
            if (!snapshot.textureGeneration)
                gSpriteSnapshotsWithoutTextureGeneration.fetch_add(1, std::memory_order_relaxed);
            if (sequence >= kSpriteSnapshotCapacity)
                gSpriteSnapshotOverwrites.fetch_add(1, std::memory_order_relaxed);
            gObservedProgressTimerTriangles.fetch_add(1, std::memory_order_relaxed);
        }
    }
};

// MotionStreak submits two vertices per point as one triangle strip. Capture
// each adjacent segment as a quad with its own color and texture coordinates.
class $modify(FalkanaProbeMotionStreak, CCMotionStreak) {
    void draw() {
        const bool suppressGles = gVulkanTakeoverActive.load(std::memory_order_acquire) &&
            gVulkanHasPresentedFrame.load(std::memory_order_acquire);
        if (!suppressGles) CCMotionStreak::draw();
        else gVulkanSuppressedGlesDraws.fetch_add(1, std::memory_order_relaxed);
        if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return;
        rejectUnsupportedSpriteShader(this, "CCMotionStreak custom shader is not mapped to Vulkan pipeline");
        if (!isVulkanSpriteShaderSupported(this)) return;
        if (!m_pTexture || !m_pVertices || !m_pColorPointer || !m_pTexCoords || m_uNuPoints < 2) return;

        auto* texture = m_pTexture;
        if (!texture) {
            markVulkanCaptureFailure("CCMotionStreak texture is null");
            return;
        }
        auto* director = CCDirector::sharedDirector();
        const auto visibleOrigin = director ? director->getVisibleOrigin() : cocos2d::CCPoint{};
        const auto visibleSize = director ? director->getVisibleSize() : cocos2d::CCSize{};
        const bool canProject = director && visibleSize.width > 0.f && visibleSize.height > 0.f;
        const auto blend = m_tBlendFunc;
        const auto generation = ensureVulkanTextureReady(texture);

        for (unsigned int segment = 0; segment + 1u < m_uNuPoints; ++segment) {
            FalkanaSpriteDrawRecord snapshot{};
            if (gVulkanRenderTextureDepth > 0 && !gFalkanaRenderTargetStack.empty()) snapshot.renderTargetGeneration = gFalkanaRenderTargetStack.back().generation;
            snapshot.sprite = reinterpret_cast<std::uintptr_t>(this);
            snapshot.shaderProgramId = vulkanCustomShaderProgramId(getShaderProgram());
            snapshot.texture = reinterpret_cast<std::uintptr_t>(texture);
            snapshot.textureGeneration = generation;
            snapshot.glTexture = static_cast<unsigned int>(texture->getName());
            snapshot.textureWidth = texture->getPixelsWide();
            snapshot.textureHeight = texture->getPixelsHigh();
            snapshot.blendSrc = static_cast<std::uint32_t>(blend.src);
            snapshot.blendDst = static_cast<std::uint32_t>(blend.dst);
            snapshot.zOrder = segment;

            const auto copyVertex = [&](FalkanaSpriteVertex& out, unsigned int index) {
                const auto& position = m_pVertices[index];
                const auto* color = m_pColorPointer + static_cast<std::size_t>(index) * 4u;
                const auto& uv = m_pTexCoords[index];
                if (canProject) {
                    const auto world = convertToWorldSpace(cocos2d::CCPoint(position.x, position.y));
                    out.x = 2.f * (world.x - visibleOrigin.x) / visibleSize.width - 1.f;
                    out.y = 1.f - 2.f * (world.y - visibleOrigin.y) / visibleSize.height;
                    snapshot.transformValid = 1;
                } else {
                    out.x = position.x;
                    out.y = position.y;
                }
                out.z = 0.f;
                out.red = color[0];
                out.green = color[1];
                out.blue = color[2];
                out.alpha = color[3];
                out.u = uv.u;
                out.v = uv.v;
            };

            const unsigned int base = segment * 2u;
            copyVertex(snapshot.vertices[0], base);
            copyVertex(snapshot.vertices[1], base + 1u);
            copyVertex(snapshot.vertices[2], base + 2u);
            copyVertex(snapshot.vertices[3], base + 3u);
            snapshot.vertexZ = 0.f;
            captureVulkanStencilState(snapshot);

            std::uint64_t sequence = 0;
            {
                std::lock_guard<std::mutex> lock(gSpriteSnapshotMutex);
                sequence = gSpriteSnapshotSequence.fetch_add(1, std::memory_order_relaxed);
                const auto slot = static_cast<std::size_t>(sequence % kSpriteSnapshotCapacity);
                gSpriteDrawSnapshots[slot] = snapshot;
            }
            if (!generation)
                gSpriteSnapshotsWithoutTextureGeneration.fetch_add(1, std::memory_order_relaxed);
            if (sequence >= kSpriteSnapshotCapacity)
                gSpriteSnapshotOverwrites.fetch_add(1, std::memory_order_relaxed);
            gObservedMotionStreakSegments.fetch_add(1, std::memory_order_relaxed);
        }
    }
};

// Observe the raw-data upload entry point. The hook deliberately forwards the original pointer unchanged.
// original pointer unchanged and does not retain/copy it yet: Cocos upload
// formats include packed and compressed paths whose byte layout must be
// classified before any safe bounded copy can be made.
namespace {
std::atomic<std::uint64_t> gTextureInitWithDataCalls{0};
std::atomic<std::uint64_t> gTextureInitWithDataSuccess{0};
std::atomic<std::uint64_t> gTextureInitWithDataFailures{0};
std::mutex gTextureUploadInventoryMutex;
std::unordered_set<unsigned int> gInitializedTextureNames;
constexpr std::size_t kMaxLoggedTextureUploads = 48;

std::size_t captureSourceBytesPerPixel(CCTexture2DPixelFormat format) {
    switch (format) {
        case kCCTexture2DPixelFormat_RGBA8888: return 4;
        case kCCTexture2DPixelFormat_RGB888: return 3;
        case kCCTexture2DPixelFormat_RGB565:
        case kCCTexture2DPixelFormat_AI88:
        case kCCTexture2DPixelFormat_RGBA4444:
        case kCCTexture2DPixelFormat_RGB5A1: return 2;
        case kCCTexture2DPixelFormat_A8:
        case kCCTexture2DPixelFormat_I8: return 1;
        default: return 0; // PVRTC/compressed layouts are not decoded here.
    }
}

bool convertTextureDataToRgba8(const void* data, CCTexture2DPixelFormat format,
                               unsigned int pixelsWide, unsigned int pixelsHigh,
                               unsigned int unpackAlignment,
                               std::vector<std::uint8_t>& output) {
    if (!data || !pixelsWide || !pixelsHigh) return false;
    const auto sourceBpp = captureSourceBytesPerPixel(format);
    if (!sourceBpp) return false;
    const auto width = static_cast<std::size_t>(pixelsWide);
    const auto height = static_cast<std::size_t>(pixelsHigh);
    if (width > std::numeric_limits<std::size_t>::max() / sourceBpp ||
        width > std::numeric_limits<std::size_t>::max() / 4u / height) return false;
    const auto rawSourceRowBytes = width * sourceBpp;
    // Match the exact GLES unpack alignment used by the retail texture upload.
    // GLES permits 1, 2, 4, or 8; reject anything else rather than guessing.
    if (unpackAlignment != 1u && unpackAlignment != 2u &&
        unpackAlignment != 4u && unpackAlignment != 8u) return false;
    const auto alignment = static_cast<std::size_t>(unpackAlignment);
    if (rawSourceRowBytes > std::numeric_limits<std::size_t>::max() - (alignment - 1u))
        return false;
    const auto sourceRowBytes = ((rawSourceRowBytes + alignment - 1u) / alignment) * alignment;
    const auto outputBytes = width * height * 4u;
    if (outputBytes > kTextureCaptureMaxSingleBytes) return false;
    {
        std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
        if (outputBytes > kTextureCaptureBudgetBytes - gCapturedRgba8Bytes) return false;
    }

    try {
        output.resize(outputBytes);
    } catch (...) {
        output.clear();
        return false;
    }
    const auto* source = static_cast<const std::uint8_t*>(data);
    if (format == kCCTexture2DPixelFormat_RGBA8888) {
        // RGBA rows are normally tightly packed for UNPACK_ALIGNMENT 1/2/4,
        // but an odd pixel width with alignment 8 has per-row padding.
        // Copy each row using the same pitch as the stock GLES upload.
        const auto outputRowBytes = width * 4u;
        for (std::size_t y = 0; y < height; ++y) {
            std::memcpy(output.data() + y * outputRowBytes,
                        source + y * sourceRowBytes, outputRowBytes);
        }
        return true;
    }

    for (std::size_t y = 0; y < height; ++y) {
        const auto* sourceRow = source + y * sourceRowBytes;
        auto* outputRow = output.data() + y * width * 4u;
        for (std::size_t x = 0; x < width; ++x) {
            auto* rgba = outputRow + x * 4u;
            switch (format) {
                case kCCTexture2DPixelFormat_RGB888: {
                    const auto* rgb = sourceRow + x * 3u;
                    rgba[0] = rgb[0]; rgba[1] = rgb[1]; rgba[2] = rgb[2]; rgba[3] = 255;
                    break;
                }
                case kCCTexture2DPixelFormat_RGB565: {
                    const auto* packed = sourceRow + x * 2u;
                    const std::uint16_t value = static_cast<std::uint16_t>(packed[0]) |
                        (static_cast<std::uint16_t>(packed[1]) << 8u);
                    const auto red = static_cast<std::uint8_t>((value >> 11u) & 0x1fu);
                    const auto green = static_cast<std::uint8_t>((value >> 5u) & 0x3fu);
                    const auto blue = static_cast<std::uint8_t>(value & 0x1fu);
                    rgba[0] = static_cast<std::uint8_t>((red * 255u + 15u) / 31u);
                    rgba[1] = static_cast<std::uint8_t>((green * 255u + 31u) / 63u);
                    rgba[2] = static_cast<std::uint8_t>((blue * 255u + 15u) / 31u);
                    rgba[3] = 255;
                    break;
                }
                case kCCTexture2DPixelFormat_A8:
                    rgba[0] = rgba[1] = rgba[2] = 255;
                    rgba[3] = sourceRow[x];
                    break;
                case kCCTexture2DPixelFormat_I8:
                    rgba[0] = rgba[1] = rgba[2] = sourceRow[x];
                    rgba[3] = 255;
                    break;
                case kCCTexture2DPixelFormat_AI88: {
                    const auto* intensityAlpha = sourceRow + x * 2u;
                    rgba[0] = rgba[1] = rgba[2] = intensityAlpha[0];
                    rgba[3] = intensityAlpha[1];
                    break;
                }
                case kCCTexture2DPixelFormat_RGBA4444: {
                    const auto* packed = sourceRow + x * 2u;
                    const std::uint16_t value = static_cast<std::uint16_t>(packed[0]) |
                        (static_cast<std::uint16_t>(packed[1]) << 8u);
                    rgba[0] = static_cast<std::uint8_t>(((value >> 12u) & 0x0fu) * 17u);
                    rgba[1] = static_cast<std::uint8_t>(((value >> 8u) & 0x0fu) * 17u);
                    rgba[2] = static_cast<std::uint8_t>(((value >> 4u) & 0x0fu) * 17u);
                    rgba[3] = static_cast<std::uint8_t>((value & 0x0fu) * 17u);
                    break;
                }
                case kCCTexture2DPixelFormat_RGB5A1: {
                    const auto* packed = sourceRow + x * 2u;
                    const std::uint16_t value = static_cast<std::uint16_t>(packed[0]) |
                        (static_cast<std::uint16_t>(packed[1]) << 8u);
                    const auto red = static_cast<std::uint8_t>((value >> 11u) & 0x1fu);
                    const auto green = static_cast<std::uint8_t>((value >> 6u) & 0x1fu);
                    const auto blue = static_cast<std::uint8_t>((value >> 1u) & 0x1fu);
                    rgba[0] = static_cast<std::uint8_t>((red * 255u + 15u) / 31u);
                    rgba[1] = static_cast<std::uint8_t>((green * 255u + 15u) / 31u);
                    rgba[2] = static_cast<std::uint8_t>((blue * 255u + 15u) / 31u);
                    rgba[3] = (value & 1u) ? 255 : 0;
                    break;
                }
                default:
                    output.clear();
                    return false;
            }
        }
    }
    return true;
}

// Copy decoded CCImage pixels before Cocos uploads/owns the GL texture.
// This is the primary path for ordinary PNG/JPEG/WebP assets: Vulkan receives
// the original decoded RGB/RGBA bytes without sampling a GLES texture or using
// an FBO/glReadPixels round-trip.
bool convertCcImageToRgba8(CCImage* image, std::vector<std::uint8_t>& output) {
    if (!image || !image->getData() || image->getBitsPerComponent() != 8) return false;
    const auto width = static_cast<std::size_t>(image->getWidth());
    const auto height = static_cast<std::size_t>(image->getHeight());
    const std::size_t channels = image->hasAlpha() ? 4u : 3u;
    if (!width || !height ||
        width > std::numeric_limits<std::size_t>::max() / channels / height ||
        width > std::numeric_limits<std::size_t>::max() / 4u / height) return false;
    const auto sourceBytes = width * height * channels;
    const auto outputBytes = width * height * 4u;
    if (outputBytes > kTextureCaptureMaxSingleBytes) return false;
    {
        std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
        if (outputBytes > kTextureCaptureBudgetBytes - gCapturedRgba8Bytes) return false;
    }
    const auto* source = image->getData();
    try { output.resize(outputBytes); }
    catch (...) { output.clear(); return false; }
    if (channels == 4u) {
        std::memcpy(output.data(), source, outputBytes);
    } else {
        for (std::size_t pixel = 0; pixel < width * height; ++pixel) {
            output[pixel * 4u + 0u] = source[pixel * 3u + 0u];
            output[pixel * 4u + 1u] = source[pixel * 3u + 1u];
            output[pixel * 4u + 2u] = source[pixel * 3u + 2u];
            output[pixel * 4u + 3u] = 255u;
        }
    }
    return true;
}

const char* texturePixelFormatName(CCTexture2DPixelFormat format) {
    switch (format) {
        case kCCTexture2DPixelFormat_RGBA8888: return "RGBA8888";
        case kCCTexture2DPixelFormat_RGB888: return "RGB888";
        case kCCTexture2DPixelFormat_RGB565: return "RGB565";
        case kCCTexture2DPixelFormat_A8: return "A8";
        case kCCTexture2DPixelFormat_I8: return "I8";
        case kCCTexture2DPixelFormat_AI88: return "AI88";
        case kCCTexture2DPixelFormat_RGBA4444: return "RGBA4444";
        case kCCTexture2DPixelFormat_RGB5A1: return "RGB5A1";
        case kCCTexture2DPixelFormat_PVRTC4: return "PVRTC4";
        case kCCTexture2DPixelFormat_PVRTC2: return "PVRTC2";
        default: return "UNKNOWN";
    }
}
}

// Sample compressed PVRTC/ETC textures into a renderable RGBA target.
// Compressed textures can be sampled by GLES but cannot be attached directly
// to an FBO; this lets the driver decompress them without a CPU codec.
bool renderGlTextureToRgba8(GLuint textureName, unsigned int width,
                            unsigned int height, std::vector<std::uint8_t>& output,
                            GLenum& framebufferStatus) {
    framebufferStatus = 0;
    // Do not let an unrelated stale GLES error from the game's previous draw
    // poison this off-screen texture conversion. Consume only the bounded ES2
    // error queue before beginning our own checked operations.
    for (unsigned int staleError = 0; staleError < 16u; ++staleError) {
        if (glGetError() == GL_NO_ERROR) break;
    }
    if (!textureName || !width || !height ||
        width > static_cast<unsigned int>(std::numeric_limits<GLsizei>::max()) ||
        height > static_cast<unsigned int>(std::numeric_limits<GLsizei>::max()) ||
        static_cast<std::size_t>(width) >
            std::numeric_limits<std::size_t>::max() / 4u / height) return false;
    const auto byteCount = static_cast<std::size_t>(width) * height * 4u;
    if (byteCount > kTextureCaptureMaxSingleBytes) return false;
    {
        std::lock_guard<std::mutex> lock(gTextureGenerationMutex);
        if (byteCount > kTextureCaptureBudgetBytes - gCapturedRgba8Bytes) return false;
    }

    const char* vertexSource =
        "attribute vec2 aPosition; attribute vec2 aTexCoord; varying vec2 vTexCoord;"
        "void main(){ gl_Position=vec4(aPosition,0.0,1.0); vTexCoord=aTexCoord; }";
    const char* fragmentSource =
        "precision mediump float; uniform sampler2D uTexture; varying vec2 vTexCoord;"
        "void main(){ gl_FragColor=texture2D(uTexture,vTexCoord); }";
    auto compileShader = [](GLenum type, const char* source) -> GLuint {
        const GLuint shader = glCreateShader(type);
        if (!shader) return 0;
        glShaderSource(shader, 1, &source, nullptr);
        glCompileShader(shader);
        GLint compiled = GL_FALSE;
        glGetShaderiv(shader, GL_COMPILE_STATUS, &compiled);
        if (compiled != GL_TRUE) { glDeleteShader(shader); return 0; }
        return shader;
    };

    GLint previousFramebuffer = 0, previousViewport[4]{};
    GLint previousProgram = 0, previousArrayBuffer = 0;
    GLint previousActiveTexture = GL_TEXTURE0, previousTexture0 = 0;
    GLint previousPackAlignment = 4;
    GLfloat previousClearColor[4]{};
    GLboolean previousColorMask[4]{};
    const GLboolean blendWasEnabled = glIsEnabled(GL_BLEND);
    const GLboolean depthWasEnabled = glIsEnabled(GL_DEPTH_TEST);
    const GLboolean stencilWasEnabled = glIsEnabled(GL_STENCIL_TEST);
    const GLboolean scissorWasEnabled = glIsEnabled(GL_SCISSOR_TEST);
    const GLboolean cullWasEnabled = glIsEnabled(GL_CULL_FACE);
    glGetIntegerv(GL_FRAMEBUFFER_BINDING, &previousFramebuffer);
    glGetIntegerv(GL_VIEWPORT, previousViewport);
    glGetIntegerv(GL_CURRENT_PROGRAM, &previousProgram);
    glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &previousArrayBuffer);
    glGetIntegerv(GL_ACTIVE_TEXTURE, &previousActiveTexture);
    glGetIntegerv(GL_PACK_ALIGNMENT, &previousPackAlignment);
    glGetFloatv(GL_COLOR_CLEAR_VALUE, previousClearColor);
    glGetBooleanv(GL_COLOR_WRITEMASK, previousColorMask);
    glActiveTexture(GL_TEXTURE0);
    glGetIntegerv(GL_TEXTURE_BINDING_2D, &previousTexture0);

    GLuint framebuffer = 0, targetTexture = 0, vertexBuffer = 0;
    GLuint vertexShader = 0, fragmentShader = 0, program = 0;
    GLint positionLocation = -1, texCoordLocation = -1, samplerLocation = -1;
    struct AttributeState {
        GLint enabled = 0, size = 4, type = GL_FLOAT, normalized = GL_FALSE;
        GLint stride = 0, buffer = 0;
        void* pointer = nullptr;
    } positionState, texCoordState;
    bool attributesSaved = false;
    auto saveAttribute = [](GLuint index, AttributeState& state) {
        glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_ENABLED, &state.enabled);
        glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_SIZE, &state.size);
        glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_TYPE, &state.type);
        glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_NORMALIZED, &state.normalized);
        glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_STRIDE, &state.stride);
        glGetVertexAttribiv(index, GL_VERTEX_ATTRIB_ARRAY_BUFFER_BINDING, &state.buffer);
        glGetVertexAttribPointerv(index, GL_VERTEX_ATTRIB_ARRAY_POINTER, &state.pointer);
    };
    auto restoreAttribute = [](GLuint index, const AttributeState& state) {
        glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(state.buffer));
        glVertexAttribPointer(index, state.size, static_cast<GLenum>(state.type),
            static_cast<GLboolean>(state.normalized), state.stride, state.pointer);
        if (state.enabled) glEnableVertexAttribArray(index);
        else glDisableVertexAttribArray(index);
    };

    bool success = false;
    do {
        try { output.resize(byteCount); } catch (...) { break; }
        vertexShader = compileShader(GL_VERTEX_SHADER, vertexSource);
        fragmentShader = compileShader(GL_FRAGMENT_SHADER, fragmentSource);
        if (!vertexShader || !fragmentShader) break;
        program = glCreateProgram();
        if (!program) break;
        glAttachShader(program, vertexShader);
        glAttachShader(program, fragmentShader);
        glBindAttribLocation(program, 0, "aPosition");
        glBindAttribLocation(program, 1, "aTexCoord");
        glLinkProgram(program);
        GLint linked = GL_FALSE;
        glGetProgramiv(program, GL_LINK_STATUS, &linked);
        if (linked != GL_TRUE) break;
        positionLocation = glGetAttribLocation(program, "aPosition");
        texCoordLocation = glGetAttribLocation(program, "aTexCoord");
        samplerLocation = glGetUniformLocation(program, "uTexture");
        if (positionLocation < 0 || texCoordLocation < 0 || samplerLocation < 0) break;

        saveAttribute(static_cast<GLuint>(positionLocation), positionState);
        saveAttribute(static_cast<GLuint>(texCoordLocation), texCoordState);
        attributesSaved = true;
        glGenFramebuffers(1, &framebuffer);
        glGenTextures(1, &targetTexture);
        glGenBuffers(1, &vertexBuffer);
        if (!framebuffer || !targetTexture || !vertexBuffer) break;

        glBindTexture(GL_TEXTURE_2D, targetTexture);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, static_cast<GLsizei>(width),
            static_cast<GLsizei>(height), 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
        glBindFramebuffer(GL_FRAMEBUFFER, framebuffer);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0,
            GL_TEXTURE_2D, targetTexture, 0);
        framebufferStatus = glCheckFramebufferStatus(GL_FRAMEBUFFER);
        if (framebufferStatus != GL_FRAMEBUFFER_COMPLETE) break;

        const GLfloat vertices[] = {
            -1.f,-1.f, 0.f,0.f,  1.f,-1.f, 1.f,0.f,
            -1.f, 1.f, 0.f,1.f,  1.f, 1.f, 1.f,1.f
        };
        glBindBuffer(GL_ARRAY_BUFFER, vertexBuffer);
        glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);
        glViewport(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height));
        glDisable(GL_BLEND); glDisable(GL_DEPTH_TEST); glDisable(GL_STENCIL_TEST);
        glDisable(GL_SCISSOR_TEST); glDisable(GL_CULL_FACE);
        glColorMask(GL_TRUE, GL_TRUE, GL_TRUE, GL_TRUE);
        glUseProgram(program);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, textureName);
        glUniform1i(samplerLocation, 0);
        glEnableVertexAttribArray(static_cast<GLuint>(positionLocation));
        glEnableVertexAttribArray(static_cast<GLuint>(texCoordLocation));
        glVertexAttribPointer(static_cast<GLuint>(positionLocation), 2, GL_FLOAT,
            GL_FALSE, 4 * sizeof(GLfloat), reinterpret_cast<const void*>(0));
        glVertexAttribPointer(static_cast<GLuint>(texCoordLocation), 2, GL_FLOAT,
            GL_FALSE, 4 * sizeof(GLfloat), reinterpret_cast<const void*>(2 * sizeof(GLfloat)));
        glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);
        if (glGetError() != GL_NO_ERROR) break;
        glPixelStorei(GL_PACK_ALIGNMENT, 1);
        glReadPixels(0, 0, static_cast<GLsizei>(width), static_cast<GLsizei>(height),
            GL_RGBA, GL_UNSIGNED_BYTE, output.data());
        success = glGetError() == GL_NO_ERROR;
    } while (false);

    if (attributesSaved) {
        restoreAttribute(static_cast<GLuint>(positionLocation), positionState);
        restoreAttribute(static_cast<GLuint>(texCoordLocation), texCoordState);
    }
    glBindBuffer(GL_ARRAY_BUFFER, static_cast<GLuint>(previousArrayBuffer));
    glUseProgram(static_cast<GLuint>(previousProgram));
    glBindFramebuffer(GL_FRAMEBUFFER, static_cast<GLuint>(previousFramebuffer));
    glViewport(previousViewport[0], previousViewport[1], previousViewport[2], previousViewport[3]);
    glPixelStorei(GL_PACK_ALIGNMENT, previousPackAlignment);
    glColorMask(previousColorMask[0], previousColorMask[1], previousColorMask[2], previousColorMask[3]);
    glClearColor(previousClearColor[0], previousClearColor[1], previousClearColor[2], previousClearColor[3]);
    if (blendWasEnabled) glEnable(GL_BLEND); else glDisable(GL_BLEND);
    if (depthWasEnabled) glEnable(GL_DEPTH_TEST); else glDisable(GL_DEPTH_TEST);
    if (stencilWasEnabled) glEnable(GL_STENCIL_TEST); else glDisable(GL_STENCIL_TEST);
    if (scissorWasEnabled) glEnable(GL_SCISSOR_TEST); else glDisable(GL_SCISSOR_TEST);
    if (cullWasEnabled) glEnable(GL_CULL_FACE); else glDisable(GL_CULL_FACE);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, static_cast<GLuint>(previousTexture0));
    glActiveTexture(static_cast<GLenum>(previousActiveTexture));

    if (vertexBuffer) glDeleteBuffers(1, &vertexBuffer);
    if (targetTexture) glDeleteTextures(1, &targetTexture);
    if (framebuffer) glDeleteFramebuffers(1, &framebuffer);
    if (program) glDeleteProgram(program);
    if (vertexShader) glDeleteShader(vertexShader);
    if (fragmentShader) glDeleteShader(fragmentShader);
    if (!success) output.clear();
    return success;
}

// Some retail Cocos image/PVR/ETC loaders create the GL texture internally and
// never expose their decoded pixels through initWithData. For renderable GLES
// 2D textures, snapshot the texture through a temporary FBO so the Vulkan
// backend receives the exact texel values rather than metadata-only entries.
// Compressed/non-renderable textures safely remain unsupported by this path.
bool readRenderableGlTextureAsRgba8(GLuint textureName, unsigned int width,
                                    unsigned int height,
                                    std::vector<std::uint8_t>& output,
                                    GLenum& framebufferStatus) {
    // The compressed source is sampled, never attached to the temporary FBO.
    return renderGlTextureToRgba8(textureName, width, height, output, framebufferStatus);
}

bool captureAndUploadGlTexture(std::uint64_t generation, GLuint textureName,
                               unsigned int width, unsigned int height,
                               GLenum& framebufferStatus) {
    if (!gVulkanCaptureEnabled.load(std::memory_order_acquire) ||
        isVulkanTextureUploaded(generation)) return isVulkanTextureUploaded(generation);
    const EGLContext currentContext = eglGetCurrentContext();
    const EGLSurface currentDrawSurface = eglGetCurrentSurface(EGL_DRAW);
    if (currentContext == EGL_NO_CONTEXT || currentDrawSurface == EGL_NO_SURFACE) {
        static std::atomic<unsigned> noGlContextReports{0};
        const auto report = noGlContextReports.fetch_add(1, std::memory_order_relaxed) + 1;
        if (report <= 16 || report % 128 == 0) {
            log::warn("FALKANA_TEXTURE_READBACK status=SKIPPED reason=NO_CURRENT_EGL_CONTEXT generation={} gl_name={} size={}x{} thread_tid={} context={} draw_surface={} report={}",
                generation, textureName, width, height,
                static_cast<long long>(syscall(SYS_gettid)),
                reinterpret_cast<void*>(currentContext),
                reinterpret_cast<void*>(currentDrawSurface), report);
        }
        return false;
    }
    std::vector<std::uint8_t> rgba8;
    if (!readRenderableGlTextureAsRgba8(textureName, width, height, rgba8,
                                        framebufferStatus)) return false;
    if (!retainRgba8Texture(generation, width, height, std::move(rgba8))) return false;
    return uploadRetainedRgba8Texture(generation, width, height);
}


std::uint64_t ensureVulkanTextureReady(CCTexture2D* texture) {
    if (!texture) return 0;
    {
        std::lock_guard<std::mutex> lock(gFalkanaRenderTargetMutex);
        const auto it=gFalkanaRenderTargetTextures.find(reinterpret_cast<std::uintptr_t>(texture));
        if (it != gFalkanaRenderTargetTextures.end()) return it->second;
    }
    auto generation = findTextureGeneration(texture);
    if (!generation) generation = findOrRegisterTextureGeneration(texture);
    if (!generation || isVulkanTextureUploaded(generation)) return generation;
    if (!gVulkanCaptureEnabled.load(std::memory_order_acquire)) return generation;

    const EGLContext context = eglGetCurrentContext();
    const EGLSurface surface = eglGetCurrentSurface(EGL_DRAW);
    if (context == EGL_NO_CONTEXT || surface == EGL_NO_SURFACE ||
        !claimTextureReadbackAttempt(generation)) return generation;

    GLenum framebufferStatus = 0;
    const bool uploaded = captureAndUploadGlTexture(
        generation, static_cast<GLuint>(texture->getName()),
        texture->getPixelsWide(), texture->getPixelsHigh(), framebufferStatus);
    static std::atomic<unsigned> reports{0};
    const auto report = reports.fetch_add(1, std::memory_order_relaxed) + 1;
    if (!uploaded && (report <= 32 || report % 128 == 0)) {
        log::warn("FALKANA_TEXTURE_DRAW_RECOVERY status=DEFERRED generation={} gl_name={} size={}x{} fbo_status=0x{:x} attempts_limited={}",
            generation, texture->getName(), texture->getPixelsWide(),
            texture->getPixelsHigh(), framebufferStatus, kTextureReadbackMaxAttempts);
    }
    return generation;
}


class $modify(FalkanaProbeTexture, CCTexture2D) {
    bool initWithData(
        const void* data,
        CCTexture2DPixelFormat pixelFormat,
        unsigned int pixelsWide,
        unsigned int pixelsHigh,
        const CCSize& contentSize
    ) {
        const auto callNumber = gTextureInitWithDataCalls.fetch_add(1, std::memory_order_relaxed) + 1;

        // Convert common uncompressed Cocos formats to a bounded RGBA8 copy.
        // The row pitch follows the live GLES_UNPACK_ALIGNMENT state; this
        // avoids dropping valid odd-width RGB/A/I textures solely because their
        // tightly packed row byte count is not divisible by four.
        // Compressed PVRTC remains metadata-only until a verified decoder/upload path exists.
        std::vector<std::uint8_t> rgba8Copy;
        GLint unpackAlignmentState = 4;
        // Read the GLES state before forwarding to Cocos so the CPU-side
        // snapshot uses the same row layout as the original upload.
        glGetIntegerv(GL_UNPACK_ALIGNMENT, &unpackAlignmentState);
        const auto unpackAlignment = unpackAlignmentState > 0
            ? static_cast<unsigned int>(unpackAlignmentState) : 4u;
        const bool captureEnabled = gVulkanCaptureEnabled.load(std::memory_order_acquire);
        const bool rgba8Converted = captureEnabled &&
            convertTextureDataToRgba8(data, pixelFormat, pixelsWide, pixelsHigh,
                                      unpackAlignment, rgba8Copy);

        const bool initialized = CCTexture2D::initWithData(
            data, pixelFormat, pixelsWide, pixelsHigh, contentSize
        );
        if (!initialized) {
            gTextureInitWithDataFailures.fetch_add(1, std::memory_order_relaxed);
            if (callNumber <= kMaxLoggedTextureUploads) {
                log::warn(
                    "FALKANA_TEXTURE_UPLOAD result=FAILED call={} format={} format_name={} size={}x{} data_present={}",
                    callNumber, static_cast<unsigned int>(pixelFormat), texturePixelFormatName(pixelFormat),
                    pixelsWide, pixelsHigh, data ? "yes" : "no"
                );
            }
            return false;
        }

        gTextureInitWithDataSuccess.fetch_add(1, std::memory_order_relaxed);
        const auto textureGeneration = registerTextureGeneration(this);
        const auto capturedBytes = rgba8Copy.size();
        const bool retainedRgba8 = !rgba8Copy.empty() &&
            retainRgba8Texture(textureGeneration, pixelsWide, pixelsHigh, std::move(rgba8Copy));
        // Upload directly from the already budgeted retained buffer. This
        // avoids a second full-size CPU copy and preserves the bounded 64 MiB retention cap.
        const bool vulkanUploaded = retainedRgba8 &&
            uploadRetainedRgba8Texture(textureGeneration, pixelsWide, pixelsHigh);
        const auto textureName = static_cast<unsigned int>(getName());
        const auto sourceBytesPerPixel = captureSourceBytesPerPixel(pixelFormat);
        const auto bitsPerPixel = sourceBytesPerPixel
            ? sourceBytesPerPixel * 8u : bitsPerPixelForFormat(pixelFormat);
        bool firstSeen = false;
        std::size_t inventorySize = 0;
        {
            std::lock_guard<std::mutex> lock(gTextureUploadInventoryMutex);
            firstSeen = gInitializedTextureNames.insert(textureName).second;
            inventorySize = gInitializedTextureNames.size();
        }

        if (firstSeen && inventorySize <= kMaxLoggedTextureUploads) {
            const char* captureReason = !captureEnabled ? "CAPTURE_DISABLED" :
                !data ? "NO_SOURCE_DATA" :
                !rgba8Converted ? "FORMAT_SIZE_ALIGNMENT_OR_BUDGET_UNSUPPORTED" :
                !retainedRgba8 ? "RETENTION_BUDGET_OR_ALLOCATION_FAILED" :
                !vulkanUploaded ? "VULKAN_UPLOAD_FAILED" : "NONE";
            log::info(
                "FALKANA_TEXTURE_UPLOAD result=OK call={} generation={} gl_name={} format={} format_name={} bpp={} size={}x{} data_present={} unpack_alignment={} source_row_pitch={} inventory={} rgba8_converted={} rgba8_retained={} vk_uploaded={} capture_reason={} rgba8_candidate_bytes={} capture_total_bytes={} capture_successes={} capture_budget_drops={}",
                callNumber, textureGeneration, textureName, static_cast<unsigned int>(pixelFormat), texturePixelFormatName(pixelFormat), bitsPerPixel,
                pixelsWide, pixelsHigh, data ? "yes" : "no", unpackAlignment,
                static_cast<std::size_t>(pixelsWide) * (sourceBytesPerPixel ? sourceBytesPerPixel : 0u),
                inventorySize, rgba8Converted ? "yes" : "no", retainedRgba8 ? "yes" : "no", vulkanUploaded ? "yes" : "no", captureReason, capturedBytes,
                capturedRgba8Bytes(), gTextureCaptureSuccesses.load(), gTextureCaptureBudgetDrops.load()
            );
        }
        if (callNumber == 1 || callNumber == 64 || callNumber == 256 ||
            callNumber == 1024) {
            log::info(
                "FALKANA_TEXTURE_UPLOAD_SUMMARY calls={} success={} failures={} unique_gl_names={} policy=PASS_THROUGH",
                callNumber, gTextureInitWithDataSuccess.load(),
                gTextureInitWithDataFailures.load(), inventorySize
            );
        }
        return true;
    }

    // The retail loader has independent image/PVR/ETC entry points. Observe
    // their resulting CCTexture2D metadata as well; do not copy encoded files
    // or assume that these paths expose linear RGBA source bytes.
    bool initWithImage(CCImage* image) {
        // Snapshot decoded pixels while CCImage still owns the authoritative
        // source. No GL texture sampling/readback is needed for RGB/RGBA assets.
        std::vector<std::uint8_t> sourceRgba8;
        const bool sourceCaptured = gVulkanCaptureEnabled.load(std::memory_order_acquire) &&
            convertCcImageToRgba8(image, sourceRgba8);
        const auto sourceWidth = image ? static_cast<unsigned int>(image->getWidth()) : 0u;
        const auto sourceHeight = image ? static_cast<unsigned int>(image->getHeight()) : 0u;
        const bool initialized = CCTexture2D::initWithImage(image);
        if (initialized) {
            auto textureGeneration = findTextureGeneration(this);
            const bool generationReused = textureGeneration != 0;
            if (!textureGeneration) textureGeneration = registerTextureGeneration(this);
            const auto format = getPixelFormat();
            const bool dimensionsMatch = sourceWidth == getPixelsWide() &&
                sourceHeight == getPixelsHigh();
            const bool directSourceRetained = sourceCaptured && dimensionsMatch &&
                retainRgba8Texture(textureGeneration, getPixelsWide(), getPixelsHigh(),
                                   std::move(sourceRgba8));
            const bool directSourceUploaded = directSourceRetained &&
                uploadRetainedRgba8Texture(textureGeneration, getPixelsWide(), getPixelsHigh());
            GLenum framebufferStatus = 0;
            const bool readbackUploaded = !directSourceUploaded &&
                !isVulkanTextureUploaded(textureGeneration) &&
                captureAndUploadGlTexture(textureGeneration, getName(), getPixelsWide(),
                                          getPixelsHigh(), framebufferStatus);
            log::info(
                "FALKANA_TEXTURE_SOURCE result=OK source=initWithImage generation={} generation_reused={} vk_uploaded={} gl_name={} format={} format_name={} bpp={} size={}x{} direct_source={} direct_upload={} readback_fallback={} fbo_status=0x{:x}",
                textureGeneration, generationReused ? "yes" : "no",
                isVulkanTextureUploaded(textureGeneration) ? "yes" : "no",
                getName(), static_cast<unsigned int>(format), texturePixelFormatName(format),
                bitsPerPixelForFormat(format), getPixelsWide(), getPixelsHigh(),
                sourceCaptured && dimensionsMatch ? "decoded_rgb_rgba" : "unavailable_or_mismatch",
                directSourceUploaded ? "yes" : "no",
                readbackUploaded ? "yes" : "no", framebufferStatus
            );
        } else {
            log::warn("FALKANA_TEXTURE_SOURCE result=FAILED source=initWithImage");
        }
        return initialized;
    }

    bool initWithETCFile(const char* file) {
        const bool initialized = CCTexture2D::initWithETCFile(file);
        if (initialized) {
            auto textureGeneration = findTextureGeneration(this);
            const bool generationReused = textureGeneration != 0;
            if (!textureGeneration) textureGeneration = registerTextureGeneration(this);
            const auto format = getPixelFormat();
            GLenum framebufferStatus = 0;
            const bool readbackUploaded = !isVulkanTextureUploaded(textureGeneration) &&
                captureAndUploadGlTexture(textureGeneration, getName(), getPixelsWide(),
                                          getPixelsHigh(), framebufferStatus);
            log::info(
                "FALKANA_TEXTURE_SOURCE result=OK source=initWithETCFile generation={} generation_reused={} vk_uploaded={} gl_name={} format={} format_name={} bpp={} size={}x{} readback_upload={} fbo_status=0x{:x}",
                textureGeneration, generationReused ? "yes" : "no",
                isVulkanTextureUploaded(textureGeneration) ? "yes" : "no",
                getName(), static_cast<unsigned int>(format), texturePixelFormatName(format),
                bitsPerPixelForFormat(format), getPixelsWide(), getPixelsHigh(),
                readbackUploaded ? "yes" : "no", framebufferStatus
            );
        } else {
            log::warn("FALKANA_TEXTURE_SOURCE result=FAILED source=initWithETCFile");
        }
        return initialized;
    }

    bool initWithPVRFile(const char* file) {
        const bool initialized = CCTexture2D::initWithPVRFile(file);
        if (initialized) {
            auto textureGeneration = findTextureGeneration(this);
            const bool generationReused = textureGeneration != 0;
            if (!textureGeneration) textureGeneration = registerTextureGeneration(this);
            const auto format = getPixelFormat();
            GLenum framebufferStatus = 0;
            const bool readbackUploaded = !isVulkanTextureUploaded(textureGeneration) &&
                captureAndUploadGlTexture(textureGeneration, getName(), getPixelsWide(),
                                          getPixelsHigh(), framebufferStatus);
            log::info(
                "FALKANA_TEXTURE_SOURCE result=OK source=initWithPVRFile generation={} generation_reused={} vk_uploaded={} gl_name={} format={} format_name={} bpp={} size={}x{} readback_upload={} fbo_status=0x{:x}",
                textureGeneration, generationReused ? "yes" : "no",
                isVulkanTextureUploaded(textureGeneration) ? "yes" : "no",
                getName(), static_cast<unsigned int>(format), texturePixelFormatName(format),
                bitsPerPixelForFormat(format), getPixelsWide(), getPixelsHigh(),
                readbackUploaded ? "yes" : "no", framebufferStatus
            );
        } else {
            log::warn("FALKANA_TEXTURE_SOURCE result=FAILED source=initWithPVRFile");
        }
        return initialized;
    }

};

class $modify(FalkanaProbeDirector, CCDirector) {
    void drawScene() {
        const auto frameFirstSpriteSequence = gSpriteSnapshotSequence.load(std::memory_order_acquire);
        const auto frameFirstCaptureFailureSequence = gVulkanCaptureFailureSequence.load(std::memory_order_acquire);
        static std::atomic<bool> reported{false};        if (!reported.exchange(true)) {
            if (gAngleHandoffEnabled.load() && !gAngleGlesDispatchReady.load()) {
                rollbackAngleEglHooks();
            }
            const auto loaded = modLoadedNs.load();
            const auto now = nowNs();
            const auto drawTid = static_cast<long long>(syscall(SYS_gettid));
            const auto drawThreadName = currentThreadName();
            log::info("FALKANA_PROBE FIRST_COCOS_DRAW monotonic_ns={} geode_to_first_draw_ms={:.3f}",
                      now, loaded && now >= loaded ? double(now - loaded) / 1e6 : -1.0);
            log::info("FALKANA_THREAD first_cocos_draw tid={} name={} glsurfaceview_name_candidate={}",
                      drawTid, drawThreadName,
                      isGlSurfaceViewThreadName(drawThreadName) ? "yes" : "no");
            // Capture the coordinate spaces once at the first real Cocos draw.
            // These measurements let device logs distinguish a portrait logical
            // design rect from a landscape Android surface before changing any
            // Vulkan viewport or vertex mapping.
            auto* diagnosticDirector = CCDirector::sharedDirector();
            auto* diagnosticView = diagnosticDirector ? diagnosticDirector->getOpenGLView() : nullptr;
            const auto diagnosticVisibleSize = diagnosticDirector
                ? diagnosticDirector->getVisibleSize() : cocos2d::CCSize{};
            const auto diagnosticVisibleOrigin = diagnosticDirector
                ? diagnosticDirector->getVisibleOrigin() : cocos2d::CCPoint{};
            GLint diagnosticViewport[4] = {0, 0, 0, 0};
            glGetIntegerv(GL_VIEWPORT, diagnosticViewport);
            cocos2d::CCSize diagnosticDesignSize{};
            if (diagnosticView) {
                diagnosticDesignSize = diagnosticView->getDesignResolutionSize();
            }
            log::info(
                "FALKANA_ORIENTATION_DIAG phase=FIRST_COCOS_DRAW "
                "visible_size={:.2f}x{:.2f} visible_origin={:.2f},{:.2f} "
                "design_size={:.2f}x{:.2f} native_window={}x{} egl_surface={}x{} "
                "gl_viewport={},{},{},{}",
                diagnosticVisibleSize.width, diagnosticVisibleSize.height,
                diagnosticVisibleOrigin.x, diagnosticVisibleOrigin.y,
                diagnosticDesignSize.width, diagnosticDesignSize.height,
                gLastNativeWidth.load(), gLastNativeHeight.load(),
                gLastSurfaceWidth.load(), gLastSurfaceHeight.load(),
                diagnosticViewport[0], diagnosticViewport[1],
                diagnosticViewport[2], diagnosticViewport[3]
            );
            auditCocosGlesGot();
            auditCocosEglGot();
            inspectCurrentContext();

            // Correlate the early GLSurfaceView thread capture with the actual
            // Cocos draw callback and its current EGL context/surface. A matching
            // thread name alone is never enough to authorize future routing.
            const auto firstDrawTid = drawTid;
            gFirstCocosDrawTid.store(firstDrawTid);
            auto getCurrentContext = reinterpret_cast<GetCurrentContext>(dlsym(RTLD_DEFAULT, "eglGetCurrentContext"));
            auto getCurrentSurface = reinterpret_cast<GetCurrentSurface>(dlsym(RTLD_DEFAULT, "eglGetCurrentSurface"));
            const auto currentContext = getCurrentContext ? getCurrentContext() : EGL_NO_CONTEXT;
            const auto currentDrawSurface = getCurrentSurface ? getCurrentSurface(FALKANA_EGL_DRAW) : EGL_NO_SURFACE;
            const auto earlyTid = gFirstGlThreadTid.load();
            const auto lockedTid = gGlThreadTid.load();
            const auto trackedContext = reinterpret_cast<EGLContext>(gCocosCurrentContext.load());
            const auto trackedSurface = reinterpret_cast<EGLSurface>(gCocosCurrentSurface.load());
            const bool earlyTidMatch = earlyTid != 0 && earlyTid == firstDrawTid;
            const bool lockedTidMatch = lockedTid != 0 && lockedTid == firstDrawTid;
            const bool contextMatch = currentContext != EGL_NO_CONTEXT &&
                trackedContext != EGL_NO_CONTEXT && currentContext == trackedContext;
            const bool surfaceMatch = currentDrawSurface != EGL_NO_SURFACE &&
                trackedSurface != EGL_NO_SURFACE && currentDrawSurface == trackedSurface;
            const bool correlationValidated = earlyTidMatch && lockedTidMatch && contextMatch && surfaceMatch;
            gCocosThreadCorrelationValidated.store(correlationValidated);
            log::info("FALKANA_GLTHREAD_CORRELATION status={} early_tid={} locked_tid={} first_draw_tid={} early_tid_match={} locked_tid_match={} context_match={} surface_match={} current_context={} tracked_context={} current_surface={} tracked_surface={} routing_authorized={}",
                correlationValidated ? "VALIDATED" : "INCOMPLETE",
                earlyTid, lockedTid, firstDrawTid,
                earlyTidMatch ? "yes" : "no", lockedTidMatch ? "yes" : "no",
                contextMatch ? "yes" : "no", surfaceMatch ? "yes" : "no",
                static_cast<void*>(currentContext), static_cast<void*>(trackedContext),
                static_cast<void*>(currentDrawSurface), static_cast<void*>(trackedSurface),
                gAngleGameThreadRouting.load() ? "yes" : "no");
            struct utsname systemInfo{};
            const bool unameOk = uname(&systemInfo) == 0;
            // Single-run report: aggregate host EGL, native window, Cocos dispatch, and native Vulkan probe evidence.
            log::info("FALKANA_REPORT_BEGIN schema=1 report=CONSOLIDATED_GRAPHICS_RUNTIME");
            log::info("FALKANA_REPORT_DEVICE machine={} sysname={} release={} version={} cpu_cores={} page_size={}",
                unameOk ? systemInfo.machine : "unknown", unameOk ? systemInfo.sysname : "unknown",
                unameOk ? systemInfo.release : "unknown", unameOk ? systemInfo.version : "unknown",
                sysconf(_SC_NPROCESSORS_ONLN), sysconf(_SC_PAGESIZE));
            log::info("FALKANA_REPORT_WINDOW_SUMMARY total_create_events={} glthread_events={} gl_native_window={} gl_egl_surface={} gl_egl_display={} context_at_create={} native_size={}x{} native_format={} egl_surface_size={}x{} config_rgba={}/{}/{}/{} depth={} stencil={}",
                gWindowSurfaceObservationCount.load(), gGlThreadWindowCount.load(),
                reinterpret_cast<void*>(gLastGlWindow.load()), reinterpret_cast<void*>(gLastGlSurface.load()),
                reinterpret_cast<void*>(gLastGlDisplay.load()), reinterpret_cast<void*>(gLastGlContext.load()),
                gLastNativeWidth.load(), gLastNativeHeight.load(), gLastNativeFormat.load(),
                gLastSurfaceWidth.load(), gLastSurfaceHeight.load(),
                gLastRed.load(), gLastGreen.load(), gLastBlue.load(), gLastAlpha.load(),
                gLastDepth.load(), gLastStencil.load());
            log::info("FALKANA_REPORT_THREAD_CORRELATION validated={} early_tid={} first_cocos_draw_tid={} routing_tid={} policy=GLTHREAD_ONLY_NATIVE_VULKAN_CANDIDATE_OTHER_THREADS_SYSTEM",
                gCocosThreadCorrelationValidated.load() ? "yes" : "no",
                gFirstGlThreadTid.load(), gFirstCocosDrawTid.load(), gGlThreadTid.load());
            log::info("FALKANA_REPORT_HANDOFF status={} thread_identity_validated={} pbuffer_takeover={} native_surface={} scene_renderer=CAPTURED_DRAWABLE_SNAPSHOTS validation=DEVICE_REQUIRED",
                gVulkanTakeoverActive.load() ? "EXPERIMENTAL_PBUFFER_ACTIVE" : "NOT_IMPLEMENTED",
                gCocosThreadCorrelationValidated.load() ? "yes" : "no",
                gVulkanTakeoverActive.load() ? "yes" : "no",
                gVulkanSurfaceStarted.load() ? "READY" : "NOT_CREATED");
            log::info("FALKANA_REPORT_END status=COMPLETE scope=PASSIVE_EGL_OBSERVERS_PLUS_PRIVATE_NATIVE_VULKAN_PROBE");
            log::info("FALKANA_NATIVE_VULKAN_HANDOFF_FEASIBILITY status={} reason={} bridge_staged_by_geode=yes backend_surface_start_from_mod={} cocos_draw_scene=ORIGINAL egl_surface_owner={} cocos_gles_dispatch=SYSTEM_GLES",
                gVulkanTakeoverActive.load() ? "EXPERIMENTAL" : "BLOCKED",
                gVulkanTakeoverActive.load() ? "SCENE_COVERAGE_STILL_REQUIRES_DEVICE_VALIDATION" : "EGL_OWNS_NATIVE_WINDOW",
                gVulkanSurfaceStarted.load() ? "CONNECTED" : "NOT_CONNECTED",
                gVulkanTakeoverActive.load() ? "VULKAN_NATIVE_WINDOW_PLUS_EGL_PBUFFER" : "SYSTEM_EGL");
        }
        gTextureRetryFrame.fetch_add(1, std::memory_order_acq_rel);
        CCDirector::drawScene();
        validateCapturedSpriteFrame(frameFirstSpriteSequence, frameFirstCaptureFailureSequence);
        tryStartVulkanSurfaceAfterThreadValidation();
    }
};

$on_mod(Loaded) {
    // Persist the Geode setting before bootstrap init reads the request file.
    // Otherwise a newly enabled request would take two full launches to apply.
    const bool requestNativeVulkan = Mod::get()->getSettingValue<bool>("native-vulkan-startup");
    syncVulkanStartupPreference(requestNativeVulkan);
    const bool bridgeReady = stageAndLoadNativeVulkanBridge();
    bool devicePrepared = false;
    if (bridgeReady && requestNativeVulkan) {
        auto prepare = reinterpret_cast<FalkanaVkPrepareDeviceFn>(
            dlsym(RTLD_DEFAULT, "falkana_vk_prepare_device_v1"));
        devicePrepared = prepare && prepare() == 1;
        log::info("FALKANA_VK_DEVICE_PREPARE result={} surface=NOT_CREATED swapchain=NOT_CREATED gles_owner=UNCHANGED",
            devicePrepared ? "PASS" : "FAIL_OR_EXPORT_UNAVAILABLE");
        if (devicePrepared) {
            const bool shadersReady = loadNativeVulkanSpriteShaders();
            gVulkanShadersReady.store(shadersReady, std::memory_order_release);
        }
    }
    // Enable the existing Cocos draw snapshot bridge only when the user opted
    // into native Vulkan startup and device/shader preparation succeeded.
    constexpr bool kEnableRuntimeSceneCapture = true;
    gVulkanCaptureEnabled.store(kEnableRuntimeSceneCapture && requestNativeVulkan && devicePrepared, std::memory_order_release);
    log::info("FALKANA_VK_GEODE_BRIDGE startup_stage={} device_prepare={} scene_capture={} policy=GAMEPLAY_CAPTURE_DISABLED",
              bridgeReady ? "READY" : "NOT_READY", devicePrepared ? "PASS" : "SKIPPED",
              gVulkanCaptureEnabled.load() ? "ENABLED" : "DISABLED");
    listenForSettingChanges<bool>("native-vulkan-startup", [](bool enabled) {
        syncVulkanStartupPreference(enabled);
        log::info("FALKANA_VK_STARTUP_REQUEST change_saved full_restart_required=yes live_renderer_switch=NO");
    });
    // Reconnect the Geode bridge to the real Android EGL/GLSurfaceView lifecycle.
    // These hooks are pass-through until the game EGL surface is actually released;
    // Vulkan never attaches to a window still owned by EGL.
    const bool eglLifecycleReady = installEglLifecycleObservers();
    const bool windowCreateReady = installEglCreateWindowSurfaceObserver();
    installPauseSafetyGuard();
    installTouchSafetyGuard();
    modLoadedNs.store(nowNs());
    log::info("FALKANA_RUNTIME mode=VULKAN_BRIDGE_CONNECTED renderer=VULKAN_EXPERIMENTAL egl_lifecycle={} window_create={} capture={} takeover=WAIT_FOR_COMPLETE_FRAME_AND_EGL_RELEASE astc=DEFERRED",
        eglLifecycleReady ? "READY" : "PARTIAL", windowCreateReady ? "READY" : "MISSING",
        gVulkanCaptureEnabled.load() ? "ENABLED" : "DISABLED");

}