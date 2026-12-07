# Falkana ANGLE host probe

An isolated, debuggable Android test app. It deliberately mirrors the retail host's relevant boundary:
Java launches the Activity, Android `GLSurfaceView` owns EGL context/surface lifecycle, and a JNI native
shared library imports `libGLESv2.so` and issues GLES2 calls. It is not Geometry Dash and is not an
ANGLE-bundled APK.

## Device test

1. Install `app-debug.apk` on an Android 15 test phone.
2. In Developer options, open **Graphics driver preferences** (wording varies by Android build).
3. Select **Falkana ANGLE Host Probe** and choose ANGLE if the device exposes that option. If ANGLE is
   unavailable, record that; do not infer support.
4. Force-stop and relaunch the app.
5. Capture logs:
   `adb logcat -c`
   `adb logcat -s FalkanaAngleProbe:I`
6. Record `EGL_VENDOR`, `EGL_VERSION`, `NATIVE_GL_VENDOR`, `NATIVE_GL_RENDERER`,
   `NATIVE_GL_VERSION`, and `FIRST_NATIVE_GLES_FRAME`.
7. Repeat with the system/default driver for comparison.

## What this proves / does not prove

- A non-null ANGLE EGL/GLES vendor and renderer plus the native frame marker proves the Java-created
  EGL context and JNI GLES dispatch are operating together in this test process.
- It does not prove Vulkan submission/presentation unless Android GPU/system tracing or ANGLE-specific
  diagnostics independently confirm the Vulkan backend.
- It does not prove retail Geometry Dash integration. The original game APK and native library are
  not included or modified.
- The native library is linked against the platform `libGLESv2.so` SONAME on purpose; inspect the
  built ELF with `readelf -d` and `readelf -Ws` before interpreting runtime behavior.
