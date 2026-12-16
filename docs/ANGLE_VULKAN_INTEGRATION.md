# ANGLE-to-Vulkan integration options for Falkana-GD

## Decision

Use **ANGLE's complete GLES/EGL implementation with its Vulkan renderer** as the first compatibility route. Do not confuse this with ANGLE's standalone GLSL shader translator.

ANGLE's full runtime implements GLES/EGL entry points and translates GLES API work to a selected backend. Its Vulkan renderer is the relevant backend. The standalone shader translator can produce SPIR-V, but it does not implement EGL, GLES object/state semantics, resource lifetime, synchronization, or presentation; it is not a drop-in renderer.

Upstream:
- https://github.com/google/angle
- Android setup / system-driver selection: https://github.com/google/angle/blob/main/doc/DevSetupAndroid.md
- Backend overview: https://github.com/google/angle/blob/main/README.md

## Integration choices

### A. Android system ANGLE driver (fastest validation path)

Android 10+ can load ANGLE as the GLES driver for selected apps when the OS build provides a compatible ANGLE package. The upstream Android instructions note that this mechanism is limited to debuggable apps or rooted devices, and apps must be launched through the Java runtime.

Use this path first with the standalone `org.falkana.vulkanprobe` debug APK. It is debuggable and therefore a suitable test target. It does not establish that the retail Geometry Dash package can opt in.

Typical checks / test commands (only after confirming the ANGLE package exists):

```sh
adb shell pm path org.chromium.angle
adb shell settings get global angle_debug_package
adb shell settings put global angle_debug_package org.chromium.angle
adb shell settings put global angle_gl_driver_selection_pkgs org.falkana.vulkanprobe
adb shell settings put global angle_gl_driver_selection_values angle
adb shell monkey -p org.falkana.vulkanprobe 1
adb logcat -d | grep -i -E 'ANGLE|Vulkan|FalkanaVkProbe'
```

A positive ANGLE log must identify a Vulkan renderer/device (for example, a Vulkan renderer string naming the Adreno GPU). Merely seeing the ANGLE package or a successful app launch is not proof that ANGLE's Vulkan backend was selected.

Restore settings after testing:

```sh
adb shell settings delete global angle_debug_package
adb shell settings delete global angle_gl_driver_selection_pkgs
adb shell settings delete global angle_gl_driver_selection_values
```

Do not enable ANGLE globally. Keep selection limited to the probe package.

### B. Bundle ANGLE's full runtime with a Falkana host (longer-term)

Build/package the full Android ANGLE runtime (EGL + GLESv2 + Vulkan renderer) as part of a host application that explicitly initializes ANGLE and selects the Vulkan backend through ANGLE's EGL platform-selection extensions.

This requires:
- matching Android ABI and NDK/toolchain;
- ANGLE's GN build and its dependencies (not a simple CMake FetchContent library);
- correct EGL display/config/context/window-surface creation;
- ensuring the game's GLES/EGL imports resolve to the ANGLE runtime;
- correct Android native-window and lifecycle ownership;
- packaging/licensing and size review.

A Geode mod cannot simply copy `libGLESv2.so` into its mod folder and expect Android's dynamic linker to replace the platform library. The game has already loaded its EGL/GLES dependencies, and Geode does not automatically rewrite ELF DT_NEEDED bindings. Any in-process integration needs an explicit, tested loader/dispatch/hook strategy and must preserve EGL and GL context semantics.

### C. ANGLE shader translator only (not enough on its own)

ANGLE's `angle_shader_translator` / compiler library can translate GLSL ES shader source to SPIR-V. It is useful later inside Falkana's own renderer, but it is not a GLES-to-Vulkan runtime and cannot independently render Geometry Dash.

## Recommended staged plan

1. Build and run the standalone Vulkan probe on the target phone. Record loader/device/surface/swapchain results.
2. Check whether the phone exposes `org.chromium.angle`. If present, select ANGLE only for the debuggable Vulkan probe and verify logcat explicitly reports ANGLE's Vulkan renderer.
3. If the system ANGLE package is absent or cannot be selected, build the upstream ANGLE Android package in CI and test it on the probe. Do not assume sideloading alone enables retail, non-debuggable apps.
4. Once ANGLE Vulkan is proven on the device, decide between:
   - system-driver opt-in for a debuggable Falkana host; or
   - a dedicated Falkana host/loader that owns EGL and loads bundled ANGLE.
5. Only then prototype routing Geometry Dash's GLES imports through that runtime. Keep the original `libcocos2dcpp.so`, game logic, physics, collisions, and update sequence unchanged.
6. Prove actual frame rendering and presentation before calling Vulkan support complete. A created Vulkan device or swapchain alone is not proof of rendered frames.

## What a Geode mod can and cannot add

A Geode mod can add settings, HUDs, telemetry, game-side object/data optimizations, and selected rendering hooks where the game's existing renderer exposes safe interception points. It may also configure a renderer that is already loaded, if the platform permits it.

A normal Geode mod does **not** automatically replace the app's EGL/GLES driver or turn the game's renderer into Vulkan. Features that require ownership of Vulkan device/queues, command buffers, render passes, descriptors, or swapchain must live in a native rendering layer/host integration, not just a conventional gameplay mod.

Potential split:
- **Geode layer:** user settings, toggles, HUD, safe game-object optimizations, feature controls.
- **Falkana native layer:** GLES/EGL interception, ANGLE runtime integration, Vulkan resource/pipeline/command translation, GPU synchronization and rendering.
- **Original game:** unchanged ABI and gameplay logic wherever possible.

## Acceptance criteria

- [ ] Vulkan probe succeeds on the actual phone.
- [ ] ANGLE package presence/version is recorded.
- [ ] ANGLE is explicitly selected for the debuggable probe.
- [ ] Logs prove ANGLE selected its Vulkan renderer and identify the GPU.
- [ ] A real frame is submitted and presented by the probe (not just swapchain creation).
- [ ] Original Geometry Dash package can be routed through the chosen integration without root/debuggable-only assumptions, or the limitation is documented.
- [ ] Geometry Dash renders correctly with unchanged gameplay/physics behavior.
- [ ] Fallback to native GLES remains available.
