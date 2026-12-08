#include <jni.h>
#include <GLES2/gl2.h>
#include <android/log.h>
#include <cstdio>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "FalkanaAngleProbe", __VA_ARGS__)

extern "C" JNIEXPORT jstring JNICALL
Java_org_falkana_angleprobe_ProbeActivity_nativeGlInfo(JNIEnv* env, jclass) {
    const auto* vendor = reinterpret_cast<const char*>(glGetString(GL_VENDOR));
    const auto* renderer = reinterpret_cast<const char*>(glGetString(GL_RENDERER));
    const auto* version = reinterpret_cast<const char*>(glGetString(GL_VERSION));
    LOGI("NATIVE_GL_VENDOR=%s", vendor ? vendor : "(null)");
    LOGI("NATIVE_GL_RENDERER=%s", renderer ? renderer : "(null)");
    LOGI("NATIVE_GL_VERSION=%s", version ? version : "(null)");
    char info[1024];
    std::snprintf(info, sizeof(info), "vendor=%s; renderer=%s; version=%s",
             vendor ? vendor : "(null)", renderer ? renderer : "(null)",
             version ? version : "(null)");
    return env->NewStringUTF(info);
}

extern "C" JNIEXPORT void JNICALL
Java_org_falkana_angleprobe_ProbeActivity_nativeRenderFrame(JNIEnv*, jclass) {
    glViewport(0, 0, 1, 1);
    glClearColor(0.08f, 0.18f, 0.32f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
}
