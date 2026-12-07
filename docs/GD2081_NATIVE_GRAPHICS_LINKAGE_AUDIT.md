# Geometry Dash 2.2081 — native graphics linkage audit

## Input identity
- Original APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`
- Native ELF: original ARM64 `libcocos2dcpp.so`
- ELF Build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- SONAME: `libcocos2dcpp.so`

## Verified ELF linkage
- DT_NEEDED includes `libfmod.so`, `libGLESv2.so`, `liblog.so`, `libz.so`, `libdl.so`, `libstdc++.so`, `libm.so`, and `libc.so`.
- The ELF has 84 undefined `gl*` dynamic imports from the GLESv2 interface.
- No direct `libEGL.so` DT_NEEDED entry and no undefined `egl*` imports were found in this ELF.
- JNI exports include `JNI_OnLoad`, `Java_org_cocos2dx_lib_Cocos2dxRenderer_nativeInit`, and `Java_org_cocos2dx_lib_Cocos2dxRenderer_nativeRender`.

## Interpretation (bounded)
- Java's audited `GLSurfaceView` owns the EGL surface/context lifecycle at the host layer.
- The native game library links against the GLESv2 SONAME and imports GLES entry points directly.
- This is consistent with EGL being managed by the Java/framework GLSurfaceView path while native rendering calls resolve through `libGLESv2.so`.
- ELF import tables alone do not reveal which vendor implementation is selected at runtime, nor prove that ANGLE can be substituted by simply copying shared libraries into the APK.

## Consequences for an ANGLE integration
1. A viable path must make the EGL objects created/current in the Java GLSurfaceView path belong to ANGLE, while the native library's `libGLESv2.so` imports dispatch to the matching ANGLE GLES implementation.
2. The EGL and GLES sides must not be split across incompatible implementations. A system EGL context combined with unrelated ANGLE GLES entry points (or the reverse) is not accepted.
3. Because the Java code uses standard Android `GLSurfaceView` and has no custom EGL factory in the audited classes, the next experiment must establish a supported way to select/host ANGLE for both interfaces before changing the retail APK.
4. Preserve the original `libcocos2dcpp.so` byte-for-byte, its SONAME, JNI entry points, and original `fmod` load order.
5. Acceptance remains on-device evidence: ANGLE EGL vendor/version, ANGLE GLES vendor/renderer, Vulkan device selection, and actual retail-game frame submit/present evidence.

## Explicit non-claims
- No proof yet that the current APK loads ANGLE.
- No proof yet that retail Geometry Dash submits Vulkan frames.
- No retail APK modification or replacement native library is produced by this audit.
