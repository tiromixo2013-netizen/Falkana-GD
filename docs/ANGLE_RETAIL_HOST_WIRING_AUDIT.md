# Retail ANGLE host-wiring audit

Date: 2026-12-10
Target: Geometry Dash Android 2.2081, ARM64
Branch: `angle-geode-diagnostics-v1`

## Finding

The current DEX-finalization step is not a retail ANGLE integration step. It copies classes from the diagnostic host APK into the retail APK, but it does not rewrite the retail `GeometryJump` startup sequence or install the ANGLE bootstrap before the original Cocos library is loaded.

The audited retail startup order is significant:

1. `GeometryJump` loads FMOD and then `cocos2dcpp` from its static initialization path.
2. `Cocos2dxGLSurfaceView` / `GLSurfaceView` owns the original EGL lifecycle.
3. `Cocos2dxRenderer` calls `nativeInit` and `nativeRender` from the original GL render thread.

The current `FalkanaAngleSurfaceView.surfaceCreated()` calls `FalkanaAngleBridge.nativeStartAngle()` later, after the Activity/view lifecycle has begun. The native start path then loads the proxy and ANGLE libraries. That is too late to guarantee that the already-loaded Cocos DSO's `DT_NEEDED: libGLESv2.so` imports bind to the proxy. Loading a proxy globally after Cocos relocation cannot retroactively change those bindings.

## Probe-versus-retail distinction

The standalone `ProbeActivity` creates its own ANGLE EGL context on a dedicated native thread. Its `loadRetailCocosFromAngleThread()` helper can load Cocos through Java, but the probe path is not the retail Activity lifecycle.

The retail SurfaceView path supplies a `Cocos2dxRenderer` class and the native loop can call its methods, but this only becomes a valid integration route if the bootstrap and Cocos load order are changed before the original Cocos DSO is loaded. A second EGL context owned by the probe is not evidence that the original retail GL view or retail Cocos renderer is using it.

## Required safe integration order

1. In the retail Java host's earliest startup/static initialization point, load a small native bootstrap before `System.loadLibrary("cocos2dcpp")`.
2. The bootstrap must load the packaged ANGLE GLES implementation and the `libGLESv2.so` proxy in a linker namespace where the subsequent Cocos DSO will resolve its imports to the proxy. Verify actual relocation owners; do not infer this from `RTLD_GLOBAL` alone.
3. Preserve FMOD-before-Cocos ordering and the original Cocos binary hash/Build ID.
4. Replace the original `GLSurfaceView` EGL owner with the controlled ANGLE Surface/native render-thread path before any original Cocos GL initialization. Do not allow the original view to create a competing system EGL context.
5. On the ANGLE context's current render thread, call the original Cocos `nativeInit`, `nativeRender`, pause/resume and touch entry points with the original lifecycle semantics.
6. Export the diagnostics ABI from the early bootstrap so the Geode mod can report observed state. Only the bootstrap may set PASS flags after checking real Cocos symbol owners, ANGLE EGL context identity, Vulkan queue submission, and successful presentation of Cocos frames.

## Immediate code issues to address before any retail APK build

- `finalize_integrated_dex.py` only appends DEX payloads; it does not invoke the retail Activity/smali patcher or wire the native startup bootstrap.
- The DEX-finalization workflow currently downloads a prior artifact and signs a repackaged APK. That artifact must not be labeled as a fully ANGLE-integrated retail build.
- The standalone probe's successful ANGLE Vulkan context and its Cocos `System.load` result are separate from proof that retail Cocos relocations resolve to ANGLE.
- The existing Geode module is only an ABI consumer. No early bootstrap currently exports `falkana_angle_get_diagnostics_v1` or `falkana_angle_set_startup_request_v1` in the retail process.

## Acceptance gates

A build may be called **retail ANGLE integrated** only when all are true in the actual Geometry Dash process:

- Original Cocos DSO identity matches the approved hash/Build ID.
- Every required Cocos GLES import resolves to the ANGLE proxy, with owners recorded from the Cocos DSO's actual relocation entries.
- The current EGL context used by Cocos is an ANGLE context.
- ANGLE reports Vulkan as its backend and a real Vulkan queue submission is observed.
- Cocos game frames, not a probe clear-screen, are successfully presented through that context.
- Gameplay, audio, touch, pause/resume, surface recreation and save persistence pass on device.
- Geode Logs show the bootstrap's runtime diagnostics through the shared ABI.

Until those gates pass, the correct status is **Geode diagnostics scaffold present; retail ANGLE startup wiring not integrated**.
