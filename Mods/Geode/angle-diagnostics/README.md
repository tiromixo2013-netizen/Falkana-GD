# Falkana ANGLE Diagnostics — Geode-only build

This deliverable is a `.geode` mod for the user's existing Geometry Dash Android 2.2081 installation. It does not replace the game APK.

## v0.3.0

- Probes the current EGL display/context and reads EGL vendor/version plus GL vendor/renderer/version when a current context is available on the Geode callback thread.
- Labels ANGLE identity only when EGL/GL strings explicitly identify ANGLE.
- Continues to consume the optional native bridge ABI and reports bootstrap, Cocos dispatch, Vulkan queue and presentation flags only when the bridge supplies them.
- Reports unavailable context or bridge state as NOT_VERIFIED.

## Activation limitation

A normal Geode mod is loaded after the Android host has begun EGL/GLES initialization. It cannot retroactively replace the already-created EGL context or safely redirect Cocos GLES imports after binding. The `enable-angle` setting is therefore a startup-request handoff for an early bridge; it is not, by itself, an ANGLE switch. On a stock non-debuggable, non-rooted app, Android's system ANGLE driver-selection mechanism cannot be assumed available to this mod.

This package does **not** claim to activate ANGLE by itself. It provides mod-only runtime identification and diagnostics without changing the APK or relying on root/debuggable system configuration.

## Build

Geode 5.11.2, Geometry Dash Android 2.2081, Android64.
