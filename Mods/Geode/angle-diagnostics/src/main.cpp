#include <Geode/Geode.hpp>
#include <dlfcn.h>
#include "angle_bridge_api.h"
using namespace geode::prelude;

namespace {
void logBridgeSnapshot() {
    auto get = reinterpret_cast<FalkanaAngleGetDiagnosticsV1Fn>(
        dlsym(RTLD_DEFAULT, "falkana_angle_get_diagnostics_v1"));
    if (!get) {
        log::warn("ANGLE bridge export missing; EGL/GLES route is NOT_VERIFIED");
        return;
    }
    const auto* d = get();
    if (!d || d->abi_version != FALKANA_ANGLE_BRIDGE_ABI_V1 ||
        d->struct_size < sizeof(FalkanaAngleDiagnosticsV1)) {
        log::error("ANGLE bridge ABI mismatch");
        return;
    }
    const auto f = d->flags;
    auto has = [f](std::uint32_t bit) { return (f & bit) != 0; };
    log::info("ANGLE ABI={} flags=0x{:08X} startup_requested={}",
        d->abi_version, f, d->startup_requested ? "ON" : "OFF");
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
    if (has(FALKANA_ANGLE_FALLBACK_SYSTEM_GLES))
        log::warn("ANGLE failed; original system GLES fallback active");
}
void syncPreference() {
    const bool enabled = Mod::get()->getSettingValue<bool>("enable-angle");
    auto set = reinterpret_cast<FalkanaAngleSetStartupRequestV1Fn>(
        dlsym(RTLD_DEFAULT, "falkana_angle_set_startup_request_v1"));
    if (!set) {
        log::warn("ANGLE preference={} stored by Geode only; early bridge setter missing",
            enabled ? "ON" : "OFF");
        return;
    }
    const int ok = set(enabled ? 1u : 0u);
    log::info("ANGLE next-startup preference={} bridge_persist={}",
        enabled ? "ON" : "OFF", ok == 1 ? "PASS" : "FAIL");
}
}
$on_mod(Loaded) {
    syncPreference();
    if (Mod::get()->getSettingValue<bool>("diagnostic-report")) {
        log::info("========== FALKANA ANGLE DIAGNOSTIC ==========");
        log::info("mod=falkana.angle-diagnostics version=v0.2.0 game=GeometryDash-Android-2.2081");
        logBridgeSnapshot();
        log::info("==============================================");
    }
    listenForSettingChanges<bool>("enable-angle", [](bool enabled) {
        auto set = reinterpret_cast<FalkanaAngleSetStartupRequestV1Fn>(
            dlsym(RTLD_DEFAULT, "falkana_angle_set_startup_request_v1"));
        if (!set) {
            log::warn("ANGLE preference changed to {}; bridge missing; no live switch performed",
                enabled ? "ON" : "OFF");
            return;
        }
        const int ok = set(enabled ? 1u : 0u);
        log::info("ANGLE next-startup preference={} persist={}; full restart required",
            enabled ? "ON" : "OFF", ok == 1 ? "PASS" : "FAIL");
    });
    listenForSettingChanges<bool>("diagnostic-report", [](bool enabled) {
        log::info("ANGLE diagnostic logging: {}", enabled ? "ON" : "OFF");
        if (enabled) logBridgeSnapshot();
    });
}
