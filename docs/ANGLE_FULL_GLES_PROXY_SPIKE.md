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
- The next isolated host build packages the unchanged retail `libcocos2dcpp.so` plus its ARM64 native dependencies, loads it after ANGLE owns a current EGL context, and audits all 84 imported GLES names with `dlsym`/`dladdr` to confirm they resolve to the proxy DSO. This still does not load Geometry Dash's Java Activity or invoke Cocos `nativeInit/nativeRender`.
- Do not merge this branch or distribute its APK as a modified Geometry Dash build.

## Required next acceptance gates

1. CI confirms all 84 original imports are exported by the proxy and every target resolves.
2. Install the resulting probe APK on the A05 and M14 and verify the imported `glGetString` call resolves through the proxy to ANGLE/Vulkan.
3. Load the unchanged retail Cocos DSO in the isolated host with `RTLD_NOW`, then verify all 84 GLES symbol lookups are owned by `libGLESv2.so` rather than `libGLESv2_angle.so`.
4. Only after that proof, adapt the retail Java Activity/EGL ownership while preserving Cocos renderer thread callbacks, input, pause/resume, audio, assets and saves.
5. Only then build a retail-GD integration APK and verify real game frame submission/presentation on both devices.
