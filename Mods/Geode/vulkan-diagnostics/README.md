# Falkana Native Vulkan 1.1 Diagnostics

Android ARM64 Geode diagnostic mod for Geometry Dash 2.2081 / Geode 5.11.2.

## What this build actually does

- Loads the Android system Vulkan loader (`libvulkan.so`) dynamically.
- Checks Vulkan loader API 1.1 and required Android surface extensions.
- Observes the original EGL lifecycle without redirecting or replacing system EGL.
- Captures the Geometry Dash `ANativeWindow` and correlates the actual Cocos GL thread, EGL context, and surface.
- Waits for the game GL thread to unbind its EGL context and destroy the exact game EGL surface before attempting Vulkan surface creation. It never forces EGL release.
- When that release is observed, attempts Vulkan instance, Android surface, physical-device, graphics/present queue, logical-device, and swapchain bring-up.

## What it does not do

- It does not translate Cocos GLES calls into Vulkan.
- It does not replace the Geometry Dash renderer or submit/present Geometry Dash frames through Vulkan.
- It does not claim that a Vulkan instance or swapchain alone proves game rendering.
- It does not load ANGLE or redirect EGL to ANGLE.
- It does not modify or repackage the retail APK.

The current Geode log reported `FALKANA_VK_EARLY_BRIDGE status=NOT_VISIBLE_TO_GEODE`, and the handoff was not armed. The GL thread/context/surface correlation was validated, but all 85 Cocos GLES relocation slots still resolved to the Android system GLES library. This is evidence for a safe diagnostic boundary, not a completed renderer handoff.

## Test procedure

1. Install this `.geode` package with Geode 5.11.2.
2. Launch Geometry Dash and reach the main menu.
3. Keep the game running long enough for the non-forcing EGL ownership-release observation to finish; if the game never destroys its EGL surface, the Vulkan probe correctly reports `DEFERRED`.
4. Close the game normally and upload the complete Geode log.

## Requirements before claiming Native Vulkan rendering

A later implementation must provide a supported pre-Cocos native bootstrap or another verified Geode-compatible mechanism, a real GLES-to-Vulkan translation layer for the Cocos calls, and a safe surface/lifecycle handoff. It must then demonstrate actual Geometry Dash frame submission and presentation through Vulkan while preserving gameplay, audio, touch, pause/resume, and surface recreation.

This package is diagnostics only. CI build success is not on-device Vulkan rendering proof.
