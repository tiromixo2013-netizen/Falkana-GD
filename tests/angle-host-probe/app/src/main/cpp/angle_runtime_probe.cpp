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
#include <cstdio>
#include <cstring>
#include <deque>
#include <vector>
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
    void* cocosLib = nullptr;
    JavaVM* javaVm = nullptr;
    jobject activity = nullptr;
    jclass rendererClass = nullptr;
    std::string libraryDir;
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLContext context = EGL_NO_CONTEXT;
    EGLSurface surface = EGL_NO_SURFACE;
    ANativeWindow* window = nullptr;
    std::thread thread;
    std::atomic<bool> running{false};
    std::atomic<int> lifecycle{0};
    std::atomic<int> width{1};
    std::atomic<int> height{1};
    std::mutex lock;

    decltype(&eglInitialize) initialize = nullptr;
    decltype(&eglChooseConfig) chooseConfig = nullptr;
    decltype(&eglCreateContext) createContext = nullptr;
    decltype(&eglCreateWindowSurface) createWindowSurface = nullptr;
    decltype(&eglMakeCurrent) makeCurrent = nullptr;
    decltype(&eglSwapBuffers) swapBuffers = nullptr;
    decltype(&eglSwapInterval) swapInterval = nullptr;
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
std::string gReportPath;
std::mutex gReportLock;
struct TouchEvent { int action; std::vector<jint> ids; std::vector<jfloat> xs,ys; double timestamp; };
std::mutex gTouchLock; std::deque<TouchEvent> gTouchQueue;

void report(const char* key, const char* value) {
    std::lock_guard<std::mutex> guard(gReportLock);
    if (gReportPath.empty()) return;
    FILE* fp = std::fopen(gReportPath.c_str(), "a");
    if (!fp) return;
    std::fprintf(fp, "%s=%s\n", key, value ? value : "(null)");
    std::fflush(fp);
    std::fclose(fp);
}
void reportInt(const char* key, int value) {
    char buffer[32]; std::snprintf(buffer, sizeof(buffer), "%d", value); report(key, buffer);
}

template <typename T> bool loadSymbol(void* handle, const char* name, T* out) {
    *out = reinterpret_cast<T>(dlsym(handle, name));
    if (!*out) LOGE("Missing ANGLE symbol: %s", name);
    return *out != nullptr;
}

