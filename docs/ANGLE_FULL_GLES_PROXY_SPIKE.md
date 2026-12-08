# Full retail GLES proxy spike

Status: implementation/build experiment only. This is not yet a retail Geometry Dash integration.

## What this spike changes

- Downloads the exact Geometry Dash 2.2081 APK from the user's Dropbox Actions secret.
- Extracts the original ARM64 `libcocos2dcpp.so` without modifying it.
- Generates an ARM64 forwarding stub for each of the 84 undefined GLES imports in that exact ELF.
- Packages those stubs in an app-local DSO with ELF SONAME `libGLESv2.so`.
- Resolves each target against the pinned `libGLESv2_angle.so`, falling back only to ANGLE's `eglGetProcAddress`; unresolved symbols fail initialization.
- Builds an isolated probe APK and audits its exported GLES symbol set and SONAME.

## Safety boundaries

- The successful v25 diagnostic baseline is unchanged.
- The original `libcocos2dcpp.so` is extracted only for inspection; it is not patched or replaced.
- The four pinned ANGLE binaries remain byte-identical.
- This spike tests the complete import-forwarding DSO in a probe host. It does not yet load Geometry Dash's Java Activity, create the game's EGL context, or invoke Cocos `nativeInit/nativeRender`.
- Do not merge this branch or distribute its APK as a modified Geometry Dash build.

## Required next acceptance gates

1. CI confirms all 84 original imports are exported by the proxy and every target resolves.
2. Install the resulting probe APK on the A05 and M14 and verify the imported `glGetString` call resolves through the proxy to ANGLE/Vulkan.
3. Add the unchanged retail Cocos DSO to an isolated host and prove its relocation bindings resolve to this proxy.
4. Replace the retail Java GLSurfaceView EGL ownership with an ANGLE-owned context while preserving Cocos renderer thread callbacks, input, pause/resume, audio, assets and saves.
5. Only then build a retail-GD integration APK and verify real game frame submission/presentation on both devices.
