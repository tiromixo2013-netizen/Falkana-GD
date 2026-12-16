# Building the complete ANGLE Android ARM64 runtime

This build fetches Google's full ANGLE source and DEPS-managed dependencies, then compiles the Android package with the Vulkan renderer enabled. It does not merely build the GLSL-to-SPIR-V translator.

## Vulkan API target: 1.1 exactly

The intended core API contract is Vulkan 1.1:
- ANGLE's Vulkan renderer must declare VK_API_VERSION_1_1 as its minimum supported API version.
- It must also declare VK_API_VERSION_1_1 as its preferred/core API version.
- The build script checks both source constants after syncing upstream and fails closed if the upstream branch changes either value or moves the renderer source unexpectedly.
- At runtime ANGLE still checks the actual instance and physical-device API versions. A device exposing only Vulkan 1.0 will be rejected.

This does not disable optional Vulkan extensions that ANGLE may use. The core API level remains 1.1; extension availability is checked against the actual driver.

## What is built

- Official Android AngleLibraries.apk package.
- ARM64 shared libraries extracted from that APK (libEGL_angle.so, libGLESv2_angle.so, and other packaged ANGLE support libraries, depending on the upstream build).
- A build manifest containing the exact resolved upstream ANGLE commit and Vulkan 1.1 contract.
- `SHA256SUMS.txt` covering every extracted ARM64 shared library, for downstream artifact verification.

The APK is the primary installable package for Android's system ANGLE-driver selection mechanism. The extracted shared libraries are for inspection and future native-host integration; copying them into a Geode mod directory does not automatically replace Android's GLES loader.

## Build locally (Linux)

Prerequisites: a Linux x86-64 host with enough free disk space for Chromium depot_tools, ANGLE and all third-party dependencies, Android SDK/NDK toolchains, and the compiled outputs. The script bootstraps depot_tools, runs gclient sync and hooks, then uses GN and autoninja.

    bash scripts/build-angle-android-arm64.sh

Optional environment variables:
- ANGLE_REVISION: branch, tag, or commit; defaults to main.
- ANGLE_JOBS: parallel Ninja jobs; defaults to 2.
- ANGLE_WORKSPACE: checkout/build workspace.
- ANGLE_ARTIFACT_DIR: output directory.

Outputs:
- angle-artifacts/angle-runtime-arm64/AngleLibraries.apk
- angle-artifacts/angle-runtime-arm64/lib/arm64-v8a/*.so
- angle-artifacts/angle-runtime-arm64/BUILD-MANIFEST.txt
- angle-artifacts/angle-runtime-arm64.zip

## GitHub Actions

The workflow .github/workflows/angle-android-arm64.yml builds on pushes to the dedicated branch and supports manual dispatch. It uploads angle-android-arm64-vulkan-runtime (ZIP containing APK, ARM64 .so files and manifest) and angle-libraries-android-apk (the APK alone).

The build is intentionally isolated from the Geometry Dash runtime and other Falkana pull requests. The workflow may take a long time and consume substantial CI storage/time because ANGLE uses Chromium's GN/depot_tools dependency system.

## Device validation

The official Android ANGLE package can be installed on Android 10+ devices, but system driver selection is restricted to debuggable applications or rooted devices. The app must be launched by the Java runtime; this limitation is documented by upstream ANGLE.

For our first test, use the standalone debuggable Falkana Vulkan Probe APK, not the retail Geometry Dash package. Confirm that ANGLE initializes with Vulkan 1.1, logs the Vulkan backend and Adreno GPU, and then submit and present an actual frame. Record the physical device's reported Vulkan API version separately from the API version requested by ANGLE.

Example package check:

    adb install -r -d --force-queryable AngleLibraries.apk
    adb shell pm path org.chromium.angle

Driver selection for a debuggable probe app must be scoped to that package and is documented in the ANGLE Android setup guide. Do not enable ANGLE globally.

## Important integration boundary

A normal Geode mod cannot transparently replace the app's libGLESv2.so dependency by shipping another library file. The eventual Geometry Dash integration still needs a tested system-driver selection path or a native host/loader that owns EGL/GLES dispatch and context lifecycle. The original libcocos2dcpp.so, game ABI, physics, collisions and update sequence remain untouched in this phase.

## Upstream references

- Google ANGLE source: https://chromium.googlesource.com/angle/angle/
- ANGLE Vulkan renderer API-version contract: https://chromium.googlesource.com/angle/angle/+/main/src/libANGLE/renderer/vulkan/vk_renderer.cpp
- ANGLE Android build and package instructions: https://android.googlesource.com/platform/external/angle/+/HEAD/doc/DevSetupAndroid.md
- ANGLE overview and supported Vulkan backend: https://github.com/google/angle


## Android presentation handoff trace

The diagnostic branch `diagnostic/android-vulkan-present-trace` applies
`scripts/apply-angle-present-trace.py` to the fetched ANGLE source before GN
generation. It instruments the final Vulkan queue handoff in
`src/libANGLE/renderer/vulkan/CommandQueue.cpp`:

`WindowSurfaceVk::present` → `Renderer::queuePresent` →
`CommandQueue::queuePresent` → `vkQueuePresentKHR`.

The trace emits `FALKANA_VK_PRESENT` for the first four present requests and
then every 120 requests; failures are always logged. Each record includes the
sequence, VkResult, swapchain count, image index and wait-semaphore count.
It does not add GPU waits, readbacks, buffer operations, queue submissions or
synchronization changes.

Interpretation:
- `VK_SUCCESS`: the Vulkan presentation request was accepted by the
  presentation engine. This is stronger evidence than a successful
  `eglSwapBuffers`, but is not proof that SurfaceFlinger composed the frame
  or that the panel displayed it.
- `VK_ERROR_OUT_OF_DATE_KHR`, `VK_SUBOPTIMAL_KHR`,
  `VK_ERROR_SURFACE_LOST_KHR`, or another error: inspect swapchain
  recreation, Android surface lifetime and the native-window consumer path.
- No `FALKANA_VK_PRESENT` records while ANGLE EGL swaps continue: the
  application is not reaching this ANGLE Vulkan queue-present path, or the
  built runtime is not the patched binary.

The patch is diagnostic-only and remains unbuilt/unvalidated until the
Android ARM64 ANGLE workflow produces a new artifact and the device log is
captured. It does not claim SurfaceFlinger delivery.
