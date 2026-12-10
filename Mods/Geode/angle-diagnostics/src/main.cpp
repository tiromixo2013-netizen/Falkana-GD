#include <Geode/Geode.hpp>
#include <Geode/modify/CCDirector.hpp>
#include <dlfcn.h>
#include <time.h>
#include <atomic>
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
std::atomic<std::uint64_t> g_modLoadedNs{0};
std::atomic<bool> g_firstSceneRecorded{false};
std::uint64_t monotonicNs() {
    timespec ts{};
    if (clock_gettime(CLOCK_MONOTONIC, &ts) != 0) return 0;
    return static_cast<std::uint64_t>(ts.tv_sec) * 1000000000ull + static_cast<std::uint64_t>(ts.tv_nsec);
}
bool containsAngle(const char* s) {
    if (!s) return false;
    const std::string v(s);
    return v.find("ANGLE") != std::string::npos || v.find("Angle") != std::string::npos;
}
void logCurrentGraphicsContext(const char* stage) {
    auto gd = reinterpret_cast<EGLGetCurrentDisplayFn>(dlsym(RTLD_DEFAULT, "eglGetCurrentDisplay"));
    auto gc = reinterpret_cast<EGLGetCurrentContextFn>(dlsym(RTLD_DEFAULT, "eglGetCurrentContext"));
    auto qe = reinterpret_cast<EGLQueryStringFn>(dlsym(RTLD_DEFAULT, "eglQueryString"));
    auto gg = reinterpret_cast<GLGetStringFn>(dlsym(RTLD_DEFAULT, "glGetString"));
    if (!gd || !gc || !qe || !gg) { log::warn("TIMING {}: EGL/GLES query exports unavailable", stage); return; }
    void* display = gd();
    void* context = gc();
    if (!display || !context) { log::warn("TIMING {}: no current EGL display/context on this thread", stage); return; }
    const char* ev = qe(display, EGL_VENDOR);
    const char* eversion = qe(display, EGL_VERSION);
    const char* gv = reinterpret_cast<const char*>(gg(FALKANA_GL_VENDOR));
    const char* gr = reinterpret_cast<const char*>(gg(FALKANA_GL_RENDERER));
    const char* gversion = reinterpret_cast<const char*>(gg(FALKANA_GL_VERSION));
    const bool angle = containsAngle(ev) || containsAngle(gv) || containsAngle(gr);
    log::info("TIMING {}: EGL_vendor={} EGL_version={}", stage, ev ? ev : "unknown", eversion ? eversion : "unknown");
    log::info("TIMING {}: GL_vendor={} renderer={} version={}", stage, gv ? gv : "unknown", gr ? gr : "unknown", gversion ? gversion : "unknown");
    log::info("TIMING {}: context={} renderer_identity={}", stage, context, angle ? "ANGLE_REPORTED" : "NON_ANGLE_OR_UNIDENTIFIED");
}
void recordFirstCocosScene() {
    if (g_firstSceneRecorded.exchange(true)) return;
    const auto sceneNs = monotonicNs();
    const auto loadedNs = g_modLoadedNs.load();
    const auto deltaMs = (sceneNs >= loadedNs && loadedNs != 0) ? static_cast<double>(sceneNs - loadedNs) / 1000000.0 : -1.0;
    log::info("========== FALKANA ANGLE TIMING PROBE ==========");
    log::info("event=FIRST_COCOS_SCENE_DRAW monotonic_ns={} geode_loaded_to_first_scene_ms={:.3f}", sceneNs, deltaMs);
    log::info("TIMING boundary: first Cocos scene draw only; not the exact first eglCreateContext/eglMakeCurrent or first GLES PLT call.");
    logCurrentGraphicsContext("FIRST_COCOS_SCENE_DRAW");
    log::info("=================================================");
}
void logBridgeSnapshot() {
    auto get = reinterpret_cast<FalkanaAngleGetDiagnosticsV1Fn>(dlsym(RTLD_DEFAULT, "falkana_angle_get_diagnostics_v1"));
    if (!get) { log::warn("ANGLE bridge export missing; EGL/GLES route is NOT_VERIFIED"); logCurrentGraphicsContext("GEODE_LOADED"); return; }
    const auto* d = get();
    if (!d || d->abi_version != FALKANA_ANGLE_BRIDGE_ABI_V1 || d->struct_size < sizeof(FalkanaAngleDiagnosticsV1)) { log::error("ANGLE bridge ABI mismatch"); return; }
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
    logCurrentGraphicsContext("GEODE_LOADED");
}
void syncPreference() {
    const bool enabled = Mod::get()->getSettingValue<bool>("enable-angle");
    auto set = reinterpret_cast<FalkanaAngleSetStartupRequestV1Fn>(dlsym(RTLD_DEFAULT, "falkana_angle_set_startup_request_v1"));
    if (!set) { log::warn("ANGLE preference={} saved by Geode only; no native early bridge is connected", enabled ? "ON" : "OFF"); return; }
    const int ok = set(enabled ? 1u : 0u);
    log::info("ANGLE next-startup preference={} bridge_persist={}", enabled ? "ON" : "OFF", ok == 1 ? "PASS" : "FAIL");
}
}
class $modify(FalkanaTimingDirector, CCDirector) {
    void drawScene() {
        recordFirstCocosScene();
        CCDirector::drawScene();
    }
};
$on_mod(Loaded) {
    g_modLoadedNs.store(monotonicNs());
    log::info("TIMING event=GEODE_MOD_LOADED monotonic_ns={} early_load_metadata=enabled", g_modLoadedNs.load());
    syncPreference();
    if (Mod::get()->getSettingValue<bool>("diagnostic-report")) {
        log::info("========== FALKANA ANGLE DIAGNOSTIC v0.4.0 ==========");
        logBridgeSnapshot();
        log::info("Probe scope: Geode-loaded timestamp + first Cocos draw timestamp + current EGL/GL identity.");
        log::info("Not measured: exact first eglCreateContext, eglMakeCurrent, or first Cocos GLES import call.");
        log::info("====================================================");
    }
    listenForSettingChanges<bool>("enable-angle", [](bool enabled) {
        auto set = reinterpret_cast<FalkanaAngleSetStartupRequestV1Fn>(dlsym(RTLD_DEFAULT, "falkana_angle_set_startup_request_v1"));
        if (!set) { log::warn("ANGLE preference changed to {}; no early bridge exists; no renderer switch was performed", enabled ? "ON" : "OFF"); return; }
        const int ok = set(enabled ? 1u : 0u);
        log::info("ANGLE next-startup preference={} persist={}; full restart required", enabled ? "ON" : "OFF", ok == 1 ? "PASS" : "FAIL");
    });
    listenForSettingChanges<bool>("diagnostic-report", [](bool enabled) {
        log::info("ANGLE diagnostic logging: {}", enabled ? "ON" : "OFF");
        if (enabled) logBridgeSnapshot();
    });
}