# Falkana ANGLE Diagnostics — Geode mod for the original game

This is an **in-process Geode mod for the original Geometry Dash Android 2.2081 installation**. It is not a standalone game, replacement launcher, forked Geometry Dash APK, or separate diagnostic app. The mod is loaded by Geode inside the user's existing Geometry Dash process.

## What the mod owns

- Geode settings for requesting ANGLE on the next full game startup.
- Runtime diagnostics written to Geode's own log.
- Reading the native bridge ABI and reporting the observed EGL, GLES dispatch, Cocos, Vulkan and presentation state.
- Explicitly reporting a missing bridge or unverified state instead of claiming ANGLE is active.

## Settings

- `enable-angle`: saved startup request, default OFF. It is not a live renderer switch. The early Android bridge must persist it and consume it before EGL initialization.
- `diagnostic-report`: writes an ANGLE runtime snapshot to Geode's log.

## Runtime bridge ABI

The mod resolves two optional C exports from the process-wide symbol scope:

- `falkana_angle_get_diagnostics_v1()`
- `falkana_angle_set_startup_request_v1(uint32_t enabled)`

The ABI layout is in `src/angle_bridge_api.h`. The early Android bootstrap must export these functions with default visibility. The setter persists the request for the next process launch; it must never switch an already-created EGL context.

Only the native bootstrap may set PASS flags, and only after observing the corresponding runtime event. Loading ANGLE libraries alone is insufficient.

## Boundary that must not be confused

The Geode mod runs inside the original Geometry Dash process, but Geode's normal mod-load timing is after the game's Android EGL/GLES startup has begun. Therefore the mod can own settings, logs and diagnostics, but **cannot by itself guarantee interception of Cocos GLES imports before they are bound**.

If ANGLE must replace the renderer for the original Cocos game, a minimal early-startup bridge is still required in the original Android host startup path. That bridge is not a second game and must not create a separate Geometry Dash app or launcher. It must hand runtime state to this Geode mod through the ABI above.

The standalone ANGLE host probe is only a diagnostic harness. Its EGL context is not the original game's Cocos context, and its APK is not the deliverable target.

## Acceptance criteria

The Geode log may report ANGLE as active only when the original game's process proves all of the following:

1. The original Cocos DSO's GLES imports resolve to the ANGLE proxy.
2. Cocos is rendering on an ANGLE-owned EGL context.
3. ANGLE reports the Vulkan backend and an actual Vulkan queue submission.
4. Original Cocos game frames are presented successfully.
5. Gameplay input, pause/resume, audio and surface recreation remain functional.

## v0.4.0 diagnostics

- Enumerates already-loaded process modules and reports whether `libEGL_angle.so` and `libGLESv2_angle.so` are present, alongside system EGL/GLES, Cocos and the Vulkan loader.
- This is read-only module inventory; it does not load ANGLE, change Cocos relocations, create EGL contexts or switch the renderer.

## Current status

The Geode-side ABI consumer, settings, module inventory and diagnostic log are present in the repository. The early native bridge is not yet implemented or connected to the original game's startup. No compiled `.geode` artifact is claimed yet.

## Build

The repository does not yet contain a pinned Geode SDK checkout or a Geode CI build workflow.