bool loadRuntime(const char* directory) {
    g.libraryDir = directory;
    const std::string eglPath = std::string(directory) + "/libEGL_angle.so";
    const std::string glPath = std::string(directory) + "/libGLESv2_angle.so";
    const std::string proxyPath = std::string(directory) + "/libGLESv2.so";
    g.proxyLib = dlopen(proxyPath.c_str(), RTLD_NOW | RTLD_GLOBAL);
    if (!g.proxyLib) {
        const char* error = dlerror();
        report("ANGLE_GLES_PROXY_LOAD", error ? error : "FAILED");
        LOGE("ANGLE_GLES_PROXY_LOAD=FAIL reason=%s", error ? error : "unknown");
        return false;
    }
    report("ANGLE_GLES_PROXY_LOAD", "PASS");
    LOGI("ANGLE_GLES_PROXY_LOAD=PASS");

    g.glesLib = dlopen(glPath.c_str(), RTLD_NOW | RTLD_GLOBAL);
    const char* glesError = g.glesLib ? nullptr : dlerror();
    g.eglLib = dlopen(eglPath.c_str(), RTLD_NOW | RTLD_LOCAL);
    const char* eglError = g.eglLib ? nullptr : dlerror();
    if (!g.eglLib || !g.glesLib) {
        report("ANGLE_EGL_LIBRARY", g.eglLib ? "LOADED" : (eglError ? eglError : "LOAD_FAILED"));
        report("ANGLE_GLES_LIBRARY", g.glesLib ? "LOADED" : (glesError ? glesError : "LOAD_FAILED"));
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
    LOAD_EGL(swapInterval, "eglSwapInterval");
    LOAD_EGL(destroyContext, "eglDestroyContext");
    LOAD_EGL(destroySurface, "eglDestroySurface");
    LOAD_EGL(terminate, "eglTerminate");
    LOAD_EGL(getError, "eglGetError");
    LOAD_EGL(queryString, "eglQueryString");
    LOAD_EGL(getProcAddress, "eglGetProcAddress");
#undef LOAD_EGL
    g.getPlatformDisplay = reinterpret_cast<PFNEGLGETPLATFORMDISPLAYEXTPROC>(
        g.getProcAddress("eglGetPlatformDisplayEXT"));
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
    g.display = g.getPlatformDisplay(EGL_PLATFORM_ANGLE_ANGLE_VALUE, EGL_DEFAULT_DISPLAY, displayAttrs);
    if (g.display == EGL_NO_DISPLAY) {
        char err[32]; std::snprintf(err, sizeof(err), "0x%x", g.getError()); report("EGL_GET_PLATFORM_DISPLAY", err);
        g.running = false; return;
    }
    EGLint major = 0, minor = 0;
    if (!g.initialize(g.display, &major, &minor)) {
        char err[32]; std::snprintf(err, sizeof(err), "0x%x", g.getError()); report("EGL_INITIALIZE", err);
        g.running = false; return;
    }
    char eglVersion[32]; std::snprintf(eglVersion, sizeof(eglVersion), "%d.%d", major, minor);
    report("ANGLE_EGL_VERSION", eglVersion);
    report("ANGLE_EGL_VENDOR", g.queryString(g.display, EGL_VENDOR));
    report("ANGLE_EGL_EXTENSIONS", g.queryString(g.display, EGL_EXTENSIONS));

    const EGLint configAttrs[] = {
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT, EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_DEPTH_SIZE, 16, EGL_STENCIL_SIZE, 8, EGL_NONE
    };
    EGLConfig config = nullptr; EGLint count = 0;
    if (!g.chooseConfig(g.display, configAttrs, &config, 1, &count) || count < 1) {
        char err[32]; std::snprintf(err, sizeof(err), "0x%x", g.getError()); report("EGL_CHOOSE_CONFIG", err);
        destroyEgl(); g.running = false; return;
    }
    const EGLint contextAttrs[] = {EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE};
    g.context = g.createContext(g.display, config, EGL_NO_CONTEXT, contextAttrs);
    g.surface = g.createWindowSurface(g.display, config, reinterpret_cast<EGLNativeWindowType>(g.window), nullptr);
    if (g.context == EGL_NO_CONTEXT || g.surface == EGL_NO_SURFACE ||
        !g.makeCurrent(g.display, g.surface, g.surface, g.context)) {
        char err[32]; std::snprintf(err, sizeof(err), "0x%x", g.getError()); report("EGL_MAKE_CURRENT", err);
        destroyEgl(); g.running = false; return;
    }

    const bool swapIntervalEnabled = g.swapInterval(g.display, 1) == EGL_TRUE;
    report("EGL_SWAP_INTERVAL_1", swapIntervalEnabled ? "PASS" : "FAIL");
    report("ANGLE_GL_VENDOR", reinterpret_cast<const char*>(g.glGetString(GL_VENDOR)));
    report("ANGLE_GL_RENDERER", reinterpret_cast<const char*>(g.glGetString(GL_RENDERER)));
    report("ANGLE_GL_VERSION", reinterpret_cast<const char*>(g.glGetString(GL_VERSION)));
    report("ANGLE_VULKAN_CONTEXT_READY", "1");

    using InitProxy = int (*)(void*, void*);
    using ProxyCount = int (*)();
    auto initProxy = reinterpret_cast<InitProxy>(dlsym(g.proxyLib, "angle_proxy_initialize"));
    auto proxyCount = reinterpret_cast<ProxyCount>(dlsym(g.proxyLib, "angle_proxy_symbol_count"));
    const int expectedProxySymbols = proxyCount ? proxyCount() : -1;
    const int resolvedProxySymbols = initProxy
        ? initProxy(g.glesLib, reinterpret_cast<void*>(g.getProcAddress)) : -1;
    reportInt("ANGLE_GLES_PROXY_EXPECTED_SYMBOLS", expectedProxySymbols);
    reportInt("ANGLE_GLES_PROXY_RESOLVED_SYMBOLS", resolvedProxySymbols);
    if (!initProxy || resolvedProxySymbols != expectedProxySymbols || expectedProxySymbols != 84) {
        report("ANGLE_GLES_PROXY_INIT", "FAIL_MISSING_OR_UNRESOLVED_SYMBOLS");
        g.running = false;
        destroyEgl();
        return;
    }
    report("ANGLE_GLES_PROXY_INIT", "PASS");

    if (!g.rendererClass) {
        // Load via Java System.load so Android invokes JNI_OnLoad and Cocos stores
        // the real JavaVM. This deliberately does NOT invoke nativeInit/nativeRender.
        JNIEnv* callbackEnv = nullptr;
        bool detachCallbackThread = false;
        if (g.javaVm) {
            jint envStatus = g.javaVm->GetEnv(reinterpret_cast<void**>(&callbackEnv), JNI_VERSION_1_6);
            if (envStatus == JNI_EDETACHED &&
                g.javaVm->AttachCurrentThread(&callbackEnv, nullptr) == JNI_OK) {
                detachCallbackThread = true;
            } else if (envStatus != JNI_OK) {
                callbackEnv = nullptr;
            }
        }
        if (callbackEnv && g.activity) {
            jclass activityClass = callbackEnv->GetObjectClass(g.activity);
            jmethodID loadMethod = activityClass ? callbackEnv->GetMethodID(
                activityClass, "loadRetailCocosFromAngleThread", "(Ljava/lang/String;)V") : nullptr;
            const std::string cocosAbsolutePath = g.libraryDir + "/libcocos2dcpp.so";
            jstring javaPath = callbackEnv->NewStringUTF(cocosAbsolutePath.c_str());
            if (loadMethod && javaPath) {
                callbackEnv->CallVoidMethod(g.activity, loadMethod, javaPath);
                if (!callbackEnv->ExceptionCheck()) {
                    report("COCOS_SYSTEM_LOAD_STATUS", "PASS");
                    report("COCOS_JNI_ONLOAD_STATUS", "PASS");
                } else {
                    callbackEnv->ExceptionDescribe();
                    callbackEnv->ExceptionClear();
                    report("COCOS_SYSTEM_LOAD_STATUS", "FAIL_JAVA_EXCEPTION");
                    report("COCOS_JNI_ONLOAD_STATUS", "NOT_CONFIRMED");
                }
            } else {
                if (callbackEnv->ExceptionCheck()) callbackEnv->ExceptionClear();
                report("COCOS_SYSTEM_LOAD_STATUS", "FAIL_METHOD_LOOKUP");
                report("COCOS_JNI_ONLOAD_STATUS", "NOT_CONFIRMED");
            }
            if (javaPath) callbackEnv->DeleteLocalRef(javaPath);
            if (activityClass) callbackEnv->DeleteLocalRef(activityClass);
        } else {
            report("COCOS_SYSTEM_LOAD_STATUS", "FAIL_NO_JNI_ENV_OR_ACTIVITY");
            report("COCOS_JNI_ONLOAD_STATUS", "NOT_CONFIRMED");
        }
        if (detachCallbackThread) g.javaVm->DetachCurrentThread();
    } else {
        report("COCOS_SYSTEM_LOAD_STATUS", "PRELOADED_BY_GEOMETRYJUMP");
        report("COCOS_JNI_ONLOAD_STATUS", "PASS");
    }

    // Resolve the already-loaded retail Cocos DSO after ANGLE is current.
    bool cocosRelocationPass = false;
    const std::string cocosPath = g.libraryDir + "/libcocos2dcpp.so";
    g.cocosLib = dlopen(cocosPath.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!g.cocosLib) {
        const char* error = dlerror();
        report("COCOS_DLOPEN_STATUS", "FAIL");
        report("COCOS_DLOPEN_ERROR", error ? error : "unknown");
    } else {
        report("COCOS_DLOPEN_STATUS", "PASS");
        using ProxyCount = int (*)();
        using ProxyName = const char* (*)(unsigned);
        auto countFn = reinterpret_cast<ProxyCount>(dlsym(g.proxyLib, "angle_proxy_symbol_count"));
        auto nameFn = reinterpret_cast<ProxyName>(dlsym(g.proxyLib, "angle_proxy_symbol_name"));
        const int cocosExpected = countFn ? countFn() : -1;
        int cocosResolved = 0;
        int cocosProxyOwned = 0;
        char firstBadSymbol[160] = "none";
        char firstBadOwner[512] = "none";
        for (int i = 0; i < cocosExpected && nameFn; ++i) {
            const char* symbol = nameFn(static_cast<unsigned>(i));
            void* address = symbol ? dlsym(g.cocosLib, symbol) : nullptr;
            Dl_info info{};
            const bool hasOwner = address && dladdr(address, &info) != 0;
            const char* owner = hasOwner && info.dli_fname ? info.dli_fname : "unresolved";
            if (address) ++cocosResolved;
            if (address && std::strstr(owner, "libGLESv2.so") &&
                !std::strstr(owner, "libGLESv2_angle.so")) {
                ++cocosProxyOwned;
            } else if (std::strcmp(firstBadSymbol, "none") == 0) {
                std::snprintf(firstBadSymbol, sizeof(firstBadSymbol), "%s", symbol ? symbol : "(null)");
                std::snprintf(firstBadOwner, sizeof(firstBadOwner), "%s", owner);
            }
        }
        reportInt("COCOS_GLES_EXPECTED_SYMBOLS", cocosExpected);
        reportInt("COCOS_GLES_RESOLVED_SYMBOLS", cocosResolved);
        reportInt("COCOS_GLES_PROXY_OWNED_SYMBOLS", cocosProxyOwned);
        report("COCOS_GLES_FIRST_BAD_SYMBOL", firstBadSymbol);
        report("COCOS_GLES_FIRST_BAD_OWNER", firstBadOwner);
        if (cocosExpected == 84 && cocosResolved == 84 && cocosProxyOwned == 84) {
            report("COCOS_GLES_RELOCATION_OWNER", "PASS");
            cocosRelocationPass = true;
        } else {
            report("COCOS_GLES_RELOCATION_OWNER", "FAIL");
        }
    }

    if (g.rendererClass && !cocosRelocationPass) { report("COCOS_NATIVE_INIT_STATUS", "BLOCKED_GLES_RELOCATION"); g.running = false; destroyEgl(); return; }
    bool dispatchPass = false;
    const std::string dispatchPath = g.libraryDir + "/libgles_dispatch_probe.so";
    g.dispatchProbeLib = dlopen(dispatchPath.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!g.dispatchProbeLib) {
        const char* error = dlerror();
        report("GLES_IMPORT_PROBE_LOAD", error ? error : "FAILED");
    } else {
        using DispatchProbe = int (*)(void*, char*, size_t, char*, size_t, char*, size_t);
        auto runProbe = reinterpret_cast<DispatchProbe>(dlsym(g.dispatchProbeLib, "run_gles_dispatch_probe"));
        char importOwner[512] = "unknown", targetOwner[512] = "unknown", renderer[512] = "unknown";
        const int passed = runProbe ? runProbe(g.proxyLib, importOwner, sizeof(importOwner),
            targetOwner, sizeof(targetOwner), renderer, sizeof(renderer)) : 0;
        report("GLES_IMPORT_PROBE_SYMBOL_OWNER", importOwner);
        report("GLES_IMPORT_PROBE_TARGET_OWNER", targetOwner);
        report("GLES_IMPORT_PROBE_RENDERER", renderer);
        report("GLES_IMPORT_PROBE_PROXY_OWNER", std::strstr(importOwner, "libGLESv2.so") ? "PASS" : "FAIL");
        report("GLES_IMPORT_PROBE_ANGLE_TARGET", std::strstr(targetOwner, "libGLESv2_angle.so") ? "PASS" : "FAIL");
        report("ANGLE_GLES_IMPORT_INTERPOSITION", passed == 1 ? "PASS" : "FAIL");
        dispatchPass = (passed == 1);
    }

    if (g.rendererClass && !dispatchPass) { report("COCOS_NATIVE_INIT_STATUS", "BLOCKED_GLES_INTERPOSITION"); g.running = false; destroyEgl(); return; }
    JNIEnv* gameEnv = nullptr;
    bool detachGameThread = false;
    jmethodID nativeInitMethod = nullptr, nativeRenderMethod = nullptr, nativePauseMethod = nullptr, nativeResumeMethod = nullptr;
    jmethodID touchBegin = nullptr, touchMove = nullptr, touchEnd = nullptr, touchCancel = nullptr;
    if (g.rendererClass) {
        if (!g.javaVm) { report("COCOS_NATIVE_INIT_STATUS", "FAIL_NO_JAVA_VM"); g.running = false; destroyEgl(); return; }
        jint status = g.javaVm->GetEnv(reinterpret_cast<void**>(&gameEnv), JNI_VERSION_1_6);
        if (status == JNI_EDETACHED && g.javaVm->AttachCurrentThread(&gameEnv, nullptr) == JNI_OK) detachGameThread = true;
        else if (status != JNI_OK) gameEnv = nullptr;
        if (!gameEnv) { report("COCOS_NATIVE_INIT_STATUS", "FAIL_ATTACH_RENDER_THREAD"); g.running = false; destroyEgl(); return; }
        nativeInitMethod = gameEnv->GetStaticMethodID(g.rendererClass, "nativeInit", "(II)V");
        nativeRenderMethod = gameEnv->GetStaticMethodID(g.rendererClass, "nativeRender", "()V");
        nativePauseMethod = gameEnv->GetStaticMethodID(g.rendererClass, "nativeOnPause", "()V");
        nativeResumeMethod = gameEnv->GetStaticMethodID(g.rendererClass, "nativeOnResume", "()V");
        touchBegin = gameEnv->GetStaticMethodID(g.rendererClass, "nativeTouchesBegin", "(IFFD)V");
        touchMove = gameEnv->GetStaticMethodID(g.rendererClass, "nativeTouchesMove", "([I[F[FD)V");
        touchEnd = gameEnv->GetStaticMethodID(g.rendererClass, "nativeTouchesEnd", "(IFFD)V");
        touchCancel = gameEnv->GetStaticMethodID(g.rendererClass, "nativeTouchesCancel", "([I[F[FD)V");
        if (!nativeInitMethod || !nativeRenderMethod || !nativePauseMethod || !nativeResumeMethod || !touchBegin || !touchMove || !touchEnd || !touchCancel || gameEnv->ExceptionCheck()) {
            if (gameEnv->ExceptionCheck()) { gameEnv->ExceptionDescribe(); gameEnv->ExceptionClear(); }
            report("COCOS_NATIVE_INIT_STATUS", "FAIL_JNI_METHOD_LOOKUP");
            if (detachGameThread) g.javaVm->DetachCurrentThread();
            g.running = false; destroyEgl(); return;
        }
        gameEnv->CallStaticVoidMethod(g.rendererClass, nativeInitMethod, g.width.load(), g.height.load());
        if (gameEnv->ExceptionCheck()) {
            gameEnv->ExceptionDescribe(); gameEnv->ExceptionClear();
            report("COCOS_NATIVE_INIT_STATUS", "FAIL_JAVA_EXCEPTION");
            if (detachGameThread) g.javaVm->DetachCurrentThread();
            g.running = false; destroyEgl(); return;
        }
        report("COCOS_NATIVE_INIT_STATUS", "PASS");
    }
    report("RENDER_LOOP_STATUS", "STARTED");
    report("EGL_SWAP_BUFFERS_STATUS", "PENDING");
    unsigned long long frameCount = 0, swapSuccessCount = 0, gameFrameCount = 0;
    unsigned long long nativeRenderNs = 0, swapNs = 0, frameNs = 0;
    unsigned int profileFrames = 0;
    const auto renderStart = std::chrono::steady_clock::now();
    const char* exitReason = "STOP_REQUESTED";
    bool gamePaused = false;
    while (g.running.load()) {
        const auto frameStart = std::chrono::steady_clock::now();
        if (g.rendererClass) {
            const int life = g.lifecycle.load();
            if (life == 1 && !gamePaused) {
                gameEnv->CallStaticVoidMethod(g.rendererClass, nativePauseMethod);
                if (gameEnv->ExceptionCheck()) { gameEnv->ExceptionDescribe(); gameEnv->ExceptionClear(); exitReason = "COCOS_NATIVE_PAUSE_FAILED"; break; }
                gamePaused = true; report("COCOS_NATIVE_PAUSE_STATUS", "PASS");
            } else if (life == 2 && gamePaused) {
                gameEnv->CallStaticVoidMethod(g.rendererClass, nativeResumeMethod);
                if (gameEnv->ExceptionCheck()) { gameEnv->ExceptionDescribe(); gameEnv->ExceptionClear(); exitReason = "COCOS_NATIVE_RESUME_FAILED"; break; }
                gamePaused = false; report("COCOS_NATIVE_RESUME_STATUS", "PASS");
            }
            if (gamePaused) { std::this_thread::sleep_for(std::chrono::milliseconds(16)); continue; }
            std::deque<TouchEvent> pending;
            { std::lock_guard<std::mutex> guard(gTouchLock); pending.swap(gTouchQueue); }
            for (const auto& ev : pending) {
                if (ev.ids.empty()) continue;
                const int action=ev.action & 0xff; const size_t k=std::min(static_cast<size_t>((ev.action >> 8) & 0xff),ev.ids.size()-1);
                if (action == 0 || action == 5) {
                    gameEnv->CallStaticVoidMethod(g.rendererClass,touchBegin,ev.ids[k],ev.xs[k],ev.ys[k],ev.timestamp);
                } else if (action == 1 || action == 6) {
                    gameEnv->CallStaticVoidMethod(g.rendererClass,touchEnd,ev.ids[k],ev.xs[k],ev.ys[k],ev.timestamp);
                } else if (action == 2 || action == 3) {
                    jsize n=static_cast<jsize>(ev.ids.size()); jintArray ji=gameEnv->NewIntArray(n); jfloatArray jx=gameEnv->NewFloatArray(n), jy=gameEnv->NewFloatArray(n);
                    if(ji&&jx&&jy){gameEnv->SetIntArrayRegion(ji,0,n,ev.ids.data());gameEnv->SetFloatArrayRegion(jx,0,n,ev.xs.data());gameEnv->SetFloatArrayRegion(jy,0,n,ev.ys.data());gameEnv->CallStaticVoidMethod(g.rendererClass,action==3?touchCancel:touchMove,ji,jx,jy,ev.timestamp);}
                    if(ji)gameEnv->DeleteLocalRef(ji); if(jx)gameEnv->DeleteLocalRef(jx); if(jy)gameEnv->DeleteLocalRef(jy);
                }
                if(gameEnv->ExceptionCheck()){gameEnv->ExceptionDescribe();gameEnv->ExceptionClear();report("COCOS_TOUCH_DISPATCH_STATUS","FAIL");exitReason="COCOS_TOUCH_DISPATCH_FAILED";g.running=false;break;}
            }
            if(!g.running.load()) break;
            const auto nativeStart = std::chrono::steady_clock::now();
            gameEnv->CallStaticVoidMethod(g.rendererClass, nativeRenderMethod);
            nativeRenderNs += static_cast<unsigned long long>(
                std::chrono::duration_cast<std::chrono::nanoseconds>(
                    std::chrono::steady_clock::now() - nativeStart).count());
            if (gameEnv->ExceptionCheck()) {
                gameEnv->ExceptionDescribe(); gameEnv->ExceptionClear();
                report("COCOS_NATIVE_RENDER_STATUS", "FAIL_JAVA_EXCEPTION");
                exitReason = "COCOS_NATIVE_RENDER_FAILED"; break;
            }
            ++gameFrameCount;
            if (gameFrameCount == 1) report("COCOS_NATIVE_RENDER_STATUS", "PASS");
        } else {
            const int w = g.width.load(), h = g.height.load();
            g.glViewport(0, 0, w > 0 ? w : 1, h > 0 ? h : 1);
            g.glClearColor(0.07f, 0.15f, 0.27f, 1.0f);
            g.glClear(GL_COLOR_BUFFER_BIT);
        }
        ++frameCount;
        const auto swapStart = std::chrono::steady_clock::now();
        if (!g.swapBuffers(g.display, g.surface)) {
            char err[32]; std::snprintf(err, sizeof(err), "0x%x", g.getError());
            report("EGL_SWAP_BUFFERS_ERROR", err); report("EGL_SWAP_BUFFERS_STATUS", "FAIL");
            exitReason = "EGL_SWAP_BUFFERS_FAILED"; break;
        }
        ++swapSuccessCount;
        swapNs += static_cast<unsigned long long>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - swapStart).count());
        frameNs += static_cast<unsigned long long>(
            std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::steady_clock::now() - frameStart).count());
        ++profileFrames;
        if (swapSuccessCount == 1) { report("EGL_FIRST_SWAP_BUFFERS", "PASS"); report("RENDER_LOOP_FIRST_FRAME", "PASS"); }
        if (profileFrames >= 120) {
            char metric[64];
            std::snprintf(metric, sizeof(metric), "%.2f",
                static_cast<double>(nativeRenderNs) / profileFrames / 1000.0);
            report("PROFILE_NATIVE_RENDER_AVG_US", metric);
            std::snprintf(metric, sizeof(metric), "%.2f",
                static_cast<double>(swapNs) / profileFrames / 1000.0);
            report("PROFILE_EGL_SWAP_AVG_US", metric);
            std::snprintf(metric, sizeof(metric), "%.2f",
                static_cast<double>(frameNs) / profileFrames / 1000.0);
            report("PROFILE_FRAME_AVG_US", metric);
            nativeRenderNs = swapNs = frameNs = 0;
            profileFrames = 0;
        }
        if (!swapIntervalEnabled) std::this_thread::sleep_for(std::chrono::milliseconds(16));
    }
    if (g.rendererClass && gameEnv) {
        if (!gamePaused && nativePauseMethod) { gameEnv->CallStaticVoidMethod(g.rendererClass, nativePauseMethod); if (gameEnv->ExceptionCheck()) gameEnv->ExceptionClear(); }
        if (detachGameThread) g.javaVm->DetachCurrentThread();
    }
    const auto renderEnd = std::chrono::steady_clock::now();
    const auto renderMs = std::chrono::duration_cast<std::chrono::milliseconds>(renderEnd - renderStart).count();
    reportInt("RENDER_FRAME_COUNT", static_cast<int>(frameCount));
    reportInt("EGL_SWAP_BUFFERS_SUCCESS_COUNT", static_cast<int>(swapSuccessCount));
    reportInt("COCOS_GAME_FRAME_COUNT", static_cast<int>(gameFrameCount));
    reportInt("RENDER_DURATION_MS", static_cast<int>(renderMs));
    report("RENDER_LOOP_EXIT_REASON", exitReason);
    if (swapSuccessCount > 0 && swapSuccessCount == frameCount) {
        report("EGL_SWAP_BUFFERS_STATUS", "PASS"); report("RENDER_LOOP_STATUS", "PASS");
    } else {
        if (swapSuccessCount == 0 && std::strcmp(exitReason, "STOP_REQUESTED") == 0) report("EGL_SWAP_BUFFERS_STATUS", "FAIL_NO_SUCCESSFUL_SWAP");
        report("RENDER_LOOP_STATUS", "FAIL");
    }
    destroyEgl(); g.running = false; report("RENDER_LOOP", "STOPPED");
}
void stopRuntime(JNIEnv* env) {
    std::lock_guard<std::mutex> guard(g.lock);
    g.running = false;
    if (g.thread.joinable()) g.thread.join();
    if (g.window) { ANativeWindow_release(g.window); g.window = nullptr; }
    if (env && g.activity) { env->DeleteGlobalRef(g.activity); g.activity = nullptr; }
    if (env && g.rendererClass) { env->DeleteGlobalRef(g.rendererClass); g.rendererClass = nullptr; }
    if (g.dispatchProbeLib) { dlclose(g.dispatchProbeLib); g.dispatchProbeLib = nullptr; }
    if (g.cocosLib) { dlclose(g.cocosLib); g.cocosLib = nullptr; }
    if (g.proxyLib) { dlclose(g.proxyLib); g.proxyLib = nullptr; }
    if (g.glesLib) { dlclose(g.glesLib); g.glesLib = nullptr; }
    if (g.eglLib) { dlclose(g.eglLib); g.eglLib = nullptr; }
    g.lifecycle = 0;
}
} // namespace

