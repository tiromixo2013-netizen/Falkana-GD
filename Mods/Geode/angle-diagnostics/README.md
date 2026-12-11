# Falkana ANGLE EGL Handoff Experiment v0.6.5

Android ARM64 Geode mod for Geometry Dash 2.2081 / Geode 5.11.2.

## Default behavior

The mod stages and loads the pinned ANGLE Android ARM64 runtime as in v0.6.4. The new EGL/GLES handoff is off by default.

## Experimental setting

Enable Experimental ANGLE EGL/GLES handoff in the mod settings, then fully restart Geometry Dash.

When enabled, the mod attempts to:
1. Resolve ANGLE EGL/GLES exports from the packaged runtime.
2. Hook the Android system EGL entry points used by the Java GL host and forward them to ANGLE.
3. Request ANGLE_PLATFORM_ANGLE_TYPE_VULKAN explicitly; no silent OpenGL-backend fallback is allowed.
4. Let the Android GL host pass its actual ANativeWindow to ANGLE through eglCreateWindowSurface.
5. Wait until ANGLE eglMakeCurrent succeeds on the game GL thread.
6. Patch the original Cocos GLES relocation slots in memory to the matching ANGLE GLES entry points before the renderer callback continues.
7. Route eglSwapBuffers to ANGLE and report swap results.

No APK, manifest, Java class, original Cocos DSO, or on-disk game file is modified. Cocos GOT changes exist only in process memory and are owned by Geode patches.

## Important risk / stop condition

This is an experimental runtime interception path. It depends on Android's Java EGL14/GLSurfaceView calls passing through the exported libEGL entry points that the mod hooks. If the platform bypasses one of those entry points, EGL initialization can fail. The setting is opt-in. If the EGL lifecycle is not intercepted before the first Cocos draw, the mod automatically removes its EGL hooks and returns to system EGL. If ANGLE context creation itself fails after interception begins, disable the setting and restart to return to the v0.6.4 diagnostic-only behavior.

The mod does not report success merely because hooks are installed. A successful handoff requires:
- FALKANA_ANGLE_EGL_CALL eglGetDisplay and eglMakeCurrent observed.
- FALKANA_ANGLE_GLES_PATCH status=PASS slots=85.
- FALKANA_GOT SUMMARY with angle=85 and system_gles=0.
- FALKANA_PROBE GL_vendor / GL_renderer identify ANGLE.
- FALKANA_ANGLE_EGL_PRESENT reports successful swaps.
- Real gameplay, audio, touch, pause/resume and surface recreation work.

Until those checks pass on-device, v0.6.5 remains an experiment, not a confirmed ANGLE/Vulkan conversion.
