# Retail Geometry Dash — ANGLE GLES import dispatch spike

## Verified original host behavior

The audited 2.2081 package loads `fmod` and then `cocos2dcpp` in the static initializer of `GeometryJump`. Its `Cocos2dxGLSurfaceView` extends Android `GLSurfaceView`, requests an ES2 context, and installs `Cocos2dxRenderer`. The renderer forwards `nativeInit(width,height)`, `nativeRender()`, `nativeOnPause()`, and `nativeOnResume()`; touch input is queued to the GL thread. The original `libcocos2dcpp.so` has a `DT_NEEDED` entry for `libGLESv2.so`, 84 undefined GLES imports, and no EGL imports.

## Current experiment

The isolated probe now tests whether Android's linker can resolve GLES imports from a separate DSO to ANGLE when `libGLESv2_angle.so` is loaded first with `RTLD_GLOBAL`.

- `libgles_dispatch_probe.so` is linked against the NDK's `libGLESv2.so` stub, so its ELF retains `DT_NEEDED: libGLESv2.so`.
- The host loads ANGLE GLES globally, creates and makes current an ANGLE Vulkan EGL context, then loads the helper DSO.
- The helper invokes its imported `glGetString`, checks the actual resolved function address with `dladdr`, and reports the renderer.
- A PASS requires the function address owner to be `libGLESv2_angle.so` and the renderer string to contain `ANGLE`.

This experiment isolates the exact linker question that determines whether the original Cocos library can remain byte-for-byte unchanged while its GLES calls bind to ANGLE.

## Next retail-host sequence (not yet implemented)

1. Require the dispatch probe to PASS on the Samsung Galaxy A05. A build-only success is insufficient.
2. If it passes, package the same ANGLE binaries and load ANGLE GLES globally before the original `System.loadLibrary("cocos2dcpp")` call in `GeometryJump`'s static initialization sequence. The ANGLE EGL/GLES bridge must own the render context.
3. Replace the `GLSurfaceView` EGL owner with a controlled `SurfaceView`/native ANGLE render-thread host, while retaining the original Cocos renderer callbacks, input queue semantics, pause/resume behavior, FMOD lifecycle, and asset/save paths.
4. Load the original Cocos library only after the ANGLE GLES global preload, then prove its GLES relocations resolve to ANGLE. Record the resolved symbol owners in-process.
5. Invoke the original `nativeInit` and `nativeRender` callbacks on the same thread where the ANGLE context is current. Verify actual game frames swap through ANGLE's Vulkan backend.
6. Test gameplay, audio, touch, orientation, pause/resume, surface recreation, and save persistence on device.

## Stop conditions

- If the helper's GLES import resolves to system `libGLESv2.so`, do not proceed with the global-preload design.
- Do not mix system EGL objects with ANGLE EGL objects.
- Do not patch or rewrite `libcocos2dcpp.so` unless a separate explicit decision is made; the current acceptance target keeps its original SHA-256 and Build ID.
- Do not claim retail Geometry Dash is integrated until the game itself renders through ANGLE/Vulkan on device.

## CI build result

- Dispatch probe workflow run: [47946260751](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/47946260751) — success.
- The job downloaded ANGLE artifact from run `47935843957`, verified the four SHA-256 hashes, compiled the helper DSO, and verified that its ELF still declares `DT_NEEDED: libGLESv2.so`.
- APK SHA-256: `6dc408b0401ffdb88d8fa6b3525fa40ce9eae70a531d2c8b03846bcdfbf8615e`.
- This is a build/ELF validation result only. The runtime symbol-owner result is emitted when the APK is launched on the A05; it has not yet been observed in this CI run.
