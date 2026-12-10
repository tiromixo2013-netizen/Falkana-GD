#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <dlfcn.h>
#include <time.h>
#include <atomic>
#include <cstdint>

using namespace geode::prelude;

namespace {
using EDisplay = void*;
using EContext = void*;
using EInt = int;
using EEnum = unsigned int;
using GetCurrentDisplay = EDisplay (*)();
using GetCurrentContext = EContext (*)();
using QueryString = const char* (*)(EDisplay, EInt);
using GetString = const unsigned char* (*)(EEnum);

constexpr EInt FALKANA_EGL_VENDOR = 0x3053;
constexpr EInt FALKANA_EGL_VERSION = 0x3054;
constexpr EEnum FALKANA_GL_VENDOR = 0x1F00;
constexpr EEnum FALKANA_GL_RENDERER = 0x1F01;
constexpr EEnum FALKANA_GL_VERSION = 0x1F02;

std::atomic<std::uint64_t> modLoadedNs{0};

std::uint64_t nowNs() {
    timespec t{};
    if (clock_gettime(CLOCK_MONOTONIC, &t) != 0) return 0;
    return std::uint64_t(t.tv_sec) * 1000000000ull + std::uint64_t(t.tv_nsec);
}

void inspectCurrentContext() {
    auto getDisplay = reinterpret_cast<GetCurrentDisplay>(
        dlsym(RTLD_DEFAULT, "eglGetCurrentDisplay")
    );
    auto getContext = reinterpret_cast<GetCurrentContext>(
        dlsym(RTLD_DEFAULT, "eglGetCurrentContext")
    );
    auto queryString = reinterpret_cast<QueryString>(
        dlsym(RTLD_DEFAULT, "eglQueryString")
    );
    auto getString = reinterpret_cast<GetString>(
        dlsym(RTLD_DEFAULT, "glGetString")
    );

    if (!getDisplay || !getContext || !queryString || !getString) {
        log::warn("FALKANA_PROBE passive EGL/GL query exports unavailable");
        return;
    }

    const auto display = getDisplay();
    const auto context = getContext();
    if (!display || !context) {
        log::warn("FALKANA_PROBE no current EGL context on Cocos render thread");
        return;
    }

    const auto eglVendor = queryString(display, FALKANA_EGL_VENDOR);
    const auto eglVersion = queryString(display, FALKANA_EGL_VERSION);
    const auto glVendor = reinterpret_cast<const char*>(getString(FALKANA_GL_VENDOR));
    const auto glRenderer = reinterpret_cast<const char*>(getString(FALKANA_GL_RENDERER));
    const auto glVersion = reinterpret_cast<const char*>(getString(FALKANA_GL_VERSION));

    log::info("FALKANA_PROBE EGL_vendor={} EGL_version={}",
        eglVendor ? eglVendor : "unknown",
        eglVersion ? eglVersion : "unknown"
    );
    log::info("FALKANA_PROBE GL_vendor={} renderer={} version={}",
        glVendor ? glVendor : "unknown",
        glRenderer ? glRenderer : "unknown",
        glVersion ? glVersion : "unknown"
    );
    log::info("FALKANA_PROBE context_identity_only; this does not prove GLES dispatch routing or Vulkan submission");
}
}

class $modify(FalkanaProbeDirector, CCDirector) {
    void drawScene() {
        static std::atomic<bool> reported{false};
        if (!reported.exchange(true)) {
            const auto loaded = modLoadedNs.load();
            const auto now = nowNs();
            log::info("FALKANA_PROBE FIRST_COCOS_DRAW monotonic_ns={} geode_to_first_draw_ms={:.3f}",
                now,
                loaded && now >= loaded ? double(now - loaded) / 1e6 : -1.0
            );
            log::info("FALKANA_PROBE SAFE_PASSIVE_MODE: EGL/GLES inline API hooks are disabled; no GL detours or wrapper trampolines are installed");
            inspectCurrentContext();
        }
        CCDirector::drawScene();
    }
};

$on_mod(Loaded) {
    modLoadedNs.store(nowNs());
    log::info("FALKANA_PROBE GEODE_MOD_LOADED monotonic_ns={}", modLoadedNs.load());
    log::info("FALKANA_PROBE v0.5.1 passive context probe loaded; renderer and EGL/GLES dispatch remain unchanged");
}
