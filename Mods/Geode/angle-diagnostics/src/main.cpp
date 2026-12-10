#include <Geode/Geode.hpp>

using namespace geode::prelude;

namespace {
void writeAngleDiagnostic() {
    const bool requested = Mod::get()->getSettingValue<bool>("enable-angle");

    log::info("========== FALKANA ANGLE DIAGNOSTIC ==========");
    log::info("mod=falkana.angle-diagnostics version=v0.1.0");
    log::info("game=GeometryDash-Android-2.2081");
    log::info("angle.requested={} (saved preference)", requested ? "ON" : "OFF");

    // This Geode module is loaded after the game's EGL/GLES host has started.
    // It must never dlopen ANGLE here or claim that Cocos has been redirected.
    log::warn("angle.runtime_bridge=NOT_WIRED");
    log::warn("egl_context_owner=NOT_VERIFIED");
    log::warn("cocos_gles_dispatch=NOT_VERIFIED");
    log::warn("vulkan_queue_submission=NOT_VERIFIED");
    log::info("fallback=ORIGINAL_SYSTEM_GLES_UNCHANGED");
    log::info("diagnostic.result=GEODE_LOGGING_READY_RUNTIME_INTEGRATION_PENDING");
    log::info("==============================================");
}
}

$on_mod(Loaded) {
    if (Mod::get()->getSettingValue<bool>("diagnostic-report")) {
        writeAngleDiagnostic();
    }

    listenForSettingChanges<bool>("enable-angle", [](bool enabled) {
        log::info(
            "ANGLE startup preference changed to {}. A full restart is required; "
            "this Geode callback does not switch the active EGL/GLES driver.",
            enabled ? "ON" : "OFF"
        );
    });

    listenForSettingChanges<bool>("diagnostic-report", [](bool enabled) {
        log::info("ANGLE startup diagnostic logging: {}", enabled ? "ON" : "OFF");
        if (enabled) writeAngleDiagnostic();
    });
}
