# Falkana ANGLE Diagnostics — Geode module

Geode-side settings and diagnostics for Geometry Dash Android 2.2081.

## Settings
- enable-angle: saved startup request, default OFF. It is not a live renderer switch. The early Android bridge must persist it and consume it before EGL initialization.
- diagnostic-report: writes a startup snapshot to Geode's log.

## Runtime bridge ABI
The mod resolves two optional C exports from the process-wide symbol scope:
- falkana_angle_get_diagnostics_v1()
- falkana_angle_set_startup_request_v1(uint32_t enabled)

The ABI layout is in src/angle_bridge_api.h. The early Android bootstrap must export these functions with default visibility. The setter persists the request for the next process launch; it must never switch an already-created EGL context.

Only the native bootstrap may set PASS flags, and only after observing the corresponding runtime event. Loading ANGLE libraries alone is insufficient.

## Important retail-host boundary
The current APK finalization helper only copies host DEX files into the retail APK. It does not by itself replace the retail GeometryJump/Cocos EGL lifecycle or call the native ANGLE bridge before EGL creation. The early-startup Java/native hook remains a separate required integration step. The standalone probe's successful Vulkan context is not proof that retail Cocos frames use ANGLE.

## Current status
The Geode side has the ABI consumer and startup-preference handoff. The early Android bootstrap still needs to implement/export the ABI and connect it to the retail Cocos EGL lifecycle. Until then, logs correctly report a missing bridge rather than a false PASS.

## Build
The repository has no pinned Geode SDK checkout or Geode CI build workflow yet. A .geode artifact is not claimed.
