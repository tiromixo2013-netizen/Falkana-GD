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

## Geode-packaged Native Vulkan bootstrap

- CI builds `libfalkana_vk_early_bridge.so` and `libfalkana_vulkan_backend.so` for Android ARM64 and embeds both under the mod's `resources/vulkan` folder.
- At `$on_mod(Loaded)`, the Geode mod copies the two DSOs into its private temp directory, validates that they are ARM64 ELF files, loads the bridge with `dlopen(RTLD_GLOBAL)`, and explicitly calls `falkana_vk_bootstrap_init_v1`.
- The explicit init entry point is required because a library opened with native `dlopen` does not rely on Java `JNI_OnLoad` being invoked.
- The bridge reads `files/falkana-vulkan-startup-request`; if ON, it loads the backend from the same runtime directory.
- The Geode setting **Request Native Vulkan at next launch** writes that app-private request file. It is restart-gated and does not switch a live renderer.

**Current boundary:** this restores the early Geode resource-loading/control path without APK modification. It does not yet prove on-device that the bridge loads before the first EGL window-surface creation. More importantly, the Cocos GOT patcher still has ANGLE-specific targets; a complete Native Vulkan GLES thunk table and EGL facade are not yet connected. Do not interpret `BOOTSTRAP=READY` as proof that Cocos frames render through Vulkan.
## Test procedure

1. Install this `.geode` package with Geode 5.11.2.
2. Launch Geometry Dash and reach the main menu.
3. Keep the game running long enough for the non-forcing EGL ownership-release observation to finish; if the game never destroys its EGL surface, the Vulkan probe correctly reports `DEFERRED`.
4. Close the game normally and upload the complete Geode log.

## Requirements before claiming Native Vulkan rendering

A later implementation must provide a supported pre-Cocos native bootstrap or another verified Geode-compatible mechanism, a real GLES-to-Vulkan translation layer for the Cocos calls, and a safe surface/lifecycle handoff. It must then demonstrate actual Geometry Dash frame submission and presentation through Vulkan while preserving gameplay, audio, touch, pause/resume, and surface recreation.

This package is diagnostics only. CI build success is not on-device Vulkan rendering proof.
