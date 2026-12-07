# Geometry Dash 2.2081 + ANGLE runtime integration gate

## Non-negotiable engine boundary

Do not replace Geometry Dash's engine, `libcocos2dcpp.so`, Cocos2d-x, game logic, physics, collision rules, audio, or update ordering. ANGLE is only the GLES/EGL-to-Vulkan translation runtime. Falkana remains the compatibility/optimization layer and Vulkan integration owner. Axmol must not become a replacement game engine.

## Repository facts verified on 2026-12-07

- The Android app in this repository is an Axmol Vulkan-only application (`AX_ENABLE_VK=ON`, `AX_ENABLE_GL=OFF`, `AX_RENDER_API=vk`).
- The app's native target is `libFalkana.so`; its Java entry point is `dev.axmol.app.AppActivity`.
- The repository contains an audit manifest for the original Geometry Dash 2.2081 ARM64 library: 84 GLES imports and no direct EGL imports in that one ELF.
- The actual retail `libcocos2dcpp.so` binary is not checked into this repository. No original GD APK, package ID, or complete runtime dependency set is present here.
- ANGLE source-build workflow and script are separate from the app packaging workflow. Building `AngleLibraries.apk` or extracting `libGLESv2_angle.so` does not make an already-installed retail app use ANGLE.

## Correct runtime integration boundary

A working host must create the Android window/surface and the EGL display/context using ANGLE's EGL implementation. The original GD GLES calls must resolve to ANGLE's GLES implementation inside the same process and context. ANGLE then translates those GLES calls to Vulkan. Falkana's Vulkan optimizations must not create a competing EGL context or reorder the game's GLES command stream.

The final dependency/call graph must be proven from the packaged process, not inferred from filenames:

```
Original Geometry Dash game binary (unchanged game code)
   | original GLES ABI calls
   v
ANGLE GLES dispatch + ANGLE EGL context/surface
   | ANGLE Vulkan renderer
   v
Android Vulkan loader / Adreno Vulkan driver

Falkana: host/compatibility, lifecycle, resource and performance integration
        without replacing Geometry Dash gameplay or Cocos contracts
```

## Integration routes and limits

### Route A — Android's per-app ANGLE driver selection (diagnostic only)

1. Install Google's official AngleLibraries package.
2. Use a debuggable host package launched by the Android Java runtime.
3. Select ANGLE for that package using Android's supported per-app driver selection.
4. Verify EGL vendor/renderer/version strings, ANGLE backend selection, Vulkan physical device, and a real rendered frame.

This proves ANGLE on the device. It does not redirect a separate retail Geometry Dash package, and Android restricts driver selection to supported debuggable/root scenarios. Do not describe this as retail GD integration.

### Route B — Falkana-controlled native host (required for non-root retail-style deployment)

Before implementation, obtain and audit the exact original GD APK and all native libraries loaded with it. Then:
1. Preserve the original game library bytes and gameplay ABI.
2. Identify every process-level EGL/GLES dependency, including dependencies of Cocos/platform libraries, not only the 84 imports in `libcocos2dcpp.so`.
3. Implement a host that owns Android Activity/Surface lifecycle and creates ANGLE's EGL display, context and window surface.
4. Ensure the original game library's GLES imports and all EGL context-management calls resolve consistently to ANGLE. Do not mix Android system GLES with ANGLE EGL or vice versa.
5. Package the exact ARM64 ANGLE runtime libraries and their transitive dependencies with a collision-safe loading strategy.
6. Verify linker namespaces, SONAMEs, symbol versions, relocation resolution, library load order, and EGL context current-thread rules on Android 15.
7. Preserve original asset paths, Java/native callbacks, audio, input, save data and lifecycle.
8. Compare game behavior and rendering against the unmodified app before enabling any optional Falkana optimization.

A simple `System.loadLibrary("GLESv2_angle")`, copying a .so into a mod folder, or shipping `libGLESv2.so` is not an accepted loader implementation. Rewriting ELF `DT_NEEDED` entries is only permissible after the complete dependency graph and EGL ownership have been verified; do not patch the original game library speculatively.

## Required input before writing the real loader

The integration source is missing the original app's exact native/runtime package. Supply either:
- the exact Geometry Dash 2.2081 ARM64 APK/XAPK used on the target device, or
- the original `libcocos2dcpp.so` plus all related native libraries and the package's manifest/Java activity details.

The input is used only to inspect ABI, dependencies, symbols, package lifecycle and asset layout. The game library must remain the original one; no gameplay engine replacement is allowed.

## Acceptance tests

- [ ] Original game library hash remains unchanged.
- [ ] All original GLES imports resolve to ANGLE, not Android system GLES.
- [ ] EGL display/context/surface are ANGLE-owned and current on the correct render thread.
- [ ] ANGLE reports Vulkan backend and the actual target physical device.
- [ ] Real Geometry Dash frame is submitted and presented through ANGLE/Vulkan.
- [ ] No unresolved symbols, duplicate EGL contexts, loader namespace failures or mixed GLES/EGL providers.
- [ ] Physics, collisions, gameplay update ordering, audio, input, save/load and level behavior match the original app.
- [ ] Falkana optimizations are independently toggleable and never change game semantics.

Until these tests pass, status is integration-ready research/scaffolding, not a completed Geometry Dash ANGLE runtime.
