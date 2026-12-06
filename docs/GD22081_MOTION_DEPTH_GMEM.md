# Motion/depth in GMEM: Falkana feasibility decision

## Correct target

The optimization target is **motion vectors and linear depth**, not previous color frames. These auxiliary values can benefit from tile-local storage when they are generated and consumed while the same tile/render-pass data is live.

## When it is useful

- Generate motion/depth in an auxiliary subpass and consume them in a later subpass of the same render pass.
- Keep consumers tile-local using Vulkan input attachments or supported dynamic-rendering local reads.
- Fuse the consumer (reprojection, edge-aware reconstruction, or motion-guided resolve) before the tile is stored to external memory.
- Use transient attachment allocation and discard stores when the data is not needed after the render pass.

This can reduce external-memory traffic and bandwidth pressure. It does not automatically reduce all GPU work, and the gain depends on render-pass merging, formats, tile size, attachment count, and driver scheduling.

## When it is not useful

- If motion/depth is sampled in a later independent render pass, it needs a persistent image.
- If temporal reconstruction needs last-frame motion/depth, that history must persist across frames.
- Arbitrary reprojection can sample outside the current pixel/tile. It cannot be assumed to work with same-pixel local-read storage.
- If the driver splits the passes or spills tile attachments, the expected GMEM benefit is lost.

## Adreno 610 / Vulkan caveat

Do not assume that Vulkan 1.1 implies QCOM tile shading, local-read support, or a merged subpass path. The device must expose the required feature/extension and compatible image formats/usages. Runtime device enumeration and validation on the actual M14/Adreno 610 are required. Until then this remains a candidate path, not an enabled feature.

## Falkana implementation boundary

The current TemporalAuxiliaryTarget creates separate RGBA8 RenderTexture targets for motion and depth, and TemporalFramePipeline captures them in separate passes after the color history pass. This is persistent GPU storage, not GMEM. The current depth output is explicitly painter-order linear depth, not a physical nearest-depth buffer.

Recommended architecture:
1. Keep previous-frame motion/depth in persistent GPU images only if temporal reuse actually requires them.
2. Add a same-frame transient motion/depth attachment path to a Vulkan render-pass/subpass graph.
3. Merge the auxiliary producer and consumer only when device features and runtime merge behavior are confirmed.
4. Retain the existing persistent-image path as a correctness fallback.
5. Benchmark external bandwidth, GPU time, tile spills, and power on Adreno 610 before enabling by default.

The compile-time policy helper Gd22081MotionDepthStoragePolicy.h encodes these lifetime/access rules; it does not claim that hardware support has already been detected.

## References

- Khronos Vulkan tile-based rendering guidance: https://github.khronos.org/Vulkan-Site/guide/latest/tile_based_rendering_best_practices.html
- Vulkan mobile rendering approaches: https://docs.vulkan.org/tutorial/latest/Building_a_Simple_Engine/Mobile_Development/04_rendering_approaches.html
- Vulkan render-pass specification: https://docs.vulkan.org/spec/latest/chapters/renderpass.html
- QCOM tile shading proposal: https://docs.vulkan.org/features/latest/features/proposals/VK_QCOM_tile_shading.html
