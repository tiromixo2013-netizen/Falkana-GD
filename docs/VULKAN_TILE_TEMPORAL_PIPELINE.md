# Vulkan Tile-Local and Temporal Data Pipeline

Status: research/design only. No GMEM-specific path, temporal upscaler, or frame-generation path is implemented by this document.

Target baseline: Falkana-GD, Android ARM64, Vulkan 1.1, Snapdragon 680 / Adreno 610. The actual Vulkan driver and extensions must be queried at runtime on the target phone.

## 1. Correct mental model

GMEM/tile memory is implementation-managed on-chip storage used by the Adreno tile renderer. It is not an application-allocatable heap and is not a general-purpose buffer that Falkana can pin data into. Vulkan can describe attachment lifetimes and producer/consumer relationships that let a driver keep suitable data tile-local. Whether that happens is a driver decision and must be measured.

Adreno FlexRender may choose tile-based or immediate rendering according to workload. Do not force a tile-only path on the baseline device.

## 2. Split data by lifetime

| Data | Lifetime | Planned handling |
|---|---|---|
| Depth/stencil used only for current scene visibility | Current render pass | Transient attachment; clear at pass start; discard at last use when safe |
| Current-frame local values consumed at the same pixel | Subpass-to-subpass | Input attachment / framebuffer-local dependency where the algorithm is genuinely same-pixel |
| Spatial upscaler neighborhood samples | Current frame, neighboring pixels | Sampled low-resolution color image or compute-readable image; do not assume ordinary input attachments can sample arbitrary neighbors |
| Motion vectors for current-frame reconstruction | Current frame and possibly next frame | Generate on GPU from previous/current object transforms; store only if a later pass needs them |
| Temporal history for TAA/FG | Across frames | Persistent device-local history images; ping-pong previous/current resources; explicit synchronization and invalidation |
| CPU gameplay physics | Simulation lifetime | Keep on CPU; do not read back GPU depth/motion for game logic |

Vulkan input attachments are framebuffer-coordinate reads: they do not provide arbitrary texture neighborhood sampling. This is a key limitation for FSR-like spatial reconstruction and motion-compensated filters.

## 3. Proposed render graph

### Stage A — scene render
- Render scene color at selected internal resolution.
- Use a depth/stencil attachment only if the current scene actually needs depth testing; for the 2D Geometry Dash path, preserve sprite Z/alpha ordering and do not invent a 3D depth dependency.
- For transient depth/stencil, use VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT and lazily allocated memory only when the device exposes a compatible memory type and the attachment is not needed after its final subpass.
- Use DONT_CARE only after the last consumer. If the next pass needs depth, it must be preserved/stored or consumed before discard.

### Stage B — motion-vector generation
- Motion is derived from each moving object's previous and current transforms, not guessed from the depth buffer.
- The current Axmol level scene is static and does not yet have live gameplay object transforms. Therefore no real motion-vector attachment can be generated until the runtime owns dynamic objects and stores previous transforms.
- Candidate compact formats: R16G16_SFLOAT or a normalized 16-bit pair, subject to Vulkan format-feature queries, range analysis, and validation. Do not hardcode format support.
- Clear/mark invalid regions for newly spawned objects, teleports, camera cuts, and objects without valid history.

### Stage C — spatial upscale
- Use a fullscreen fragment pass or compute pass that samples the low-resolution color image and required neighborhood.
- Keep the source image device-local; avoid CPU readback.
- Do not claim this pass remains in GMEM: generic neighborhood sampling usually requires a sampleable image and may cause external-memory traffic.
- A vendor-specific tile path may be added only after extension/feature queries and shader validation; it is optional, not the baseline.