extern "C" JNIEXPORT jboolean JNICALL
Java_org_falkana_angleprobe_ProbeActivity_nativeStartAngle(JNIEnv* env, jobject thiz,
                                                            jobject surface, jstring libDir, jstring reportPath) {
    const char* reportChars = env->GetStringUTFChars(reportPath, nullptr);
    gReportPath = reportChars ? reportChars : "";
    if (reportChars) env->ReleaseStringUTFChars(reportPath, reportChars);
    std::lock_guard<std::mutex> guard(g.lock);
    if (g.running.load()) return JNI_TRUE;
    if (g.thread.joinable()) g.thread.join();
    env->GetJavaVM(&g.javaVm);
    g.activity = env->NewGlobalRef(thiz);
    report("REPORT_FILE", gReportPath.c_str()); report("DEVICE_TEST", "STARTED");
    const char* dir = env->GetStringUTFChars(libDir, nullptr);
    const bool loaded = loadRuntime(dir); env->ReleaseStringUTFChars(libDir, dir);
    if (!loaded) { report("NATIVE_START", "FAILED_LOADING_ANGLE_SYMBOLS"); return JNI_FALSE; }
    report("NATIVE_START", "ANGLE_LIBRARIES_LOADED");
    g.window = ANativeWindow_fromSurface(env, surface);
    if (!g.window) { report("ANATIVEWINDOW", "FAILED"); return JNI_FALSE; }
    report("ANATIVEWINDOW", "OK");
    g.width = std::max(1, ANativeWindow_getWidth(g.window));
    g.height = std::max(1, ANativeWindow_getHeight(g.window));
    g.lifecycle = 0; g.running = true; g.thread = std::thread(renderLoop);
    return JNI_TRUE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_falkana_angleprobe_FalkanaAngleBridge_nativeStartAngle(JNIEnv* env, jclass,
    jobject surface, jclass rendererClass, jstring libDir, jstring reportPath) {
    const char* reportChars = env->GetStringUTFChars(reportPath, nullptr);
    gReportPath = reportChars ? reportChars : "";
    if (reportChars) env->ReleaseStringUTFChars(reportPath, reportChars);
    std::lock_guard<std::mutex> guard(g.lock);
    if (g.running.load()) return JNI_TRUE;
    if (g.thread.joinable()) g.thread.join();
    env->GetJavaVM(&g.javaVm);
    g.rendererClass = static_cast<jclass>(env->NewGlobalRef(rendererClass));
    report("REPORT_FILE", gReportPath.c_str()); report("DEVICE_TEST", "RETAIL_GD_STARTED");
    const char* dir = env->GetStringUTFChars(libDir, nullptr);
    const bool loaded = loadRuntime(dir); env->ReleaseStringUTFChars(libDir, dir);
    if (!loaded) { report("NATIVE_START", "FAILED_LOADING_ANGLE_SYMBOLS"); return JNI_FALSE; }
    report("NATIVE_START", "ANGLE_LIBRARIES_LOADED");
    g.window = ANativeWindow_fromSurface(env, surface);
    if (!g.window) { report("ANATIVEWINDOW", "FAILED"); return JNI_FALSE; }
    report("ANATIVEWINDOW", "OK");
    g.width = std::max(1, ANativeWindow_getWidth(g.window));
    g.height = std::max(1, ANativeWindow_getHeight(g.window));
    g.lifecycle = 0; g.running = true; g.thread = std::thread(renderLoop);
    return JNI_TRUE;
}

extern "C" JNIEXPORT void JNICALL
Java_org_falkana_angleprobe_ProbeActivity_nativeResizeAngle(JNIEnv*, jclass, jint w, jint h) {
    g.width = std::max(1, static_cast<int>(w)); g.height = std::max(1, static_cast<int>(h));
}
extern "C" JNIEXPORT void JNICALL
Java_org_falkana_angleprobe_FalkanaAngleBridge_nativeQueueTouch(JNIEnv* env,jclass,jint action,jintArray ids,jfloatArray xs,jfloatArray ys,jdouble timestamp){
 if(!ids||!xs||!ys)return; jsize n=env->GetArrayLength(ids); if(n<=0||env->GetArrayLength(xs)!=n||env->GetArrayLength(ys)!=n)return;
 TouchEvent ev;ev.action=action;ev.timestamp=timestamp;ev.ids.resize(n);ev.xs.resize(n);ev.ys.resize(n);
 env->GetIntArrayRegion(ids,0,n,ev.ids.data());env->GetFloatArrayRegion(xs,0,n,ev.xs.data());env->GetFloatArrayRegion(ys,0,n,ev.ys.data());if(env->ExceptionCheck()){env->ExceptionClear();return;}
 std::lock_guard<std::mutex> guard(gTouchLock);if(gTouchQueue.size()>=256)gTouchQueue.pop_front();gTouchQueue.push_back(std::move(ev));
}

extern "C" JNIEXPORT void JNICALL
Java_org_falkana_angleprobe_FalkanaAngleBridge_nativeResizeAngle(JNIEnv*, jclass, jint w, jint h) {
    g.width = std::max(1, static_cast<int>(w)); g.height = std::max(1, static_cast<int>(h));
}
extern "C" JNIEXPORT void JNICALL
Java_org_falkana_angleprobe_FalkanaAngleBridge_nativePauseAngle(JNIEnv*, jclass) { g.lifecycle = 1; }
extern "C" JNIEXPORT void JNICALL
Java_org_falkana_angleprobe_FalkanaAngleBridge_nativeResumeAngle(JNIEnv*, jclass) { g.lifecycle = 2; }
extern "C" JNIEXPORT void JNICALL
Java_org_falkana_angleprobe_ProbeActivity_nativeStopAngle(JNIEnv* env, jclass) { stopRuntime(env); }
extern "C" JNIEXPORT void JNICALL
Java_org_falkana_angleprobe_FalkanaAngleBridge_nativeStopAngle(JNIEnv* env, jclass) { stopRuntime(env); }
