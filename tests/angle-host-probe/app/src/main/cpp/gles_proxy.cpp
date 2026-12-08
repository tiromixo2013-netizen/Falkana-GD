#include <GLES2/gl2.h>
#include <atomic>
#include <android/log.h>

#define TAG "FalkanaAngleProxy"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

namespace {
using GetStringFn = const GLubyte* (*)(GLenum);
std::atomic<GetStringFn> gGetString{nullptr};
}

extern "C" __attribute__((visibility("default")))
void angle_proxy_set_gl_get_string(void* fn) {
    gGetString.store(reinterpret_cast<GetStringFn>(fn), std::memory_order_release);
    LOGI("ANGLE_PROXY_TARGET_SET=%s", fn ? "1" : "0");
}

extern "C" __attribute__((visibility("default")))
void* angle_proxy_get_gl_get_string_target() {
    return reinterpret_cast<void*>(gGetString.load(std::memory_order_acquire));
}

extern "C" __attribute__((visibility("default")))
const GLubyte* glGetString(GLenum name) {
    auto fn = gGetString.load(std::memory_order_acquire);
    if (!fn) {
        LOGE("ANGLE_PROXY_GLGETSTRING_WITHOUT_TARGET");
        return nullptr;
    }
    return fn(name);
}