### Stage D — temporal reconstruction / frame generation
- Keep previous color and previous motion/depth data in persistent device-local history resources.
- Use ping-pong history images (previous/current) and rotate indices only after the producing work has completed.
- Use half precision only after verifying format support and visual error; motion vectors need a known scale/range and clamping policy.
- Memory aliasing is not a substitute for history storage: resources whose contents are simultaneously live cannot safely alias. Reuse allocations only for non-overlapping lifetimes with compatible requirements and correct synchronization.
- Async compute is optional. Enable only if a separate queue is exposed and profiling demonstrates actual overlap without starving graphics. A compute dispatch on the graphics queue is not asynchronous.
- FG must handle disocclusion, invalid motion, transparency, UI, and camera discontinuities. A motion vector alone does not solve these cases.

## 4. Qualcomm extension findings
- VK_QCOM_tile_shading is a newer, non-ratified extension that exposes per-tile work and tile attachments. It is not part of Vulkan 1.1 and must never be assumed present on Adreno 610. Feature/property queries are mandatory; the extension also has restrictions and tile-apron costs.
- VK_QCOM_render_pass_shader_resolve is a custom multisample resolve mechanism, not a general spatial upscaler or optical-flow engine.
- VK_QCOM_render_pass_store_ops can help avoid unnecessary stores for read-only attachments; it does not preserve temporal history or create GMEM access.
- VK_QCOM_fragment_density_map is not an optical-flow extension and does not generate motion vectors.
- No Qualcomm optical-flow Vulkan extension has been established for this target. Do not infer one from the existence of tile or fragment-density features.
- A public Adreno 610 Vulkan 1.1.128 driver report lists older QCOM render-pass extensions but not VK_QCOM_tile_shading. This is evidence only for that reported driver, not a substitute for querying the actual Samsung firmware.

## 5. Runtime capability probe requirements
- At device initialization, record VkPhysicalDeviceProperties (vendor/device IDs, driver version, API version).
- Record device extension names, including QCOM tile shading, render-pass store ops, render-pass shader resolve, and relevant KHR/EXT local-read/custom-resolve support.
- Query required feature structs through vkGetPhysicalDeviceFeatures2, never extension-name presence alone.
- Query format feature flags for candidate motion/history formats and image usages.
- Query memory types including lazily allocated memory, and queue families including compute-capable queues.
- Query tile-shading properties/apron limits if and only if the extension is exposed and enabled.
- The probe is diagnostic first. It must not change the renderer's selected path until each feature is enabled correctly and a test pass validates it.

## 6. Implementation order
1. Finish and validate the current SpriteBatchNode Android build; do not mix this renderer change with temporal work.
2. Add a read-only Vulkan capability report and capture the real M14 driver output.
3. Add a GPU-only motion-vector test scene once dynamic game objects and previous transforms exist.
4. Add a separate low-resolution color + spatial upscale test pass, preserving the existing renderer as fallback.
5. Add persistent ping-pong temporal history only after motion vectors are correct.
6. Evaluate tile-local subpasses only for operations whose data access pattern is legal and whose driver actually merges the subpasses.
7. Profile GPU time, external-memory bandwidth if available, frame pacing, and power/thermal behavior on device before enabling by default.

## References
- Khronos Vulkan subpasses: https://docs.vulkan.org/samples/latest/samples/performance/subpasses/README.html
- Khronos tile-based rendering best practices: https://docs.vulkan.org/guide/latest/tile_based_rendering_best_practices.html
- Vulkan render-pass/input-attachment rules: https://docs.vulkan.org/spec/latest/chapters/renderpass.html
- Qualcomm tile shading: https://docs.vulkan.org/refpages/latest/refpages/source/VK_QCOM_tile_shading.html
- Qualcomm render-pass shader resolve: https://docs.vulkan.org/refpages/latest/refpages/source/VK_QCOM_render_pass_shader_resolve.html
- Qualcomm render-pass store ops: https://docs.vulkan.org/refpages/latest/refpages/source/VK_QCOM_render_pass_store_ops.html
- Snapdragon 680 product brief: https://www.qualcomm.com/content/dam/qcomm-martech/dm-assets/documents/product_brief_-_snapdragon_680_4g_mobile_platform.pdf
