# Falkana ANGLE Vulkan runtime probe

This is an isolated ARM64 Android test app for the packaged ANGLE runtime. It is not Geometry Dash and is not a replacement game engine.

## What it does

- CI builds ANGLE for Android ARM64 with the Vulkan backend enabled.
- CI extracts ANGLE's packaged `libEGL_angle.so`, `libGLESv2_angle.so`, and related `*_angle.so` dependencies into the app's native library directory.
- The app creates a native `SurfaceView`; its JNI bridge loads the packaged ANGLE libraries directly with `dlopen`.
- The bridge requests `EGL_PLATFORM_ANGLE_TYPE_VULKAN_ANGLE`, creates the EGL display/config/context/window surface, renders a clear, and swaps buffers.
- Logcat tag: `FalkanaAngleProbe`.

## Device test

1. Install the generated `app-debug.apk` on the Android 15 ARM64 phone.
2. Launch **Falkana ANGLE Host Probe**.
3. Capture:
   `adb logcat -c`
   `adb logcat -s FalkanaAngleProbe:I FalkanaAngleProbe:E`
4. Confirm `ANGLE_EGL_VENDOR`, `ANGLE_GL_VENDOR`, `ANGLE_GL_RENDERER`, `ANGLE_GL_VERSION`, and `ANGLE_VULKAN_CONTEXT_READY=1`.
5. Confirm the surface continues presenting frames and repeat pause/resume and rotation tests.

## Limits

- A successful probe proves the packaged ANGLE libraries can create a Vulkan-backed EGL context and present a simple GLES frame on this device.
- It does not yet integrate the original Geometry Dash native library or prove the game's GLES symbols are redirected.
- It does not independently prove Vulkan queue submits unless ANGLE tracing or Android GPU/system tracing confirms them.
- The retail integration must preserve original Cocos2d-x, physics, collisions, update order, input, FMOD, assets and saves.

## GLES import dispatch check

The probe also builds `libgles_dispatch_probe.so`, a small independent native library whose ELF `DT_NEEDED` entry is the Android system name `libGLESv2.so`. After ANGLE's `libGLESv2_angle.so` is loaded with `RTLD_GLOBAL` and an ANGLE Vulkan context is current, the host loads this helper and records:

- `GLES_IMPORT_PROBE_SYMBOL_OWNER`: the actual DSO owning the helper's relocated `glGetString` function pointer (via `dladdr`).
- `GLES_IMPORT_PROBE_RENDERER`: renderer returned by that imported GLES call.
- `ANGLE_GLES_IMPORT_INTERPOSITION=PASS|FAIL`: PASS requires both the symbol owner to be `libGLESv2_angle.so` and the renderer string to identify ANGLE.

The retail integration must not assume global symbol interposition works merely because the probe APK builds. It must pass this runtime check on the A05 before using this strategy for the original Cocos library.

The dedicated workflow `.github/workflows/angle-gles-dispatch-probe.yml` downloads the exact ANGLE artifact from successful run `47935843957` and checks all four library hashes. It does not build ANGLE.
