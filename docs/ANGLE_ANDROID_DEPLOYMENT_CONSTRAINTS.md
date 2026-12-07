# Android ANGLE deployment constraints for retail Geometry Dash 2.2081

Status: research gate; no runtime integration is claimed.

## Verified retail host facts

- The original APK is Geometry Dash 2.2081, package `com.robtopx.geometryjump`.
- The original `libcocos2dcpp.so` is immutable for this integration: SHA-256 `dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7`, Build ID `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`.
- Its dynamic dependencies include `libGLESv2.so`, but not `libEGL.so`; it has 84 undefined GLES imports and zero undefined EGL imports.
- The Java host creates the EGL context through the original `GLSurfaceView` path and invokes native rendering through `Cocos2dxRenderer.nativeRender()`.
- FMOD is loaded before `cocos2dcpp`; preserve this order and the original lifecycle.

## Official Android ANGLE deployment constraint

ANGLE's Android developer documentation describes the platform ANGLE driver package and per-app driver selection. This mechanism is limited to debuggable apps or rooted/userdebug devices; the app must be launched by the Java runtime so Android can discover the installed ANGLE package. Therefore this is a valid diagnostic route, but it is not a standalone retail-APK deployment solution for an ordinary non-root device.

References:
- https://chromium.googlesource.com/angle/angle/+/refs/heads/main/doc/DevSetupAndroid.md
- https://source.android.com/docs/core/architecture/vndk/linker-namespace

## Consequences for the integration

1. Do not claim that copying or renaming `libEGL_angle.so` / `libGLESv2_angle.so` into the APK integrates ANGLE.
2. Do not assume the platform's ANGLE driver-selection settings are available to a non-debuggable, non-root retail install.
3. Preserve the original `GeometryJump`, `Cocos2dxGLSurfaceView`, `Cocos2dxRenderer`, FMOD order, and original native library while testing any loader/dispatch change.
4. Do not mix EGL objects or function dispatch from the Android system driver with ANGLE's driver.
5. Before implementation, prove which implementation satisfies the original Java-created EGL context and the native library's `libGLESv2.so` imports in the same process/linker namespace.
6. A test harness must report the EGL vendor/version, GLES vendor/renderer, Vulkan physical device, and successful Vulkan submit/present originating from the retail game process.

## Next engineering gate

Build a minimal Android loader probe that mirrors the retail host shape: Java-launched Activity, GLSurfaceView-owned EGL lifecycle, and a native shared library with a `DT_NEEDED: libGLESv2.so` dependency. Compare the platform-native driver and ANGLE selection only on a debuggable test package. Record the actual loaded library paths and renderer strings. This probe must not replace the retail game engine or modify its native library.

Only after the probe establishes a supported in-process dispatch route should the retail host integration be attempted. Until then, no retail ANGLE APK is considered built or validated.
