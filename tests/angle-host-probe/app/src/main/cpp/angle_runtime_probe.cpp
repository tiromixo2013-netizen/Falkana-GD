#include <jni.h>
#include <android/native_window.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <EGL/egl.h>
#include <EGL/eglext.h>
#include <GLES2/gl2.h>
#include <dlfcn.h>
#include <algorithm>
#include <atomic>
#include <chrono>
#include <mutex>
#include <string>
#include <thread>

#define TAG "FalkanaAngleProbe"
#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, TAG, __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, TAG, __VA_ARGS__)

namespace {
constexpr EGLint EGL_PLATFORM_ANGLE_ANGLE_VALUE = 0x3202;
constexpr EGLint EGL_PLATFORM_ANGLE_TYPE_ANGLE_VALUE = 0x3203;
constexpr EGLint EGL_PLATFORM_ANGLE_TYPE_VULKAN_ANGLE_VALUE = 0x3450;

struct AngleRuntime {
    void* eglLib = nullptr;
    void* glesLib = nullptr;
    void* dispatchProbeLib = nullptr;
    void* proxyLib = nullptr;
    std::string libraryDir;
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLContext context = EGL_NO_CONTEXT;
    EGLSurface surface = EGL_NO_SURFACE;
    ANativeWindow* window = nullptr;
    std::thread thread;
    std::atomic<bool> running{false};
    std::atomic<int> width{1};
    std::atomic<int> height{1};
    std::mutex lock;

    decltype(&eglInitialize) initialize = nullptr;
    decltype(&eglChooseConfig) chooseConfig = nullptr;
    decltype(&eglCreateContext) createContext = nullptr;
    decltype(&eglCreateWindowSurface) createWindowSurface = nullptr;
    decltype(&eglMakeCurrent) makeCurrent = nullptr;
    decltype(&eglSwapBuffers) swapBuffers = nullptr;
    decltype(&eglDestroyContext) destroyContext = nullptr;
    decltype(&eglDestroySurface) destroySurface = nullptr;
    decltype(&eglTerminate) terminate = nullptr;
    decltype(&eglGetError) getError = nullptr;
    decltype(&eglQueryString) queryString = nullptr;
    decltype(&eglGetProcAddress) getProcAddress = nullptr;
    PFNEGLGETPLATFORMDISPLAYEXTPROC getPlatformDisplay = nullptr;

