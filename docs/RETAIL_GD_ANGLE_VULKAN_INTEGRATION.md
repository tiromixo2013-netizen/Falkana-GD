# Retail Geometry Dash 2.2081 — ANGLE/Vulkan integration plan

Status: implementation spike; no retail ANGLE APK is claimed yet.

## Target

Keep the original Geometry Dash 2.2081 Cocos2d-x engine and game logic. ANGLE is the graphics translation layer: GLES 2.0 calls from the original renderer must execute through ANGLE's Vulkan backend and present to the original game's Android surface.

The original ARM64 `libcocos2dcpp.so` remains the immutable reference:
- SHA-256: `dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7`
- Build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- DT_NEEDED contains `libGLESv2.so`; 84 undefined GLES imports; no EGL imports.

## Android ANGLE deployment finding

The official ANGLE Android instructions state that platform ANGLE driver selection is available only to debuggable apps or rooted devices, and ANGLE is discovered from an installed ANGLE package by Android's Java runtime. This is a diagnostic path, not a shippable self-contained route for a normal non-root release APK.

References:
- https://github.com/google/angle/blob/main/doc/DevSetupAndroid.md
- https://github.com/google/angle/blob/main/doc/DevSetup.md

## Required in-app route

A self-contained APK needs one coherent ANGLE-owned EGL + GLES path. The existing retail host uses framework GLSurfaceView, which creates the EGL objects, while the original native library imports GLESv2 symbols. A simple copy/rename of `libEGL_angle.so` and `libGLESv2_angle.so` cannot guarantee that both sides resolve to the same implementation.

The next implementation experiment must therefore establish, on Android 15:
1. A supported way to create and own the game's EGL display/config/context/window surface through the packaged ANGLE Vulkan backend.
2. A matching GLES symbol dispatch for all 84 original native imports.
3. Correct ANativeWindow/surface lifetime and Cocos renderer-thread ownership across pause/resume/recreation.
4. No mixed system-EGL and ANGLE-EGL objects.
5. ANGLE Vulkan device selection and real queue submit/present evidence.

If this requires a custom native surface/renderer bridge, preserve the original Cocos2d-x game engine, JNI game entry points, physics, collision, update order, input, FMOD, assets and saves. Do not replace the engine with Axmol.

## Probe status

The current `tests/angle-host-probe` is only a platform-driver diagnostic. It links the system `libGLESv2.so` SONAME and does not bundle ANGLE. It must not be described as an embedded ANGLE build.

The probe's previous CI compile failure was a missing `<cstdio>` include for `std::snprintf`; this was fixed in commit `476bd9c4aa0db71eb9516ad8416a8f5fea9de96bd57c09a1668c766531bea16e`. A new CI run for that commit has not yet been observed.

## Acceptance

Do not mark integration complete until the actual retail Geometry Dash process reports ANGLE EGL/GLES vendor and renderer, ANGLE's Vulkan backend and physical device, and verified game-frame Vulkan queue submissions/presents. Preserve a hash/build-ID comparison for the original game library and test gameplay/audio/save/lifecycle behavior on-device.
