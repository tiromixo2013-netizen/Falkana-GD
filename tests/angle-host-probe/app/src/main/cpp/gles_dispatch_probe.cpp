#include <GLES2/gl2.h>
#include <android/log.h>
#include <dlfcn.h>
#include <cstring>
#include <cstdio>
#include <cstddef>

#define TAG "FalkanaAngleProbe"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)

extern "C" __attribute__((visibility("default"))) int
run_gles_dispatch_probe(void* proxyHandle,
                        char* importPath, size_t importPathSize,
                        char* targetPath, size_t targetPathSize,
                        char* rendererOut, size_t rendererOutSize) {
    using GetTarget = void* (*)();
    auto getTarget = reinterpret_cast<GetTarget>(
        proxyHandle ? dlsym(proxyHandle, "angle_proxy_get_gl_get_string_target") : nullptr);

    const GLubyte* renderer = glGetString(GL_RENDERER);
    Dl_info importOwner{};
    Dl_info targetOwner{};
    const bool hasImportOwner =
        dladdr(reinterpret_cast<void*>(glGetString), &importOwner) != 0;
    void* target = getTarget ? getTarget() : nullptr;
    const bool hasTargetOwner = target && dladdr(target, &targetOwner) != 0;

    const char* importedFrom =
        hasImportOwner && importOwner.dli_fname ? importOwner.dli_fname : "unknown";
    const char* forwardedTo =
        hasTargetOwner && targetOwner.dli_fname ? targetOwner.dli_fname : "unknown";
    const char* rendererText = renderer
        ? reinterpret_cast<const char*>(renderer) : "null";

    if (importPath && importPathSize) std::snprintf(importPath, importPathSize, "%s", importedFrom);
    if (targetPath && targetPathSize) std::snprintf(targetPath, targetPathSize, "%s", forwardedTo);
    if (rendererOut && rendererOutSize) std::snprintf(rendererOut, rendererOutSize, "%s", rendererText);

    const bool proxyOwner = std::strstr(importedFrom, "libGLESv2.so") != nullptr &&
        std::strstr(importedFrom, "libGLESv2_angle.so") == nullptr;
    const bool angleTarget = std::strstr(forwardedTo, "libGLESv2_angle.so") != nullptr;
    const bool angleRenderer = std::strstr(rendererText, "ANGLE") != nullptr;
    const bool vulkanRenderer = std::strstr(rendererText, "Vulkan") != nullptr;

    LOGI("GLES_IMPORT_PROBE_SYMBOL_OWNER=%s", importedFrom);
    LOGI("GLES_IMPORT_PROBE_TARGET_OWNER=%s", forwardedTo);
    LOGI("GLES_IMPORT_PROBE_RENDERER=%s", rendererText);
    LOGI("GLES_IMPORT_PROBE_PROXY_OWNER=%s", proxyOwner ? "PASS" : "FAIL");
    LOGI("GLES_IMPORT_PROBE_ANGLE_TARGET=%s", angleTarget ? "PASS" : "FAIL");
    LOGI("GLES_IMPORT_PROBE_ANGLE_RENDERER=%s", angleRenderer ? "PASS" : "FAIL");
    LOGI("GLES_IMPORT_PROBE_VULKAN_RENDERER=%s", vulkanRenderer ? "PASS" : "FAIL");

    return proxyOwner && angleTarget && angleRenderer && vulkanRenderer ? 1 : 0;
}
