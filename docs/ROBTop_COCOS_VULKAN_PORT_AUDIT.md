# RobTop Cocos2d-x → Native Vulkan port audit

## Scope and source provenance

The public source tree inspected for this audit is `aloaf812/cocos2d-x` at commit
`72965171bc8d3ea550c35bc997e4df7a4135ef03`. It is a RobTop-modified Cocos2d-x
fork associated with Geometry Dash 1.710. It is useful as an implementation reference,
but it is **not verified as the exact engine source used by Geometry Dash 2.2081**.
Do not copy its class layouts, offsets, Android glue, or ABI into the 2.2081 target
without comparing them to the 2.2081 binary/source.

The public `iArtie/GD-2.2081-Decompiled` repository is a reverse-engineered game
reconstruction, not the original RobTop Cocos2d-x engine source. Its presence does not
establish that the renderer implementation is complete or ABI-compatible.

## Verified engine lifecycle in the reference fork

### Frame ownership

`cocos2dx/CCDirector.cpp`:

- `CCDisplayLinkDirector::mainLoop()` handles director purge/invalid state, calls
  `drawScene()`, then releases the autorelease pool.
- `CCDirector::drawScene()` calculates delta time, runs the scheduler update when
  not paused, clears GL color/depth buffers, applies pending scene changes, visits the
  running scene and notification node, optionally draws stats, then calls the view's
  `swapBuffers()`.

Implication: keep the scheduler, scene transitions, node traversal, notifications,
and autorelease-pool lifetime in the original engine. Replacing only
`CCEGLView::swapBuffers()` is insufficient: the node visits already issue immediate
OpenGL work before swap.

### Texture ownership

`cocos2dx/textures/CCTexture2D.cpp::initWithData()` creates a GL texture, sets
sampling/wrap parameters, uploads pixel formats (RGBA8888, RGB888, RGBA4444, RGB5A1,
RGB565, AI88, A8, I8), records content/pixel dimensions and alpha/mipmap metadata,
and attaches the stock position-texture shader.

Implication: a Vulkan port needs a texture-resource abstraction with stable generation
IDs, explicit pixel-format conversion/upload, sampler state, alpha convention, and
lifetime tracking. A GL texture name cannot be treated as a Vulkan image handle.

### Android view boundary

In this reference fork, `cocos2dx/platform/android/CCEGLView.cpp::swapBuffers()`
is empty. Therefore the actual Android presentation/swap boundary is outside this
file and must be traced through the Android JNI / renderer glue for the exact target
version. Do not assume the desktop or iOS view implementation describes Android.

## Required native Vulkan replacement seams

1. **Frame lifecycle:** preserve `mainLoop`, scheduler, scene transitions and update
   order. Replace GL clear/present ownership with Vulkan frame begin/end at a verified
   Android render-thread boundary.
2. **Render-command generation:** change node visits from immediate GL calls to an
   ordered render-command queue, or port the exact renderer submission layer. Preserve
   global z-order, child traversal order, blend state, clipping and render groups.
3. **Textures:** replace `CCTexture2D` GL allocation/upload with Vulkan image,
   memory, image-view and sampler resources; preserve all source pixel formats and
   premultiplied-alpha semantics.
4. **Shaders:** translate stock Cocos shader programs to Vulkan SPIR-V and map all
   uniforms/attributes. The existing sprite-only shader is not a complete replacement
   for the stock shader cache.
5. **Drawables:** cover sprites, sprite batches/atlases, labels/fonts, particles,
   progress timers, draw nodes, motion streaks, grids/render textures, clipping and
   custom shader nodes. A quad-only path cannot claim scene coverage.
6. **Android lifecycle:** integrate ANativeWindow create/resize/pause/resume/destroy
   on the real owning render thread. Never create a Vulkan surface while EGL still
   owns the same native window.

## Current Falkana backend boundary

The current bridge exposes Vulkan 1.1 device preparation, Android surface/swapchain
startup, RGBA8 texture upload, SPIR-V sprite shader loading, and an ordered
`FalkanaVkSpriteV1` quad submission API. The backend records Vulkan draw commands
for textured quads and presents them. This is a useful low-level backend proof, but
it is **not yet a Cocos2d-x renderer replacement**: there is no verified full engine
render-command queue, complete drawable coverage, or exact 2.2081 engine-source
integration in this branch.

## Gate before enabling full Vulkan rendering

Do not enable renderer takeover until all of the following are true:

- exact Geometry Dash 2.2081 RobTop engine source (or a source-equivalent verified
  against its symbols, layouts and call flow) is available;
- Android frame and native-window ownership are proven on the actual render thread;
- all render-command categories and texture formats are represented and validated;
- ordering, transforms, blend modes, clipping, render textures and shader behavior
  pass scene-level comparisons against the stock renderer;
- a real ARM64 Android build and device run confirm the complete game scene, input,
  scene transitions and pause/resume.

Until then, keep the original renderer authoritative and treat Vulkan as an isolated
backend experiment. Do not claim full-scene Vulkan presentation from a successful
device/swapchain or isolated sprite submission.