    const GLubyte* (*glGetString)(GLenum) = nullptr;
    void (*glViewport)(GLint, GLint, GLsizei, GLsizei) = nullptr;
    void (*glClearColor)(GLfloat, GLfloat, GLfloat, GLfloat) = nullptr;
    void (*glClear)(GLbitfield) = nullptr;
};
AngleRuntime g;

template <typename T> bool loadSymbol(void* handle, const char* name, T* out) {
    *out = reinterpret_cast<T>(dlsym(handle, name));
    if (!*out) LOGE("Missing ANGLE symbol: %s", name);
    return *out != nullptr;
}

bool loadRuntime(const char* directory) {
    g.libraryDir = directory;
    const std::string eglPath = std::string(directory) + "/libEGL_angle.so";
    const std::string glPath = std::string(directory) + "/libGLESv2_angle.so";
    // Load GLES first because libEGL_angle may declare it as a DT_NEEDED dependency.
    // useLegacyPackaging=true ensures both sibling DSOs exist in nativeLibraryDir.
    g.glesLib = dlopen(glPath.c_str(), RTLD_NOW | RTLD_GLOBAL);
    const char* glesError = g.glesLib ? nullptr : dlerror();
    g.eglLib = dlopen(eglPath.c_str(), RTLD_NOW | RTLD_LOCAL);
    const char* eglError = g.eglLib ? nullptr : dlerror();
    if (!g.eglLib || !g.glesLib) {
        LOGE("ANGLE libraries unavailable: EGL=%s GLES=%s",
             g.eglLib ? "loaded" : (eglError ? eglError : "unknown dlopen error"),
             g.glesLib ? "loaded" : (glesError ? glesError : "unknown dlopen error"));
        return false;
    }
#define LOAD_EGL(member, symbol) if (!loadSymbol(g.eglLib, symbol, &g.member)) return false
    LOAD_EGL(initialize, "eglInitialize");
    LOAD_EGL(chooseConfig, "eglChooseConfig");
    LOAD_EGL(createContext, "eglCreateContext");
    LOAD_EGL(createWindowSurface, "eglCreateWindowSurface");
    LOAD_EGL(makeCurrent, "eglMakeCurrent");
    LOAD_EGL(swapBuffers, "eglSwapBuffers");
    LOAD_EGL(destroyContext, "eglDestroyContext");
    LOAD_EGL(destroySurface, "eglDestroySurface");
    LOAD_EGL(terminate, "eglTerminate");
    LOAD_EGL(getError, "eglGetError");
    LOAD_EGL(queryString, "eglQueryString");
    LOAD_EGL(getProcAddress, "eglGetProcAddress");
#undef LOAD_EGL
    auto getPlatform = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(
        g.getProcAddress("eglGetPlatformDisplayEXT"));
    g.getPlatformDisplay = getPlatform;
    if (!g.getPlatformDisplay) {
        LOGE("ANGLE eglGetPlatformDisplayEXT is unavailable");
        return false;
    }
#define LOAD_GL(member, symbol) if (!loadSymbol(g.glesLib, symbol, &g.member)) return false
    LOAD_GL(glGetString, "glGetString");
    LOAD_GL(glViewport, "glViewport");
    LOAD_GL(glClearColor, "glClearColor");
    LOAD_GL(glClear, "glClear");
#undef LOAD_GL
    return true;
}

void destroyEgl() {
    if (g.display != EGL_NO_DISPLAY) {
        if (g.makeCurrent) g.makeCurrent(g.display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (g.surface != EGL_NO_SURFACE && g.destroySurface) g.destroySurface(g.display, g.surface);
        if (g.context != EGL_NO_CONTEXT && g.destroyContext) g.destroyContext(g.display, g.context);
        if (g.terminate) g.terminate(g.display);
    }
    g.display = EGL_NO_DISPLAY;
    g.surface = EGL_NO_SURFACE;
    g.context = EGL_NO_CONTEXT;
}

void renderLoop() {
    const EGLint displayAttrs[] = {
        EGL_PLATFORM_ANGLE_TYPE_ANGLE_VALUE, EGL_PLATFORM_ANGLE_TYPE_VULKAN_ANGLE_VALUE,
        EGL_NONE
    };
    g.display = g.getPlatformDisplay(EGL_PLATFORM_ANGLE_ANGLE_VALUE,
                                    EGL_DEFAULT_DISPLAY, displayAttrs);
    if (g.display == EGL_NO_DISPLAY) {
        LOGE("ANGLE Vulkan eglGetPlatformDisplayEXT failed: 0x%x", g.getError());
        g.running = false;
        return;
    }
    EGLint major = 0, minor = 0;
    if (!g.initialize(g.display, &major, &minor)) {
        LOGE("ANGLE eglInitialize failed: 0x%x", g.getError());
        g.running = false;
        return;
    }
    LOGI("ANGLE_EGL_VERSION=%d.%d", major, minor);
    LOGI("ANGLE_EGL_VENDOR=%s", g.queryString(g.display, EGL_VENDOR));
    LOGI("ANGLE_EGL_EXTENSIONS=%s", g.queryString(g.display, EGL_EXTENSIONS));

    const EGLint configAttrs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 16, EGL_STENCIL_SIZE, 8, EGL_NONE
    };
    EGLConfig config = nullptr;
    EGLint count = 0;
    if (!g.chooseConfig(g.display, configAttrs, &config, 1, &count) || count < 1) {
        LOGE("ANGLE eglChooseConfig failed: 0x%x", g.getError());
        destroyEgl(); g.running = false; return;
    }
    const EGLint contextAttrs[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    g.context = g.createContext(g.display, config, EGL_NO_CONTEXT, contextAttrs);
    g.surface = g.createWindowSurface(g.display, config,
                                      reinterpret_cast<EGLNativeWindowType>(g.window), nullptr);
    if (g.context == EGL_NO_CONTEXT || g.surface == EGL_NO_SURFACE ||
        !g.makeCurrent(g.display, g.surface, g.surface, g.context)) {
        LOGE("ANGLE context/surface/makeCurrent failed: 0x%x", g.getError());
        destroyEgl(); g.running = false; return;
    }
    LOGI("ANGLE_GL_VENDOR=%s", g.glGetString(GL_VENDOR));
    LOGI("ANGLE_GL_RENDERER=%s", g.glGetString(GL_RENDERER));
    LOGI("ANGLE_GL_VERSION=%s", g.glGetString(GL_VERSION));
    LOGI("ANGLE_VULKAN_CONTEXT_READY=1");

    // Verify that a separate DSO with DT_NEEDED=libGLESv2.so binds its GLES
    // import to the already-global ANGLE implementation, not the system driver.
    const std::string proxyPath = g.libraryDir + "/libGLESv2.so";
    g.proxyLib = dlopen(proxyPath.c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (!g.proxyLib) {
        LOGE("ANGLE_GLES_PROXY_LOAD=FAIL reason=%s", dlerror());
    } else {
        using SetGetString = void (*)(void*);
        auto setGetString = reinterpret_cast<SetGetString>(
            dlsym(g.proxyLib, "angle_proxy_set_gl_get_string"));
        auto angleGetString = dlsym(g.glesLib, "glGetString");
        if (!setGetString || !angleGetString) {
            LOGE("ANGLE_GLES_PROXY_INIT=FAIL setter=%p target=%p", setGetString, angleGetString);
        } else {
            setGetString(angleGetString);
            LOGI("ANGLE_GLES_PROXY_LOAD=PASS");
        }
    }

    const std::string dispatchPath = g.libraryDir + "/libgles_dispatch_probe.so";
    g.dispatchProbeLib = dlopen(dispatchPath.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!g.dispatchProbeLib) {
        LOGE("GLES_IMPORT_PROBE_LOAD_FAILED=%s", dlerror());
    } else {
        using DispatchProbe = int (*)();
        auto runProbe = reinterpret_cast<DispatchProbe>(
            dlsym(g.dispatchProbeLib, "run_gles_dispatch_probe"));
        const int passed = runProbe ? runProbe() : 0;
        LOGI("ANGLE_GLES_IMPORT_INTERPOSITION=%s", passed == 1 ? "PASS" : "FAIL");
    }

    while (g.running.load()) {
        const int w = g.width.load(), h = g.height.load();
        g.glViewport(0, 0, w > 0 ? w : 1, h > 0 ? h : 1);
        g.glClearColor(0.07f, 0.15f, 0.27f, 1.0f);
        g.glClear(GL_COLOR_BUFFER_BIT);
        if (!g.swapBuffers(g.display, g.surface)) {
            LOGE("ANGLE eglSwapBuffers failed: 0x%x", g.getError());
            break;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    destroyEgl();
    g.running = false;
}
} // namespace

extern "C" JNIEXPORT jboolean JNICALL
Java_org_falkana_angleprobe_ProbeActivity_nativeStartAngle(JNIEnv* env, jclass,
                                                            jobject surface, jstring libDir) {
    std::lock_guard<std::mutex> guard(g.lock);
    if (g.running.load()) return JNI_TRUE;
    const char* dir = env->GetStringUTFChars(libDir, nullptr);
    const bool loaded = loadRuntime(dir);
    env->ReleaseStringUTFChars(libDir, dir);
    if (!loaded) return JNI_FALSE;
    g.window = ANativeWindow_fromSurface(env, surface);
    if (!g.window) { LOGE("ANativeWindow_fromSurface failed"); return JNI_FALSE; }
    g.width = std::max(1, ANativeWindow_getWidth(g.window));
    g.height = std::max(1, ANativeWindow_getHeight(g.window));
    g.running = true;
    g.thread = std::thread(renderLoop);
    return JNI_TRUE;
}

extern "C" JNIEXPORT void JNICALL
Java_org_falkana_angleprobe_ProbeActivity_nativeResizeAngle(JNIEnv*, jclass, jint w, jint h) {
    g.width = std::max(1, static_cast<int>(w));
    g.height = std::max(1, static_cast<int>(h));
}

extern "C" JNIEXPORT void JNICALL
Java_org_falkana_angleprobe_ProbeActivity_nativeStopAngle(JNIEnv*, jclass) {
    std::lock_guard<std::mutex> guard(g.lock);
    g.running = false;
    if (g.thread.joinable()) g.thread.join();
    if (g.window) { ANativeWindow_release(g.window); g.window = nullptr; }
    if (g.dispatchProbeLib) { dlclose(g.dispatchProbeLib); g.dispatchProbeLib = nullptr; }
    if (g.proxyLib) { dlclose(g.proxyLib); g.proxyLib = nullptr; }
    if (g.glesLib) { dlclose(g.glesLib); g.glesLib = nullptr; }
    if (g.eglLib) { dlclose(g.eglLib); g.eglLib = nullptr; }
}
