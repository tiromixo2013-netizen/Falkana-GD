# Geometry Dash 2.2081 GLES command intake -> Falkana Vulkan-native execution

Target binary: `libcocos2dcpp.so` (ARM64, Build ID
`ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`).

Scope: the 84 distinct undefined `gl*` imports recorded in
`Gd22081GlesImportManifest.h`.

## Chosen architecture

**Falkana itself owns the command front-end and Vulkan execution. Do not create
a separate GLES renderer or a second compatibility renderer library.**

The original Geometry Dash binary issues commands through its existing GLES2
ABI imports. Falkana must take ownership of those call sites at the binary
boundary, decode the command arguments into Falkana-owned graphics state and
resources, then submit native Vulkan work through the already-existing Axmol
Vulkan binding and ordered RHI render queue.

The `gl*` names/types are only the original binary's call boundary. They are
not a graphics backend and must never dispatch to Android's GLES driver. The
front-end is an internal Falkana subsystem; Vulkan is the only implementation
backend.

Target flow:

```
Original libcocos2dcpp.so call sites
        |
        v
Falkana command intake (ABI thunks / verified call redirection)
        |
        v
Falkana graphics state + resource model
        |
        v
Falkana Vulkan-native command encoder
        |
        v
Existing Axmol Vulkan binding + ordered RHI render queue
        |
        v
Vulkan 1.1+ device / GPU
```

There must be no GLES context, GLES driver call, EGL/GLES renderer, or
OpenGL fallback in this path. Do not remove or rewrite the original binary's
GLES dynamic dependency until every required import has a verified Falkana
entry path and the original library can load and render without the system
GLES library.

## Binary facts

- The original ELF has a direct `DT_NEEDED` dependency on `libGLESv2.so`.
- It imports 84 unique undefined `gl*` symbols and no direct `egl*` imports.
- The 84 names and their group classifications are recorded in
  `Gd22081GlesImportManifest.h`.
- The original library is an ARM64 ELF; preserve exact calling conventions,
  symbol names or verified redirection targets, and argument widths.

## Conversion feasibility by command family

| Group | Imports | Feasibility | Falkana implementation |
|---|---:|---|---|
| Buffers | 5 | High | Native VkBuffer allocations, staging/device-local memory, object-name table, binding and sub-data semantics |
| Textures | 9 | Partial, format-dependent | RGBA8 2D allocation/upload, full mip-chain storage, per-level uploads, GLES min/mag filters and S/T wrap mapped to Axmol samplers; other formats, cube maps and mip generation remain incomplete |
| Shader/program | 14 | Medium-high | Capture GLSL ES, translate/compile to SPIR-V, reflect interfaces, preserve compile/link/status/log semantics |
| Vertex input | 4 | High | CPU-side VAO attribute state is tracked; Vulkan vertex-input encoding is still pending pipeline/draw integration |
| Draw | 2 | High | Encode Vulkan draw calls while preserving primitive topology, index type, offsets and order |
| Framebuffers | 10 | Medium-high | Map FBO/RBO attachments to Vulkan images, views, framebuffers and render-pass compatibility |
| Raster state | 16 | Medium | Track state and resolve Vulkan pipeline variants/dynamic state for viewport, scissor, blend, depth, stencil and clear |
| Uniforms | 17 | High | Track program/location values and upload through descriptors, uniform buffers or push constants |
| Query/readback | 7 | Medium | Emulate state/error/string queries; implement pixel readback with image-to-buffer copy and synchronization |

Counts total 84 imports and are derived from the checked-in manifest.

## Highest-risk compatibility points

1. **Shader translation:** GLES shader source is not Vulkan SPIR-V. Implement a
   GLSL ES-to-SPIR-V compiler path and preserve precision, attributes,
   varyings, built-ins, uniforms, fragment outputs and coordinate conventions.
2. **Implicit state:** Calls such as `glBindBuffer`, `glUseProgram`,
   `glActiveTexture`, `glEnable`, `glBlendFunc` and
   `glVertexAttribPointer` mutate state consumed by later draws. Record them
   in original call order and resolve a complete draw-state snapshot.
