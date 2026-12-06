# Falkana-GD: GMEM feasibility and temporal-frame storage

## Decision

Do not store previous-frame color, motion, or depth history in GMEM. GMEM/tile memory is transient storage scoped to a tile and a render-pass execution. It is suitable for producer/consumer work that remains inside a merged render pass (typically same-pixel input-attachment/local reads), not for data that must survive to the next frame.

Vulkan guidance describes transient attachments as data that lives only during one render pass and may be discarded at its end. Subpasses may be merged to keep intermediates on-chip, but merge is implementation-dependent and must be confirmed rather than assumed.

References:
- Khronos Vulkan Guide, Tile Based Rendering Best Practices: https://github.khronos.org/Vulkan-Site/guide/latest/tile_based_rendering_best_practices.html
- Vulkan Guide, Mobile Rendering Approaches: https://docs.vulkan.org/tutorial/latest/Building_a_Simple_Engine/Mobile_Development/04_rendering_approaches.html
- Vulkan specification, Render Passes: https://docs.vulkan.org/spec/latest/chapters/renderpass.html
- VK_QCOM_tile_shading proposal: https://docs.vulkan.org/features/latest/features/proposals/VK_QCOM_tile_shading.html

## What GMEM can accelerate

- Geometry/color/depth intermediate produced and consumed within the same render pass.
- Same-pixel reads through input attachments or dynamic-rendering local reads, where the device supports the feature and the driver keeps the work tile-local.
- A resolve or compact composite that can happen before the tile is written out.
- Neighbor-pixel tile work only if a supported tile-apron/tile-shading feature exists and the render pass is configured for it. This is not assumed on Adreno 610.

Use transient attachments with VK_IMAGE_USAGE_TRANSIENT_ATTACHMENT_BIT and lazily allocated memory when the Vulkan implementation exposes a compatible memory type. Set storeOp = DONT_CARE for intermediates not needed after the pass. Keep subpass dependencies narrow and avoid barriers that force tile flushes.

## What GMEM cannot replace

- Previous-frame color history for temporal interpolation/reprojection.
- Previous-frame motion/depth or object transform history.
- Arbitrary reprojection that samples a different coordinate, potentially in another tile.
- Data that must survive the end of the render pass.

Those require persistent GPU images/buffers. On Android UMA, device-local memory may share physical DRAM with the CPU, but it is still GPU-resident and avoids CPU readback; it is not GMEM and does not mean the data never reaches system memory.

## Current Falkana temporal path

The current TemporalFramePipeline reserves four RGBA8 targets: two color-history slots, one motion target, and one linear-depth target, under a nominal 12 MiB budget. They are persistent render textures. This is the correct storage class for temporal history, but it is not a GMEM implementation. The motion/depth outputs are also currently separate render-texture passes, not subpasses merged with the color pass.

Next integration step: restructure compatible same-frame passes into a single Vulkan render pass/subpass chain, then query runtime features and subpass-merge feedback where available. Keep the two-slot temporal color history and any previous-frame reprojection inputs in persistent GPU images. Never silently fall back to a false GMEM assumption.

## Runtime gate

A tile-local path may be enabled only when all of the following are true:
1. The physical device exposes the needed Vulkan local-read/tile feature.
2. The format/sample count and attachment usage are supported.
3. The render pass is actually merged or otherwise confirmed tile-local by available driver feedback.
4. The consumer access pattern fits same-pixel local reads (or an explicitly supported tile apron).
5. A fallback persistent-image path remains available.

The pure policy helper Gd22081TileLocalMemoryPolicy.h enforces the lifetime/access distinction at compile time. It does not claim that a specific phone exposes the required Vulkan extension.