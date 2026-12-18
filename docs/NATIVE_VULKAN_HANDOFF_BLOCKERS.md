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

1. **Native bootstrap availability:** the early bridge DSO is not visible to Geode. A Geode early-load mod is not automatically a pre-Cocos native loader. Identify a verified, APK-free mechanism that loads the bridge before `libcocos2dcpp.so`. If none exists, stop rather than implying that the bridge is active.
2. **Surface ownership:** the game EGL surface is still owned by the original EGL path. Do not create a Vulkan Android surface on that same window while EGL owns it; do not force-destroy EGL resources from a different thread.
3. **Cocos GLES translation:** implement the GLES semantics required by the 85 audited imports, including state, shaders/programs, buffers, textures, framebuffers, synchronization, and error behavior. A Vulkan swapchain alone is not a renderer.
4. **Frame proof:** only claim success after actual Geometry Dash scene frames are submitted and presented through Vulkan, with correct synchronization and swapchain recreation.
5. **Regression proof:** verify gameplay physics/collisions, touch, audio, pause/resume, menus, and level transitions.

## Delivery boundary

The user-facing deliverable remains a Geode `.geode` mod. Do not switch to APK repackaging. Native DSOs may be used only if a supported Geode-compatible loading mechanism is demonstrated and packaged without altering the retail APK.