3. **Immutable pipelines:** Vulkan pipeline objects cannot be toggled like GL
   state. Use a pipeline cache keyed by the relevant shader, vertex, raster,
   depth/stencil, blend and render-target state.
4. **Framebuffer semantics:** Match attachment formats, dimensions,
   completeness checks, render-pass compatibility and resource lifetimes.
5. **Queries/readback:** Implement software-maintained state and error values;
   use explicit Vulkan copies for pixel readback and preserve pack/alignment.
6. **Ordering/lifetime:** Defer destruction until submitted GPU work no longer
   references a resource. Preserve GL delete-while-bound behavior where used.
7. **Surface ownership:** Use Falkana/Axmol's existing Vulkan instance, device,
   graphics queue and swapchain ownership. Do not create a parallel device or
   EGL surface.

## Implementation sequence

1. Audit original binary call sites, shader assets, texture formats, extensions,
   state combinations and readback usage.
2. Define Falkana-owned ABI intake entry points for all 84 imports. Validate
   exact ARM64 prototypes and symbol/callsite coverage.
3. Implement engine-owned object-name tables and state tracking for buffers,
   textures, shader/program objects, vertex input, FBOs and raster state.
4. Implement GLSL ES -> SPIR-V compilation and program reflection/link behavior.
5. Connect state snapshots and draw submission to the existing Vulkan binding
   and ordered Axmol RHI queue. Add pipeline caching and deferred resource
   lifetime tracking.
6. Implement query/error/readback semantics.
7. Test original binary loading, command coverage, visual output and gameplay
   on the target Adreno 610 Vulkan device.
8. Only after all imported calls are resolved and runtime tests pass, redirect
   the original ELF's GLES dependency/call relocations to Falkana-owned code.
   Verify the packaged APK has no system GLES dependency and no unresolved GL
   imports.

## Current implementation boundary

Already present:
- Exact 84-symbol import manifest and NDK prototype audit header.
- Original ELF dependency contract and no-system-GLES policy.
- Axmol Vulkan binding capture and ordered RHI callback queue.
- Android build forces Axmol Vulkan on and GL renderer off.

Not yet implemented:
- Complete 84-entry Falkana command-intake implementation.
- Full state/resource model and Vulkan-native command encoder; buffer and texture operations are implemented only for the currently documented subsets. Viewport/scissor are encoded; blend/depth/stencil/clear remain unsupported.
- Program reflection/link-to-Vulkan-pipeline integration. ESSL-to-SPIR-V compilation is wired to shader compile entry points, but a successful program link is not yet available.
- Verified original-binary call redirection / dynamic dependency rewrite.
- Original Geometry Dash library loading through Falkana and target-device
  runtime parity.

This document records the chosen engine-owned architecture; it does not claim
that GLES has already been removed or that the original game is currently
running on Vulkan.


## GLES ABI export and relocation binding status

The Android library now exports a real C ABI subset for buffer, texture, vertex-input,
and shader-object entry points. `falkanaGetGlesProcAddress` returns addresses only
for implemented thunks; it returns null for the rest of the 84-symbol import manifest.

On AArch64, `falkanaBindGlesImportsForLibrary(soname, &patchedCount)` can patch
already-loaded `R_AARCH64_JUMP_SLOT` and `R_AARCH64_GLOB_DAT` relocations for the
requested shared-object SONAME to those exported thunks. This function must be called
after that library is loaded. It does not load the original Geometry Dash library,
and no claim is made that all 84 imports are covered.

Shader source compilation uses the ESSL-to-SPIR-V compiler. Program linking still has
no Vulkan graphics-pipeline linker callback, so `glLinkProgram` reports link failure
rather than claiming a usable pipeline. Uniform upload, draw, framebuffer, raster-state,
and query/readback imports remain unsupported.


The ABI thunk set now supports `glViewport`, `glScissor`, and the `GL_SCISSOR_TEST` subset of `glEnable`/`glDisable`/`glIsEnabled`. These commands are encoded by the Axmol Vulkan executor using `GraphicsContext::setViewport` and `setScissorRect`. Other capability toggles, blend/depth/stencil state and clear operations are still unsupported.
