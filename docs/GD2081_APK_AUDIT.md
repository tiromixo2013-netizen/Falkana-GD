# Geometry Dash 2.2081 APK audit

Audit date: 2026-12-07

## Source integrity

- Source: `Geometry_Dash_2.2081.apk` retrieved from the project's existing Dropbox file by GitHub Actions.
- Workflow run: `47862259620`, run number 28, branch `falkana-core`.
- Downloaded size: `179868202` bytes.
- SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`.
- ZIP integrity test: passed.
- Full APK preserved as workflow artifact `gd2081-original-apk`, artifact ID `16079496000` (temporary retention; expires 2026-12-10).

## Manifest

| Field | Verified value |
|---|---|
| Package | `com.robtopx.geometryjump` |
| Version name | `2.2.144` |
| Version code | `41` |
| minSdkVersion | `23` |
| targetSdkVersion | `35` |
| compileSdkVersion | `35` |
| Launcher Activity | `com.robtopx.geometryjump.GeometryJump` |
| Native library metadata | `cocos2dcpp` |
| Required GLES version | OpenGL ES 2.0 (`0x00020000`) |

The manifest includes the main launcher intent filter and declares INTERNET, READ_PHONE_STATE, ACCESS_NETWORK_STATE, WRITE_EXTERNAL_STORAGE and ACCESS_WIFI_STATE permissions. Wi-Fi hardware is optional; GLES 2.0 is required.

## Native libraries

ARM64 libraries:

- `lib/arm64-v8a/libcocos2dcpp.so` — 19,077,352 bytes
- `lib/arm64-v8a/libfmod.so` — 1,179,784 bytes

ARMv7 variants are also packaged. The APK contains 6,148 `assets/` entries (168,096,817 uncompressed bytes) and no embedded OBB file.

The ARM64 game library:

- Build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- Imports 84 GLES symbols.
- Has no direct EGL imports.
- Direct ELF dependencies: `libfmod.so`, `libGLESv2.so`, `liblog.so`, `libz.so`, `libdl.so`, `libstdc++.so`, `libm.so`, `libc.so`.

## Java/Cocos rendering lifecycle evidence

DEX strings identify:

- `GeometryJump.java`
- `Cocos2dxGLSurfaceView`
- Android `GLSurfaceView` and `GLSurfaceView.Renderer`
- `setEGLContextClientVersion`
- `setPreserveEGLContextOnPause`
- Native callbacks `nativeRender`, `nativeOnPause`, `nativeOnResume`, plus input/text callbacks.

This means the Java/Cocos surface layer participates in EGL context and render lifecycle management even though `libcocos2dcpp.so` itself has no direct EGL imports. A correct ANGLE host must preserve this lifecycle and ensure the context used by the original game GLES calls is ANGLE-owned. Do not infer that loading an ANGLE GLES .so alone redirects the GLSurfaceView EGL context.

## Integration conclusion

1. Do not replace `libcocos2dcpp.so`, Cocos2d-x, or the Geometry Dash gameplay engine.
2. The key integration seam is the Java/Cocos `GLSurfaceView` and its EGL context factory/renderer lifecycle, plus native GLES symbol resolution.
3. Before coding the runtime loader, inspect the exact DEX class/method flow and all process-level library loads. Then prove ANGLE EGL ownership and GLES dispatch in one process.
4. Keep the original game library immutable. No speculative `DT_NEEDED` rewrite and no mixed system-EGL/ANGLE-GLES provider.
5. Acceptance still requires a real Geometry Dash frame submitted and presented by ANGLE's Vulkan backend on the target device, with original game behavior preserved.

## Binary discrepancy note

A separately supplied `libcocos2dcpp.so` has the same file size and Build ID as the APK-extracted ARM64 library but differs at 83 byte positions. The APK-extracted copy is the canonical source for this project until the discrepancy is explained. Matching Build IDs alone are not proof of byte identity.

## Artifact references

- Full APK artifact: [workflow run 47862259620](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/47862259620/artifacts/16079496000)
- Native analysis inputs: [workflow run 47862259620](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/47862259620/artifacts/16077393966)
