#include <GLES2/gl2.h>
#include <android/log.h>
#include <dlfcn.h>
#include <cstring>

#define TAG "FalkanaAngleProbe"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)

extern "C" __attribute__((visibility("default"))) int run_gles_dispatch_probe() {
    const GLubyte* renderer = glGetString(GL_RENDERER);
    Dl_info owner{};
    const bool hasOwner = dladdr(reinterpret_cast<void*>(glGetString), &owner) != 0;
    const char* path = hasOwner && owner.dli_fname ? owner.dli_fname : "unknown";
    const char* rendererText = renderer
        ? reinterpret_cast<const char*>(renderer) : "null";
    LOGI("GLES_IMPORT_PROBE_SYMBOL_OWNER=%s", path);
    LOGI("GLES_IMPORT_PROBE_RENDERER=%s", rendererText);
    const bool angleOwner = std::strstr(path, "libGLESv2_angle.so") != nullptr;
    const bool angleRenderer = std::strstr(rendererText, "ANGLE") != nullptr;
    return angleOwner && angleRenderer ? 1 : 0;
}
