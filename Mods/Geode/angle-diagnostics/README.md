# Falkana ANGLE Vulkan Experiment — Geode mod

This is an in-process Geode mod for the original Geometry Dash Android 2.2081 installation. It does not modify or replace the APK.

## v0.5.0 experiment

The Android64 CI workflow downloads the exact four-library ARM64 ANGLE runtime used by the successful A05 Vulkan probe, verifies all SHA-256 hashes, and packages the binaries under the mod's resources folder declared in `mod.json`. The optional **Run isolated ANGLE Vulkan test** setting starts a worker-thread probe that:

1. Loads the packaged `libEGL_angle.so`, `libGLESv2_angle.so`, `libGLESv1_CM_angle.so`, and `libfeature_support_angle.so` from the Geode mod resources directory.
2. Requests an ANGLE display with the Vulkan backend.
3. Creates a small offscreen EGL pbuffer and GLES 2 context.
4. Executes a clear + `glFinish()`, records EGL/GL vendor, renderer and version, then destroys the test context.

The test is deliberately isolated from the original Cocos render thread. It must not call `eglMakeCurrent` on the game's thread, modify Cocos GOT/PLT relocations, install inline hooks, or switch the game's renderer.

## What a PASS means

`ANGLE_VULKAN_PBUFFER_PASS` means ANGLE created a Vulkan-backed offscreen context and completed a small GL workload. It does **not** mean Geometry Dash itself is rendering through ANGLE.

The following remain unverified until a separate integration path proves them in the original game:
- Cocos GLES relocation ownership by ANGLE.
- Original game's EGL context ownership by ANGLE.
- Original game-frame presentation through ANGLE/Vulkan.
- Touch, audio, pause/resume and surface recreation under ANGLE.

## Safety and fallback

The probe does not alter the current game EGL context. If ANGLE libraries are unavailable, it logs the exact failing stage and exits without changing the game renderer. The normal system GLES rendering path remains untouched.

## Build

Built as Android64 using the Geode SDK through `.github/workflows/build-angle-geode-android64.yml`. The workflow fetches the pinned ANGLE artifact from run `47935843957`; that source artifact expires on 2026-12-14, so it must be preserved or replaced with a durable verified source before future rebuilds.
