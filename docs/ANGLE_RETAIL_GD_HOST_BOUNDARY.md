# Falkana host vs. retail Geometry Dash runtime: integration boundary

## Verified current Falkana Android host

The current `falkana-core` Android APK is a standalone Axmol application:
- Manifest launcher Activity: `dev.axmol.app.AppActivity`.
- `AppActivity` extends `dev.axmol.lib.AxmolActivity`.
- Native library metadata names `Falkana`.
- Manifest requires Vulkan 1.1.
- The Android host does not declare the original Geometry Dash `GeometryJump` Activity or its `Cocos2dxGLSurfaceView` / `Cocos2dxRenderer` classes.

Therefore the successful `falkana-vk-arm64-debug` artifact proves that the Axmol-based Falkana Vulkan test application builds. It does not contain a demonstrated retail Geometry Dash 2.2081 runtime, and must not be presented as a modified Geometry Dash APK.

## Original Geometry Dash host facts

The separate APK lifecycle audit identifies the retail game's `GeometryJump` Activity and Cocos2d-x `Cocos2dxGLSurfaceView` / `Cocos2dxRenderer` lifecycle. The native `libcocos2dcpp.so` imports GLES entry points and relies on the original Java/EGL lifecycle.

The integration target must therefore be a separate, explicitly named retail-GD integration variant that:
1. Preserves the original `GeometryJump` Activity semantics, Cocos view/renderer callbacks, input dispatch, pause/resume, audio setup, assets, and save paths.
2. Routes EGL display/config/context/window-surface creation and GLES symbol resolution consistently through the packaged ANGLE runtime.
3. Keeps the original `libcocos2dcpp.so` byte-for-byte identical and records its hash/BuildID.
4. Packages ANGLE's exact transitive Android runtime dependencies and validates load order, SONAMEs, linker namespaces, ABI, and symbol versions.
5. Proves from runtime diagnostics that the retail game's GL calls execute in ANGLE and that ANGLE selects its Vulkan backend/device and submits/presents real game frames.
6. Has a fallback path to the system GLES driver if ANGLE initialization fails, without changing gameplay behavior.

## Non-goals

- Do not use Axmol to replace Cocos2d-x or to recreate Geometry Dash gameplay.
- Do not port/rewrite the original game's physics, collision code, update scheduler, triggers, or player movement into Falkana.
- Do not infer retail-GD integration from a successful standalone Vulkan probe or Falkana APK build.

## Immediate implementation gate

Before producing a retail-GD APK, build an isolated Android host patch against the exact original APK sources/decompiled classes and test that it can create an ANGLE-owned EGL context/surface while preserving the original Cocos renderer lifecycle. If Java EGL factory hooks cannot route all calls into ANGLE on the target Android version, use a controlled native EGL/GLES dispatch layer with explicit ownership and no mixed system/ANGLE objects. Only after this is validated should the ANGLE shared libraries be packaged into the retail-GD test variant.
