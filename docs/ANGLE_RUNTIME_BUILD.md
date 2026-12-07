# Building the complete ANGLE Android ARM64 runtime

This build fetches Google's **full ANGLE source and DEPS-managed dependencies**, then compiles the Android package with the Vulkan renderer enabled. It does not merely build the GLSL-to-SPIR-V translator.

## What is built

- Official Android `AngleLibraries.apk` package.
- ARM64 shared libraries extracted from that APK (`libEGL_angle.so`, `libGLESv2_angle.so`, and other packaged ANGLE support libraries, depending on the upstream build).
- A build manifest containing the exact resolved upstream ANGLE commit.

The APK is the primary installable package for Android's system ANGLE-driver selection mechanism. The extracted shared libraries are for inspection and future native-host integration; copying them into a Geode mod directory does not automatically replace Android's GLES loader.

## Build locally (Linux)

Prerequisites: a Linux x86-64 host with enough free disk space for Chromium depot_tools, ANGLE and all third-party dependencies, Android SDK/NDK toolchains, and the compiled outputs. The script bootstraps depot_tools, runs `gclient sync` and hooks, then uses GN and autoninja.

```bash
bash scripts/build-angle-android-arm64.sh
```

Optional environment variables:

- `ANGLE_REVISION`: branch, tag, or commit; defaults to `main`.
- `ANGLE_JOBS`: parallel Ninja jobs; defaults to `2`.
- `ANGLE_WORKSPACE`: checkout/build workspace.
- `ANGLE_ARTIFACT_DIR`: output directory.

Outputs:

```
angle-artifacts/angle-runtime-arm64/AngleLibraries.apk
angle-artifacts/angle-runtime-arm64/lib/arm64-v8a/*.so
angle-artifacts/angle-runtime-arm64/BUILD-MANIFEST.txt
angle-artifacts/angle-runtime-arm64.zip
```

## GitHub Actions

The workflow `.github/workflows/angle-android-arm64.yml` builds on pushes to the dedicated branch and supports manual dispatch. It uploads:
- `angle-android-arm64-vulkan-runtime` (ZIP containing APK, ARM64 .so files and manifest).
- `angle-libraries-android-apk` (the APK alone).

The build is intentionally isolated from the Geometry Dash runtime and other Falkana pull requests. The workflow may take a long time and consume substantial CI storage/time because ANGLE uses Chromium's GN/depot_tools dependency system.

## Device validation

The official Android ANGLE package can be installed on Android 10+ devices, but system driver selection is restricted to debuggable applications or rooted devices. The app must be launched by the Java runtime; this limitation is documented by upstream ANGLE.

For our first test, use the standalone debuggable Falkana Vulkan Probe APK, not the retail Geometry Dash package. Confirm that the ANGLE logs identify the Vulkan backend and Adreno GPU. Then extend the probe to submit and present an actual frame.

Example package check:

```sh
adb install -r -d --force-queryable AngleLibraries.apk
adb shell pm path org.chromium.angle
```

Driver selection for a debuggable probe app must be scoped to that package and is documented in the ANGLE Android setup guide. Do not enable ANGLE globally.

## Important integration boundary

A normal Geode mod cannot transparently replace the app's `libGLESv2.so` dependency by shipping another library file. The eventual Geometry Dash integration still needs a tested system-driver selection path or a native host/loader that owns EGL/GLES dispatch and context lifecycle. The original `libcocos2dcpp.so`, game ABI, physics, collisions and update sequence remain untouched in this phase.

## Upstream references

- [Google ANGLE source](https://chromium.googlesource.com/angle/angle/)
- [ANGLE Android build and package instructions](https://android.googlesource.com/platform/external/angle/+/HEAD/doc/DevSetupAndroid.md)
- [ANGLE overview and supported Vulkan backend](https://github.com/google/angle)
