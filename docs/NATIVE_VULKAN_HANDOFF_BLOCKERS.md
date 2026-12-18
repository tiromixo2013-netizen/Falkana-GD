# Native Vulkan handoff: evidence and blockers

## Device evidence

The uploaded Geode log `Geode 2026-12-18 13.54.25.log` identifies an Android ARM64 device with an Adreno 610 renderer and an active Cocos GLThread.

Observed facts:
- Geode reports `FALKANA_VK_EARLY_BRIDGE status=NOT_VISIBLE_TO_GEODE`.
- The first Cocos draw uses the captured GLThread, EGL context, and EGL surface; their correlation is validated.
- The Cocos ELF relocation audit reports 85/85 GLES symbols resolved to `/system/lib64/libGLESv2.so`.
- The report says `FALKANA_REPORT_HANDOFF status=NOT_ARMED`.
- EGL lifecycle observers are pass-through only. They do not release the game surface or redirect GLES.

The uploaded log does not itself contain successful Vulkan API calls such as `vkCreateInstance`, `vkCreateAndroidSurfaceKHR`, or `vkCreateSwapchainKHR`. Therefore it must not be cited as proof that the Vulkan probe completed. A separate, explicit Vulkan probe result is required.

## Blocking engineering work

1. **Geode resource bootstrap:** the current branch now packages `libfalkana_vk_early_bridge.so` and `libfalkana_vulkan_backend.so` inside the `.geode`, stages them into Geode's per-mod temp directory, loads the bridge with `dlopen(RTLD_GLOBAL)`, and explicitly calls `falkana_vk_bootstrap_init_v1`. This avoids relying on host `JNI_OnLoad` or APK changes. Device logs must still prove the mod performs this before the first EGL window-surface creation.
2. **Surface ownership and EGL facade:** the Vulkan surface must be created from the game `ANativeWindow` before the original `eglCreateWindowSurface` claims it, or the original EGL surface must be released on its owning GLThread. The next implementation must intercept the EGL window-surface boundary and provide the Cocos-required lifecycle facade without creating a competing system EGL surface. Never force-destroy EGL resources from another thread.
3. **Cocos GLES translation:** the existing Geode GOT relocation patcher can transactionally redirect Cocos GLES import slots before the first EGL call, but its current targets are ANGLE-specific and Native Vulkan does not yet provide a complete 85-slot thunk table. Implement the exact GLES semantics required by the audited imports, including state, shaders/programs, buffers, textures, framebuffers, synchronization, and error behavior. Do not patch slots to incomplete stubs.
4. **Frame proof:** only claim success after actual Geometry Dash scene frames are submitted and presented through Vulkan, with correct synchronization and swapchain recreation.
5. **Regression proof:** verify gameplay physics/collisions, touch, audio, pause/resume, menus, and level transitions.

## Delivery boundary

The user-facing deliverable remains a Geode `.geode` mod. The Vulkan bridge/backend DSOs are now intended to be embedded as `.geode` resources and loaded by the mod at runtime; do not switch to APK repackaging.


## Current source progress (2026-12-18)

The following work has been added on `native-vulkan-direct-renderer`; items after commit `1da98a28` are awaiting their corresponding CI runs where noted:

- Individual `CCSprite::draw` snapshots remain active.
- `CCSpriteBatchNode::draw` now snapshots the ordered `CCTextureAtlas` quads, covering the batched sprite path used by levels and bitmap-font labels. This compiled successfully in CI at `bcf8aa9c`.
- `CCParticleSystemQuad::draw` now snapshots active particle quads. This compiled successfully in CI at `1da98a28`.
- `CCParticleBatchNode::draw` atlas capture has been added; CI is pending.
- Nested texture loaders no longer allocate a second texture generation when `initWithImage`, ETC, or PVR paths reuse a generation already created by `initWithData`. This prevents the image wrapper from invalidating its own retained RGBA8 bytes and uploaded-generation record; CI is pending.
- Sprite ABI now carries each draw's Cocos blend factors. Vulkan pipeline variants are being added for common GL blend factors so additive particles and non-premultiplied sprites are not silently forced through the premultiplied-alpha pipeline; CI is pending.
- Late shader loading now rebuilds the render objects/pipeline, and teardown destroys descriptor pools before the texture views they reference; CI is pending.
- Surface startup is now gated until the game EGL context is unbound and the exact game EGL surface is destroyed. This deliberately blocks a second WSI connection while EGL still owns the Android window.

## Remaining proof and work

- The latest available device log proves Vulkan 1.1 device preparation and RGBA8 texture uploads, but contains no Vulkan surface/swapchain creation or presented frame.
- No presentation handoff is enabled. The game remains on GLES until a safe EGL-to-Vulkan ownership transition, complete scene coverage, and post-swap frame sequencing are implemented and verified.
- ETC/PVR compressed texture upload, non-sprite custom drawables, exact projection validation, and device regression tests remain outstanding.
- The frame-stage validator still does not call `falkana_vk_render_sprites_v1`; no build should claim native Vulkan game rendering until that is deliberately connected and verified on-device.


## Experimental pbuffer handoff path

An opt-in Geode setting, `experimental-vulkan-pbuffer-takeover` (default OFF), now tests a native-window ownership transfer without making EGL and Vulkan compete for the same Android BufferQueue:

1. On the already locked GLSurfaceView GLThread only, the hook checks whether another live EGL window surface already owns the same `ANativeWindow`.
2. If not, Vulkan creates its Android surface and swapchain before EGL connects to that native window.
3. Cocos receives a same-size EGL pbuffer instead of a window surface, so its context, scheduler, update loop, and CPU-side scene traversal can continue.
4. After the original pbuffer `eglSwapBuffers`, the hook submits the fully validated captured frame to the Vulkan swapchain.
5. If pbuffer creation fails, the code stops the Vulkan backend and falls back to the original system EGL window surface.

This path is experimental and must remain disabled by default until a device test proves the window-ownership check, pbuffer creation, scene completeness, and presentation timing. A partial captured frame is rejected; the renderer does not intentionally present a known-incomplete batch.


## Additional drawable and texture coverage

- Untextured `CCDrawNode` triangles and `CCLayerColor/CCLayerGradient` quads use a reserved 1x1 white Vulkan texture.
- `CCProgressTimer` fan/bar geometry and `CCMotionStreak` strip segments are converted into the shared quad stream.
- Texture capture now converts RGBA8888, RGB888, RGB565, A8, I8, AI88, RGBA4444, and RGB5A1 to RGBA8 when row stride is unambiguous (four-byte aligned). Compressed PVRTC/PVR remains unsupported and is rejected.
- Retained CPU texture bytes are bounded to 64 MiB total and 16 MiB per texture. Sprite snapshot capacity is 16,384 records per frame.
- Scene and texture capture is gated by the Native Vulkan startup setting to avoid capture overhead when the feature is disabled.
- During opt-in pbuffer takeover, original GLES draw calls for the captured drawable classes are skipped after their CPU-side geometry is captured, avoiding duplicate full-scene rendering into the pbuffer. Unsupported drawable classes may still render there and remain a coverage/performance risk.


The previously uploaded M14 log provides a useful prerequisite check (not a takeover test): the GLThread EGL config advertises `EGL_PBUFFER_BIT` and a 16,384x16,384 maximum pbuffer, and the RenderThread window surface is destroyed before the distinct GLThread native window is created. This makes the opt-in pbuffer path plausible on this device, but does not prove Vulkan presentation.
