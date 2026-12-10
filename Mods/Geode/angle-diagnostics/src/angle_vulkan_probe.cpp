#include <dlfcn.h>
#include <cstring>
#include <string>
#include <algorithm>
#include <cctype>

namespace {
using EGLBoolean = unsigned int;
using EGLint = int;
using EGLenum = unsigned int;
using EGLDisplay = void*;
using EGLConfig = void*;
using EGLContext = void*;
using EGLSurface = void*;

constexpr EGLint EGL_NONE = 0x3038;
constexpr EGLint EFALKANA_GL_VENDOR = 0x3053;
constexpr EGLint EFALKANA_GL_VERSION = 0x3054;
constexpr EGLint EGL_EXTENSIONS = 0x3055;
constexpr EGLint EGL_SURFACE_TYPE = 0x3033;
constexpr EGLint EGL_PBUFFER_BIT = 0x0001;
constexpr EGLint EGL_RENDERABLE_TYPE = 0x3040;
constexpr EGLint EGL_OPENGL_ES2_BIT = 0x0004;
constexpr EGLint EGL_RED_SIZE = 0x3024;
constexpr EGLint EGL_GREEN_SIZE = 0x3023;
constexpr EGLint EGL_BLUE_SIZE = 0x3022;
constexpr EGLint EGL_ALPHA_SIZE = 0x3021;
constexpr EGLint EGL_WIDTH = 0x3057;
constexpr EGLint EGL_HEIGHT = 0x3056;
constexpr EGLint EGL_CONTEXT_CLIENT_VERSION = 0x3098;
constexpr EGLenum EGL_OPENGL_ES_API = 0x30A0;
constexpr EGLenum EGL_PLATFORM_ANGLE_ANGLE = 0x3202;
constexpr EGLint EGL_PLATFORM_ANGLE_TYPE_ANGLE = 0x3203;
constexpr EGLint EGL_PLATFORM_ANGLE_TYPE_VULKAN_ANGLE = 0x3450;
constexpr unsigned int FALKANA_GL_VENDOR = 0x1F00;
constexpr unsigned int FALKANA_GL_RENDERER = 0x1F01;
constexpr unsigned int FALKANA_GL_VERSION = 0x1F02;
constexpr unsigned int FALKANA_GL_COLOR_BUFFER_BIT = 0x00004000;

using EGLProc = void (*)();
using GetProc = EGLProc (*)(const char*);

template <class T>
T symbol(void* handle, const char* name, GetProc getProc) {
    if (void* p = handle ? dlsym(handle, name) : nullptr) return reinterpret_cast<T>(p);
    if (getProc) return reinterpret_cast<T>(getProc(name));
    return nullptr;
}

std::string safe(const char* value) {
    return value ? value : "(null)";
}

bool containsInsensitive(const char* value, const char* needle) {
    if (!value || !needle) return false;
    std::string a(value), b(needle);
    std::transform(a.begin(), a.end(), a.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    std::transform(b.begin(), b.end(), b.begin(), [](unsigned char c) { return static_cast<char>(std::tolower(c)); });
    return a.find(b) != std::string::npos;
}
}

std::string runFalkanaAngleVulkanProbe(const std::string& angleDirectory) {
    std::string out;
    out += "FALKANA_ANGLE_PROBE mode=isolated_pbuffer; game_renderer_will_not_be_changed\n";

    const std::string featurePath = angleDirectory + "/libfeature_support_angle.so";
    const std::string glesPath = angleDirectory + "/libGLESv2_angle.so";
    const std::string gles1Path = angleDirectory + "/libGLESv1_CM_angle.so";
    const std::string eglPath = angleDirectory + "/libEGL_angle.so";

    void* feature = dlopen(featurePath.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!feature) {
        out += "FALKANA_ANGLE_PROBE result=FAIL stage=dlopen_feature_support reason=" + safe(dlerror()) + "\n";
        return out;
    }
    void* egl = dlopen(eglPath.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!egl) {
        out += "FALKANA_ANGLE_PROBE result=FAIL stage=dlopen_EGL reason=" + safe(dlerror()) + "\n";
        dlclose(feature);
        return out;
    }
    void* gles = dlopen(glesPath.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!gles) {
        out += "FALKANA_ANGLE_PROBE result=FAIL stage=dlopen_GLES reason=" + safe(dlerror()) + "\n";
        dlclose(egl);
        dlclose(feature);
        return out;
    }
    void* gles1 = dlopen(gles1Path.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (!gles1) {
        out += "FALKANA_ANGLE_PROBE note=GLES1_library_unavailable reason=" + safe(dlerror()) + "\n";
    }

    using GetPlatformDisplay = EGLDisplay (*)(EGLenum, void*, const EGLint*);
    using Initialize = EGLBoolean (*)(EGLDisplay, EGLint*, EGLint*);
    using ChooseConfig = EGLBoolean (*)(EGLDisplay, const EGLint*, EGLConfig*, EGLint, EGLint*);
    using BindAPI = EGLBoolean (*)(EGLenum);
    using CreatePbuffer = EGLSurface (*)(EGLDisplay, EGLConfig, const EGLint*);
    using CreateContext = EGLContext (*)(EGLDisplay, EGLConfig, EGLContext, const EGLint*);
    using MakeCurrent = EGLBoolean (*)(EGLDisplay, EGLSurface, EGLSurface, EGLContext);
    using DestroyContext = EGLBoolean (*)(EGLDisplay, EGLContext);
    using DestroySurface = EGLBoolean (*)(EGLDisplay, EGLSurface);
    using Terminate = EGLBoolean (*)(EGLDisplay);
    using QueryString = const char* (*)(EGLDisplay, EGLint);
    using GetError = EGLint (*)();
    using GetString = const unsigned char* (*)(unsigned int);
    using ClearColor = void (*)(float, float, float, float);
    using Clear = void (*)(unsigned int);
    using Finish = void (*)();

    auto getProc = reinterpret_cast<GetProc>(dlsym(egl, "eglGetProcAddress"));
    auto getPlatformDisplay = symbol<GetPlatformDisplay>(egl, "eglGetPlatformDisplayEXT", getProc);
    if (!getPlatformDisplay)
        getPlatformDisplay = symbol<GetPlatformDisplay>(egl, "eglGetPlatformDisplay", getProc);
    auto initialize = symbol<Initialize>(egl, "eglInitialize", getProc);
    auto chooseConfig = symbol<ChooseConfig>(egl, "eglChooseConfig", getProc);
    auto bindAPI = symbol<BindAPI>(egl, "eglBindAPI", getProc);
    auto createPbuffer = symbol<CreatePbuffer>(egl, "eglCreatePbufferSurface", getProc);
    auto createContext = symbol<CreateContext>(egl, "eglCreateContext", getProc);
    auto makeCurrent = symbol<MakeCurrent>(egl, "eglMakeCurrent", getProc);
    auto destroyContext = symbol<DestroyContext>(egl, "eglDestroyContext", getProc);
    auto destroySurface = symbol<DestroySurface>(egl, "eglDestroySurface", getProc);
    auto terminate = symbol<Terminate>(egl, "eglTerminate", getProc);
    auto queryString = symbol<QueryString>(egl, "eglQueryString", getProc);
    auto getError = symbol<GetError>(egl, "eglGetError", getProc);

    if (!getProc || !getPlatformDisplay || !initialize || !chooseConfig || !bindAPI ||
        !createPbuffer || !createContext || !makeCurrent || !destroyContext ||
        !destroySurface || !terminate || !queryString) {
        out += "FALKANA_ANGLE_PROBE result=FAIL stage=resolve_EGL_exports\n";
        dlclose(gles);
        if (gles1) dlclose(gles1);
        dlclose(egl);
        dlclose(feature);
        return out;
    }

    const EGLint platformAttrs[] = {
        EGL_PLATFORM_ANGLE_TYPE_ANGLE, EGL_PLATFORM_ANGLE_TYPE_VULKAN_ANGLE,
        EGL_NONE
    };
    EGLDisplay display = getPlatformDisplay(EGL_PLATFORM_ANGLE_ANGLE, nullptr, platformAttrs);
    if (!display) {
        const EGLint error = getError ? getError() : -1;
        out += "FALKANA_ANGLE_PROBE result=FAIL stage=eglGetPlatformDisplayANGLE error=" + std::to_string(error) + "\n";
        dlclose(gles);
        if (gles1) dlclose(gles1);
        dlclose(egl);
        dlclose(feature);
        return out;
    }

    EGLint major = 0, minor = 0;
    if (!initialize(display, &major, &minor)) {
        const EGLint error = getError ? getError() : -1;
        out += "FALKANA_ANGLE_PROBE result=FAIL stage=eglInitialize error=" + std::to_string(error) + "\n";
        dlclose(gles);
        if (gles1) dlclose(gles1);
        dlclose(egl);
        dlclose(feature);
        return out;
    }

    bool current = false;
    EGLSurface surface = nullptr;
    EGLContext context = nullptr;
    auto cleanup = [&]() {
        if (current) makeCurrent(display, nullptr, nullptr, nullptr);
        if (context) destroyContext(display, context);
        if (surface) destroySurface(display, surface);
        terminate(display);
    };

    const char* eglVendor = queryString(display, EFALKANA_GL_VENDOR);
    const char* eglVersion = queryString(display, EFALKANA_GL_VERSION);
    const char* eglExtensions = queryString(display, EGL_EXTENSIONS);
    out += "FALKANA_ANGLE_PROBE EGL_vendor=" + safe(eglVendor) +
        " EGL_version=" + safe(eglVersion) + " client_EGL=" +
        std::to_string(major) + "." + std::to_string(minor) + "\n";

    if (!bindAPI(EGL_OPENGL_ES_API)) {
        const EGLint error = getError ? getError() : -1;
        out += "FALKANA_ANGLE_PROBE result=FAIL stage=eglBindAPI error=" + std::to_string(error) + "\n";
        cleanup(); if (gles1) dlclose(gles1); dlclose(gles); dlclose(egl); dlclose(feature); return out;
    }

    const EGLint configAttrs[] = {
        EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
        EGL_RED_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_BLUE_SIZE, 8, EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };
    EGLConfig config = nullptr;
    EGLint configCount = 0;
    if (!chooseConfig(display, configAttrs, &config, 1, &configCount) || configCount < 1) {
        const EGLint error = getError ? getError() : -1;
        out += "FALKANA_ANGLE_PROBE result=FAIL stage=eglChooseConfig error=" + std::to_string(error) + "\n";
        cleanup(); if (gles1) dlclose(gles1); dlclose(gles); dlclose(egl); dlclose(feature); return out;
    }

    const EGLint pbufferAttrs[] = { EGL_WIDTH, 16, EGL_HEIGHT, 16, EGL_NONE };
    surface = createPbuffer(display, config, pbufferAttrs);
    const EGLint contextAttrs[] = { EGL_CONTEXT_CLIENT_VERSION, 2, EGL_NONE };
    context = createContext(display, config, nullptr, contextAttrs);
    if (!surface || !context) {
        const EGLint error = getError ? getError() : -1;
        out += "FALKANA_ANGLE_PROBE result=FAIL stage=create_pbuffer_or_context error=" + std::to_string(error) + "\n";
        cleanup(); if (gles1) dlclose(gles1); dlclose(gles); dlclose(egl); dlclose(feature); return out;
    }

    if (!makeCurrent(display, surface, surface, context)) {
        const EGLint error = getError ? getError() : -1;
        out += "FALKANA_ANGLE_PROBE result=FAIL stage=eglMakeCurrent error=" + std::to_string(error) + "\n";
        cleanup(); if (gles1) dlclose(gles1); dlclose(gles); dlclose(egl); dlclose(feature); return out;
    }
    current = true;

    auto getString = symbol<GetString>(gles, "glGetString", getProc);
    auto clearColor = symbol<ClearColor>(gles, "glClearColor", getProc);
    auto clear = symbol<Clear>(gles, "glClear", getProc);
    auto finish = symbol<Finish>(gles, "glFinish", getProc);
    if (!getString || !clearColor || !clear || !finish) {
        out += "FALKANA_ANGLE_PROBE result=FAIL stage=resolve_GLES_exports\n";
        cleanup(); if (gles1) dlclose(gles1); dlclose(gles); dlclose(egl); dlclose(feature); return out;
    }

    const char* glVendor = reinterpret_cast<const char*>(getString(FALKANA_GL_VENDOR));
    const char* glRenderer = reinterpret_cast<const char*>(getString(FALKANA_GL_RENDERER));
    const char* glVersion = reinterpret_cast<const char*>(getString(FALKANA_GL_VERSION));
    clearColor(0.125f, 0.25f, 0.5f, 1.0f);
    clear(FALKANA_GL_COLOR_BUFFER_BIT);
    finish();

    const bool rendererSaysVulkan = containsInsensitive(glRenderer, "vulkan");
    const bool extensionSaysVulkan = eglExtensions && std::strstr(eglExtensions, "EGL_ANGLE_platform_angle_vulkan");
    out += "FALKANA_ANGLE_PROBE GL_vendor=" + safe(glVendor) +
        " GL_renderer=" + safe(glRenderer) + " GL_version=" + safe(glVersion) + "\n";
    out += std::string("FALKANA_ANGLE_PROBE pbuffer_clear_finish=PASS backend_vulkan=") +
        ((rendererSaysVulkan || extensionSaysVulkan) ? "CONFIRMED_BY_ANGLE_RENDERER_OR_EXTENSION" : "NOT_CONFIRMED") + "\n";
    out += "FALKANA_ANGLE_PROBE game_Cocos_context=NOT_TESTED GLES_relocations=NOT_TESTED game_frame_present=NOT_TESTED\n";
    out += "FALKANA_ANGLE_PROBE result=" + std::string(rendererSaysVulkan || extensionSaysVulkan ? "ANGLE_VULKAN_PBUFFER_PASS" : "ANGLE_CONTEXT_PASS_BACKEND_UNCONFIRMED") + "\n";

    cleanup();
    dlclose(gles);
    if (gles1) dlclose(gles1);
    dlclose(egl);
    dlclose(feature);
    return out;
}
