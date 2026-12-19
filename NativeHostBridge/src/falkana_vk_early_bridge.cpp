#include "falkana_vk_bridge_api.h"

#include <jni.h>
#include <android/log.h>
#include <dlfcn.h>
#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <unistd.h>

#define TAG "FalkanaVkEarlyBridge"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

namespace {
using BackendGetFn = const FalkanaVkDiagnosticsV1* (*)();
using PrepareDeviceFn = int (*)();
using StartFn = int (*)(void*, std::uint32_t, std::uint32_t);
using SurfaceFn = void (*)(void*, std::uint32_t, std::uint32_t);
using UploadTextureFn = int (*)(std::uint64_t, std::uint32_t, std::uint32_t, const void*, std::size_t);
using LoadSpriteShadersFn = int (*)(const void*, std::size_t, const void*, std::size_t);
using CompileGlslFn = int (*)(std::uint32_t, const char*, std::size_t, void*, std::size_t, std::size_t*, char*, std::size_t);
using RegisterCustomShaderFn = int (*)(std::uint64_t, const void*, std::size_t, const void*, std::size_t);
using RenderSpritesFn = int (*)(const FalkanaVkSpriteV1*, std::size_t);
using RenderDrawsFn = int (*)(const FalkanaVkSpriteV1*, std::size_t);
using RenderMeshesFn = int (*)(const FalkanaVkVertexV1*, std::size_t, const std::uint16_t*, std::size_t, const FalkanaVkMeshV1*, std::size_t);
using CreateRenderTargetFn = int (*)(std::uint64_t, std::uint32_t, std::uint32_t);
using RenderToTargetFn = int (*)(std::uint64_t, const FalkanaVkSpriteV1*, std::size_t);
using DestroyRenderTargetFn = int (*)(std::uint64_t);
using VoidFn = void (*)();

FalkanaVkDiagnosticsV1 gDiag{
    FALKANA_VK_BRIDGE_ABI_V1, sizeof(FalkanaVkDiagnosticsV1), 0, 0, {}, {}, {}, {}
};
std::atomic<bool> gRequested{false};
std::atomic<bool> gInitialized{false};
void* gBackendHandle = nullptr;
BackendGetFn gBackendGet = nullptr;
PrepareDeviceFn gPrepareDevice = nullptr;
StartFn gStart = nullptr;
SurfaceFn gSurfaceChanged = nullptr;
UploadTextureFn gUploadTexture = nullptr;
LoadSpriteShadersFn gLoadSpriteShaders = nullptr;
CompileGlslFn gCompileGlsl = nullptr;
RegisterCustomShaderFn gRegisterCustomShader = nullptr;
RenderSpritesFn gRenderSprites = nullptr;
RenderDrawsFn gRenderDraws = nullptr;
RenderMeshesFn gRenderMeshes = nullptr;
CreateRenderTargetFn gCreateRenderTarget = nullptr;
RenderToTargetFn gRenderToTarget = nullptr;
DestroyRenderTargetFn gDestroyRenderTarget = nullptr;
VoidFn gPause = nullptr;
VoidFn gResume = nullptr;
VoidFn gStop = nullptr;

std::string libraryDirectory() {
    Dl_info info{};
    if (!dladdr(reinterpret_cast<void*>(&libraryDirectory), &info) || !info.dli_fname)
        return {};
    std::string path(info.dli_fname);
    const auto slash = path.find_last_of('/');
    return slash == std::string::npos ? std::string{} : path.substr(0, slash);
}

std::string packageName() {
    FILE* file = std::fopen("/proc/self/cmdline", "rb");
    if (!file) return {};
    char value[256]{};
    const auto count = std::fread(value, 1, sizeof(value) - 1, file);
    std::fclose(file);
    if (!count) return {};
    std::string package(value, count);
    const auto terminator = package.find('\0');
    if (terminator != std::string::npos) package.resize(terminator);
    return package;
}

bool persistStartupRequest(bool enabled) {
    const auto package = packageName();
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

bool startupRequested() {
    const auto package = packageName();
    if (package.empty()) return false;
    const std::string path = "/data/user/0/" + package + "/files/falkana-vulkan-startup-request";
    FILE* file = std::fopen(path.c_str(), "rb");
    if (!file) return false;
    char value = 0;
    const bool enabled = std::fread(&value, 1, 1, file) == 1 && value == '1';
    std::fclose(file);
    return enabled;
}

void setError(const char* message) {
    gDiag.flags |= FALKANA_VK_INIT_FAILED;
    std::snprintf(gDiag.last_error, sizeof(gDiag.last_error), "%s", message ? message : "unknown");
    LOGE("VULKAN_EARLY_BRIDGE=FAIL %s", gDiag.last_error);
}

template <typename T>
bool resolve(T& out, const char* name) {
    out = reinterpret_cast<T>(dlsym(gBackendHandle, name));
    if (!out) {
        char error[256]{};
        std::snprintf(error, sizeof(error), "backend missing export: %s", name);
        setError(error);
        return false;
    }
    return true;
}

bool loadBackend() {
    const auto directory = libraryDirectory();
    if (directory.empty()) {
        setError("cannot locate early bridge library directory");
        return false;
    }
    const auto path = directory + "/libfalkana_vulkan_backend.so";
    gBackendHandle = dlopen(path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!gBackendHandle) {
        setError(dlerror());
        return false;
    }
    std::snprintf(gDiag.backend_path, sizeof(gDiag.backend_path), "%s", path.c_str());
    if (!resolve(gBackendGet, "falkana_vk_get_diagnostics_v1") ||
        !resolve(gPrepareDevice, "falkana_vk_backend_prepare_device_v1") ||
        !resolve(gStart, "falkana_vk_backend_start_v1") ||
        !resolve(gSurfaceChanged, "falkana_vk_backend_surface_changed_v1") ||
        !resolve(gUploadTexture, "falkana_vk_backend_upload_rgba8_texture_v1") ||
        !resolve(gLoadSpriteShaders, "falkana_vk_backend_load_sprite_shaders_v1") ||
        !resolve(gCompileGlsl, "falkana_vk_backend_compile_glsl_to_spirv_v1") ||
        !resolve(gRegisterCustomShader, "falkana_vk_backend_register_custom_shader_v1") ||
        !resolve(gRenderSprites, "falkana_vk_backend_render_sprites_v1") ||
        !resolve(gRenderDraws, "falkana_vk_backend_render_draws_v1") ||
        !resolve(gRenderMeshes, "falkana_vk_backend_render_meshes_v1") ||
        !resolve(gCreateRenderTarget, "falkana_vk_backend_create_render_target_v1") ||
        !resolve(gRenderToTarget, "falkana_vk_backend_render_to_target_v1") ||
        !resolve(gDestroyRenderTarget, "falkana_vk_backend_destroy_render_target_v1") ||
        !resolve(gPause, "falkana_vk_backend_pause_v1") ||
        !resolve(gResume, "falkana_vk_backend_resume_v1") ||
        !resolve(gStop, "falkana_vk_backend_stop_v1")) {
        dlclose(gBackendHandle);
        gBackendHandle = nullptr;
        return false;
    }
    gDiag.flags |= FALKANA_VK_BACKEND_LOADED;
    LOGI("VULKAN_EARLY_BRIDGE=BACKEND_LOADED path=%s", path.c_str());
    return true;
}
} // namespace

extern "C" __attribute__((visibility("default")))
int falkana_vk_bootstrap_init_v1() {
    bool expected = false;
    if (!gInitialized.compare_exchange_strong(expected, true, std::memory_order_acq_rel))
        return (gDiag.flags & FALKANA_VK_INIT_FAILED) == 0 ? 1 : 0;

    gRequested.store(startupRequested(), std::memory_order_release);
    gDiag.flags |= FALKANA_VK_BOOTSTRAP_LOADED;
    LOGI("VULKAN_EARLY_BRIDGE=LOADED request=%s", gRequested.load() ? "ON" : "OFF");

    if (gRequested.load() && !loadBackend()) {
        gRequested.store(false, std::memory_order_release);
        return 0;
    }
    return 1;
}

extern "C" __attribute__((visibility("default")))
const FalkanaVkDiagnosticsV1* falkana_vk_get_diagnostics_v1() {
    if (gBackendGet) {
        const auto* backend = gBackendGet();
        if (backend && backend->abi_version == FALKANA_VK_BRIDGE_ABI_V1 &&
            backend->struct_size >= sizeof(FalkanaVkDiagnosticsV1)) {
            const auto bootstrapFlags = gDiag.flags & FALKANA_VK_BOOTSTRAP_LOADED;
            gDiag = *backend;
            gDiag.flags |= bootstrapFlags | FALKANA_VK_BACKEND_LOADED;
        }
    }
    return &gDiag;
}

extern "C" __attribute__((visibility("default")))
int falkana_vk_set_startup_request_v1(std::uint32_t enabled) {
    const bool ok = persistStartupRequest(enabled != 0);
    LOGI("VULKAN_STARTUP_REQUEST_PERSIST=%s value=%s applies_after=FULL_RESTART",
         ok ? "PASS" : "FAIL", enabled ? "ON" : "OFF");
    return ok ? 1 : 0;
}

extern "C" __attribute__((visibility("default")))
int falkana_vk_startup_requested_v1() {
    return gRequested.load(std::memory_order_acquire) ? 1 : 0;
}

extern "C" __attribute__((visibility("default")))
int falkana_vk_prepare_device_v1() {
    if (!gRequested.load(std::memory_order_acquire) || !gPrepareDevice) return 0;
    return gPrepareDevice();
}

extern "C" __attribute__((visibility("default")))
int falkana_vk_start_v1(void* window, std::uint32_t width, std::uint32_t height) {
    if (!gRequested.load(std::memory_order_acquire) || !gStart) return 0;
    return gStart(window, width, height);
}

extern "C" __attribute__((visibility("default")))
void falkana_vk_surface_changed_v1(void* window, std::uint32_t width, std::uint32_t height) {
    if (gSurfaceChanged) gSurfaceChanged(window, width, height);
}

extern "C" __attribute__((visibility("default")))
extern "C" __attribute__((visibility("default")))
int falkana_vk_compile_glsl_to_spirv_v1(std::uint32_t stage, const char* source,
    std::size_t sourceSize, void* output, std::size_t outputCapacity,
    std::size_t* requiredSize, char* errorMessage, std::size_t errorCapacity) {
    if (!gRequested.load(std::memory_order_acquire) || !gCompileGlsl) return 0;
    return gCompileGlsl(stage, source, sourceSize, output, outputCapacity,
        requiredSize, errorMessage, errorCapacity);
}

extern "C" __attribute__((visibility("default")))
int falkana_vk_register_custom_shader_v1(std::uint64_t programId,
    const void* vertexBytes, std::size_t vertexSize,
    const void* fragmentBytes, std::size_t fragmentSize) {
    if (!gRequested.load(std::memory_order_acquire) || !gRegisterCustomShader) return 0;
    return gRegisterCustomShader(programId, vertexBytes, vertexSize, fragmentBytes, fragmentSize);
}

extern "C" __attribute__((visibility("default")))
int falkana_vk_load_sprite_shaders_v1(const void* vertexBytes, std::size_t vertexSize,
    const void* fragmentBytes, std::size_t fragmentSize) {
    if (!gRequested.load(std::memory_order_acquire) || !gLoadSpriteShaders) return 0;
    return gLoadSpriteShaders(vertexBytes, vertexSize, fragmentBytes, fragmentSize);
}

extern "C" __attribute__((visibility("default")))
int falkana_vk_render_sprites_v1(const FalkanaVkSpriteV1* sprites, std::size_t count) {
    if (!gRequested.load(std::memory_order_acquire) || !gRenderSprites) return 0;
    return gRenderSprites(sprites, count);
}

extern "C" __attribute__((visibility("default")))
int falkana_vk_render_draws_v1(const FalkanaVkSpriteV1* draws, std::size_t count) {
    if (!gRequested.load(std::memory_order_acquire) || !gRenderDraws) return 0;
    return gRenderDraws(draws, count);
}


extern "C" __attribute__((visibility("default")))
int falkana_vk_render_meshes_v1(const FalkanaVkVertexV1* vertices, std::size_t vertexCount,
    const std::uint16_t* indices, std::size_t indexCount,
    const FalkanaVkMeshV1* meshes, std::size_t meshCount) {
    if (!gRequested.load(std::memory_order_acquire) || !gRenderMeshes) return 0;
    return gRenderMeshes(vertices, vertexCount, indices, indexCount, meshes, meshCount);
}

extern "C" __attribute__((visibility("default")))
int falkana_vk_create_render_target_v1(std::uint64_t generation, std::uint32_t width, std::uint32_t height) {
    if (!gRequested.load(std::memory_order_acquire) || !gCreateRenderTarget) return 0;
    return gCreateRenderTarget(generation, width, height);
}
extern "C" __attribute__((visibility("default")))
int falkana_vk_render_to_target_v1(std::uint64_t generation, const FalkanaVkSpriteV1* draws, std::size_t count) {
    if (!gRequested.load(std::memory_order_acquire) || !gRenderToTarget) return 0;
    return gRenderToTarget(generation, draws, count);
}
extern "C" __attribute__((visibility("default")))
int falkana_vk_destroy_render_target_v1(std::uint64_t generation) {
    if (!gRequested.load(std::memory_order_acquire) || !gDestroyRenderTarget) return 0;
    return gDestroyRenderTarget(generation);
}

extern "C" __attribute__((visibility("default")))
int falkana_vk_upload_rgba8_texture_v1(std::uint64_t generation, std::uint32_t width,
    std::uint32_t height, const void* pixels, std::size_t byteCount) {
    if (!gRequested.load(std::memory_order_acquire) || !gUploadTexture) return 0;
    return gUploadTexture(generation, width, height, pixels, byteCount);
}

extern "C" __attribute__((visibility("default")))
void falkana_vk_pause_v1() { if (gPause) gPause(); }

extern "C" __attribute__((visibility("default")))
void falkana_vk_resume_v1() { if (gResume) gResume(); }

extern "C" __attribute__((visibility("default")))
void falkana_vk_stop_v1() { if (gStop) gStop(); }

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM*, void*) {
    (void)falkana_vk_bootstrap_init_v1();
    return JNI_VERSION_1_6;
}
