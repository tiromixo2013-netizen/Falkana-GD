# Retail Geometry Dash 2.2081 — ANGLE/Vulkan integration

Status: ANGLE runtime bridge prototype added; retail Geometry Dash is not yet wired to it.

## Target architecture

Keep the original Geometry Dash 2.2081 Cocos2d-x engine and game logic. ANGLE is the GLES-to-Vulkan translation layer. The target path is:

`Geometry Dash GLES calls -> packaged ANGLE GLES dispatch -> ANGLE EGL Vulkan backend -> Android Vulkan driver/GPU`

The original ARM64 `libcocos2dcpp.so` remains the immutable reference:
- SHA-256: `dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7`
- Build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- DT_NEEDED contains `libGLESv2.so`; 84 undefined GLES imports; no EGL imports.

## Work committed on this branch

- `tests/angle-host-probe/app/src/main/cpp/angle_runtime_probe.cpp`: dynamically loads packaged `libEGL_angle.so` and `libGLESv2_angle.so`, explicitly requests `EGL_PLATFORM_ANGLE_TYPE_VULKAN_ANGLE`, creates an EGL context and ANativeWindow surface, clears and swaps frames, and logs EGL/GLES vendor, renderer and version.
- `ProbeActivity.java`: uses a SurfaceView and native surface lifecycle rather than Android GLSurfaceView, so the test owns the ANGLE EGL objects consistently.
- CMake does not link system EGL/GLES; entrypoints are resolved from the packaged ANGLE libraries.
- CI builds the ARM64 ANGLE Android library APK, extracts its `*_angle.so` libraries, bundles them in the probe APK, and checks the resulting ELF dependencies.

This probe is a native ANGLE/Vulkan runtime test. It is still not the Geometry Dash app and does not yet call the game's `nativeInit`/`nativeRender`.

## Retail host integration still required

The original game currently uses Android GLSurfaceView to create its EGL context and invokes Cocos renderer JNI callbacks. The original native library imports GLESv2 directly. The retail integration must:
1. Replace only the EGL/surface host boundary with the same ANGLE-owned native EGL runtime proven by the probe.
2. Keep the original `Cocos2dxRenderer.nativeInit/nativeRender` callbacks on the ANGLE context-owning render thread.
3. Ensure all 84 GLES imports in the original library resolve to the matching `libGLESv2_angle.so` implementation (a controlled DT_NEEDED rewrite or equivalent explicit dispatch is required; copying libraries is not enough).
4. Preserve ANativeWindow lifetime, pause/resume, context recreation, input, FMOD, assets, saves, physics, collisions and game update order.
5. Verify actual retail game frames reach ANGLE's Vulkan queue and present path on device.

No Axmol engine is used in the retail integration. Do not replace Cocos2d-x or game logic.

## Android driver-selection caveat

Android's platform ANGLE driver selection is documented for debuggable apps or rooted devices. That platform setting is not the intended shipping path for the user's non-root retail APK. The current prototype loads packaged ANGLE shared libraries directly.

Official references:
- https://chromium.googlesource.com/angle/angle/+/main/doc/DevSetupAndroid.md
- https://chromium.googlesource.com/angle/angle/+/main/include/EGL/eglext_angle.h
- https://chromium.googlesource.com/angle/angle/+/main/doc/DevSetup.md

## Acceptance criteria

Do not mark retail integration complete until:
- The probe logs ANGLE EGL vendor/version and ANGLE GLES renderer/version, and swaps frames through the requested Vulkan backend.
- The retail Geometry Dash process logs the same ANGLE identity.
- The original game library's GLES imports resolve to ANGLE, not the system GLES driver.
- ANGLE Vulkan queue submission/presentation is independently verified.
- Gameplay, audio, saves, pause/resume, orientation and surface recreation pass on-device.
