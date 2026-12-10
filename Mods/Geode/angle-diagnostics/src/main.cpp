#include <Geode/Geode.hpp>
#include <dlfcn.h>
#include <string>
#include "angle_bridge_api.h"
using namespace geode::prelude;
namespace {
using EGLGetCurrentDisplayFn = void* (*)();
using EGLGetCurrentContextFn = void* (*)();
using EGLQueryStringFn = const char* (*)(void*, int);
using GLGetStringFn = const unsigned char* (*)(unsigned int);
constexpr int EGL_VENDOR = 0x3053, EGL_VERSION = 0x3054;
constexpr unsigned int FALKANA_GL_VENDOR = 0x1F00, FALKANA_GL_RENDERER = 0x1F01, FALKANA_GL_VERSION = 0x1F02;
bool containsAngle(const char* s) {
    if (!s) return false;
    const std::string v(s);
    return v.find("ANGLE") != std::string::npos || v.find("Angle") != std::string::npos;
}
void logCurrentGraphicsContext() {
    auto gd = reinterpret_cast<EGLGetCurrentDisplayFn>(dlsym(RTLD_DEFAULT, "eglGetCurrentDisplay"));
    auto gc = reinterpret_cast<EGLGetCurrentContextFn>(dlsym(RTLD_DEFAULT, "eglGetCurrentContext"));
    auto qe = reinterpret_cast<EGLQueryStringFn>(dlsym(RTLD_DEFAULT, "eglQueryString"));
    auto gg = reinterpret_cast<GLGetStringFn>(dlsym(RTLD_DEFAULT, "glGetString"));
    if (!gd || !gc || !qe || !gg) {
        log::warn("ANGLE probe: EGL/GLES query exports unavailable on this thread");
        return;
    }
    void* display = gd();
    void* context = gc();
    if (!display || !context) {
        log::info("ANGLE probe: no current EGL display/context on Geode callback thread; renderer ownership NOT_VERIFIED");
        return;
    }
    const char* ev = qe(display, EGL_VENDOR);
    const char* eversion = qe(display, EGL_VERSION);
    const char* gv = reinterpret_cast<const char*>(gg(FALKANA_GL_VENDOR));
    const char* gr = reinterpret_cast<const char*>(gg(FALKANA_GL_RENDERER));
    const char* gversion = reinterpret_cast<const char*>(gg(FALKANA_GL_VERSION));
    const bool angle = containsAngle(ev) || containsAngle(gv) || containsAngle(gr);
    log::info("ANGLE context probe: EGL_vendor={} EGL_version={}", ev ? ev : "unknown", eversion ? eversion : "unknown");
    log::info("ANGLE context probe: GL_vendor={} renderer={} version={}", gv ? gv : "unknown", gr ? gr : "unknown", gversion ? gversion : "unknown");
    log::info("ANGLE context identity={} (does not prove Cocos import routing or Vulkan presentation)", angle ? "ANGLE_REPORTED" : "NON_ANGLE_OR_UNIDENTIFIED");
}
void logBridgeSnapshot() {
    auto get = reinterpret_cast<FalkanaAngleGetDiagnosticsV1Fn>(dlsym(RTLD_DEFAULT, "falkana_angle_get_diagnostics_v1"));
    if (!get) {
        log::warn("ANGLE bridge export missing; no early-startup activation path is connected; EGL/GLES route is NOT_VERIFIED");
        logCurrentGraphicsContext();
        return;
    }
    const auto* d = get();
    if (!d || d->abi_version != FALKANA_ANGLE_BRIDGE_ABI_V1 || d->struct_size < sizeof(FalkanaAngleDiagnosticsV1)) {
        log::error("ANGLE bridge ABI mismatch");
        logCurrentGraphicsContext();
        return;
    }
    const auto f = d->flags;
    auto has = [f](std::uint32_t bit) { return (f & bit) != 0; };
    log::info("ANGLE ABI={} flags=0x{:08X} startup_requested={}", d->abi_version, f, d->startup_requested ? "ON" : "OFF");
    log::info("bootstrap={} EGL={} GLES_dispatch={} Cocos_DSO={}",
        has(FALKANA_ANGLE_BOOTSTRAP_LOADED) ? "PASS" : "NO",
        has(FALKANA_ANGLE_EGL_CONTEXT_ANGLE) ? "ANGLE" : "NOT_VERIFIED",
        has(FALKANA_ANGLE_GLES_DISPATCH_ANGLE) ? "ANGLE" : "NOT_VERIFIED",
        has(FALKANA_ANGLE_COCOS_LIBRARY_VERIFIED) ? "VERIFIED" : "NOT_VERIFIED");
    log::info("backend={} Vulkan_queue={} frame_present={}",
        has(FALKANA_ANGLE_VULKAN_BACKEND) ? "VULKAN" : "NOT_VERIFIED",
        has(FALKANA_ANGLE_VULKAN_QUEUE_SUBMITTED) ? "PASS" : "NOT_VERIFIED",
        has(FALKANA_ANGLE_FRAME_PRESENTED) ? "PASS" : "NOT_VERIFIED");
    log::info("EGL vendor={} version={}", d->egl_vendor, d->egl_version);
    log::info("GL vendor={} renderer={} version={}", d->gl_vendor, d->gl_renderer, d->gl_version);
    log::info("Vulkan device={}", d->vulkan_device);
    if (d->last_error[0]) log::error("ANGLE last_error={}", d->last_error);
    if (has(FALKANA_ANGLE_FALLBACK_SYSTEM_GLES)) log::warn("ANGLE failed; original system GLES fallback active");
    logCurrentGraphicsContext();
}
void syncPreference() {
    const bool enabled = Mod::get()->getSettingValue<bool>("enable-angle");
    auto set = reinterpret_cast<FalkanaAngleSetStartupRequestV1Fn>(dlsym(RTLD_DEFAULT, "falkana_angle_set_startup_request_v1"));
    if (!set) {
        log::warn("ANGLE preference={} saved by Geode only; this mod cannot reroute an EGL context already created by the game", enabled ? "ON" : "OFF");
        return;
    }
    const int ok = set(enabled ? 1u : 0u);
    log::info("ANGLE next-startup preference={} bridge_persist={}", enabled ? "ON" : "OFF", ok == 1 ? "PASS" : "FAIL");
}
}
$on_mod(Loaded) {
    syncPreference();
    if (Mod::get()->getSettingValue<bool>("diagnostic-report")) {
        log::info("========== FALKANA ANGLE DIAGNOSTIC ==========");
        log::info("mod=falkana.angle-diagnostics version=v0.3.0 game=GeometryDash-Android-2.2081");
        logBridgeSnapshot();
        log::info("Activation boundary: Geode-only runtime probing cannot replace the game's pre-EGL startup routing.");
        log::info("==============================================");
    }
    listenForSettingChanges<bool>("enable-angle", [](bool enabled) {
        auto set = reinterpret_cast<FalkanaAngleSetStartupRequestV1Fn>(dlsym(RTLD_DEFAULT, "falkana_angle_set_startup_request_v1"));
        if (!set) {
            log::warn("ANGLE preference changed to {}; no early bridge exists; no renderer switch was performed", enabled ? "ON" : "OFF");
            return;
        }
        const int ok = set(enabled ? 1u : 0u);
        log::info("ANGLE next-startup preference={} persist={}; full restart required", enabled ? "ON" : "OFF", ok == 1 ? "PASS" : "FAIL");
    });
    listenForSettingChanges<bool>("diagnostic-report", [](bool enabled) {
        log::info("ANGLE diagnostic logging: {}", enabled ? "ON" : "OFF");
        if (enabled) logBridgeSnapshot();
    });
}
