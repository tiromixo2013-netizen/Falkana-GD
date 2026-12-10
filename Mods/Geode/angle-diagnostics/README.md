# Falkana ANGLE Timing Probe — Geode-only build

Separate experimental `.geode` mod for original Geometry Dash Android 2.2081 / Geode 5.11.2. It does not replace or modify the game APK.

## v0.4.0 probe coverage
- Enables Geode `early-load` metadata.
- Records a monotonic timestamp when the Geode mod's `Loaded` callback runs.
- Hooks the first `CCDirector::drawScene()` entry and records its monotonic timestamp.
- Reports elapsed time from Geode mod load to first Cocos scene draw.
- Queries EGL display/context and GL vendor/renderer/version on that first Cocos draw.

## Measurement boundary
This provides an upper-bound observation: by the first Cocos scene draw, a current EGL context must be available for the game's rendering path. It does **not** timestamp exact first `eglCreateContext`, `eglMakeCurrent`, or first Cocos GLES PLT/GOT import call. Those require dedicated native EGL/GLES interposition with safe original-function forwarding; `early-load` alone does not provide that.

Do not treat mod load or an ANGLE-looking GL string as proof that Cocos GLES imports route through ANGLE. EGL/GL identity, Cocos dispatch, Vulkan queue submission, and frame presentation remain separate checks.

## Activation limitation
The mod does not replace the game's EGL context or rewrite Cocos GLES imports. `enable-angle` remains a startup-request handoff for a native bridge, not a live renderer switch. No system settings, root access, or APK replacement are performed.

## Build target
Geode 5.11.2, Geometry Dash Android 2.2081, Android64.

Build workflow is isolated to this branch; v0.3.0 and the v37 reference build remain unchanged.
