# Geometry Dash 2.2081 original binary integration contract

Source binary: `libcocos2dcpp.so`, ARM64, Build ID
`ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`.

## Verified dynamic-loader facts

The original binary has these direct `DT_NEEDED` entries:

- `libfmod.so`
- `libGLESv2.so`
- `liblog.so`
- `libz.so`
- `libdl.so`
- `libstdc++.so`
- `libm.so`
- `libc.so`

It imports 84 distinct undefined `gl*` functions. The exact names and
functional groups are inventoried in
`EngineAdapter/Gd22081GlesImportManifest.h`.

## Required no-GLES replacement design

Falkana must preserve the original binary's imported function ABI while
replacing the implementation behind it with Vulkan. The intended replacement
library SONAME is `libFalkanaGLVk.so`.

The final packaging/link step must rewrite the original binary's
`DT_NEEDED: libGLESv2.so` entry to `libFalkanaGLVk.so`. This must not be
done before the bridge exports every imported symbol with the exact ARM64
calling convention and compatible types.

The bridge must:
1. Export all 84 imported symbol names.
2. Translate buffer, texture, shader/program, vertex-input, draw,
   framebuffer, raster-state, uniform, and readback behavior into Vulkan.
3. Use Falkana's Vulkan instance/device/queue and render-pass/swapchain
   ownership; never create or call a GLES/EGL context.
4. Preserve GL object-name lifetime, binding state, error behavior, shader
   compile/link status, uniform locations, framebuffer completeness, and
   command ordering as observed by the original binary.
5. Fail initialization clearly if the Vulkan device/features required by the
   game cannot be created. No GLES fallback is permitted.

## Current status (honest boundary)

Implemented today:
- Vulkan-only Axmol renderer configuration (`AX_ENABLE_VK=ON`,
  `AX_ENABLE_GL=OFF`, `AX_RENDER_API=vk`).
- Original 84-symbol GL import inventory.
- Original ELF dynamic dependency inventory.
- CCObject/CCArray/CCNode ABI research artifacts and regression tests.

Not implemented yet:
- `libFalkanaGLVk.so` exporting the 84 symbols.
- The Vulkan state machine and complete GL-to-Vulkan command translation.
- Dynamic dependency rewrite and packaging.
- Loading the original `libcocos2dcpp.so` from Falkana's Android entry point.
- Complete Cocos/Geometry Dash ABI and lifecycle compatibility.
- Successful original-game launch and gameplay validation on target devices.

Therefore the current Falkana APK remains a Vulkan debug shell, not a
replacement engine build. Do not remove the system GLES dependency or claim
the old engine has been replaced until all items above are implemented and
validated.
