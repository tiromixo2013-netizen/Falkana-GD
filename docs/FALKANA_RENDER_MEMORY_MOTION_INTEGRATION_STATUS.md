# Falkana rendering, memory, motion and depth integration status

Target: Android ARM64, Axmol-only, Vulkan 1.1 minimum. OpenGL/GLES is not an accepted backend.

## Reused work already present in the branch

### Rendering and CPU draw overhead
- `GdLevelSpatialIndex` is the persistent X-section index used for both visible render candidates and gameplay collision candidate queries. This avoids building and retaining a duplicate section index.
- `GdRenderBatchPlanner` forms adjacent material runs without sorting, preserving transparent/equal-Z submission order.
- `AxmolGdLevelScene` uses the planner, splits runs at exact Z boundaries, and creates Axmol `SpriteBatchNode` groups for compatible texture/Z runs. It falls back to individual sprites if batch creation is incomplete.
- CPU-only object transform preparation can use Axmol `JobSystem`; all SpriteFrameCache access and scene-graph mutation remain on the main thread.
- These are active in the original-content Level 1 scene, but are not evidence of full Geometry Dash runtime parity.

### CPU RAM reduction
- The spatial index uses contiguous CSR-style section offsets and object indices instead of a vector allocation per section.
- The same persistent index is reused for render culling and collision candidates.
- The Y-coordinate staging array is eliminated; temporary X staging is released after index construction.
- Base64 and decoded level text buffers are released as soon as their next-stage data owns the required content.
- `COMPACT_SPATIAL_INDEX_MEMORY.md` describes nominal metadata savings. Device PSS/RSS and peak RAM savings have not yet been measured on the target phone.

### Motion and depth data
- `MotionDepthProvider` is implemented and unit-tested in Core. It stores bounded per-object previous NDC coordinates in an 8-byte quantized history record and emits current-frame motion/depth samples.
- `AxmolMotionDepthCapture` provides an Axmol node/camera capture adapter.
- `TemporalObjectHistory`, `TemporalAuxiliaryShader`, `TemporalAuxiliaryTarget`, `TemporalHistoryBuffer`, and `TemporalFramePipeline` implement pieces of a GPU color-history plus motion/depth auxiliary pipeline. History is ping-ponged without CPU image readback.
- These temporal classes are compiled into the Android library, but the active `AxmolGdLevelScene` does not yet call `TemporalFramePipeline::captureFrame`, and no consumer currently uses its motion/depth/color-history textures. Therefore temporal capture is NOT active during gameplay.
- `TemporalFramePipeline::initialize` now bounds its four RGBA8 images (two color-history slots, one motion target, one depth target) to a default nominal aggregate budget of 12 MiB. It reduces target dimensions proportionally before Vulkan allocation and exposes the actual allocated dimensions/nominal byte estimate. This is an allocation safety limit, not a measured physical-memory guarantee; the pipeline remains opt-in and is not yet called by the active level scene.
- The RGBA8 depth output currently follows painter order and is not a hardware nearest-depth buffer. The auxiliary targets have no hardware depth attachment.
- Do not claim GMEM pinning or guaranteed zero-copy. Tile-local storage is driver-managed; the tile-local document remains research/design, not an implemented GMEM path.

## Integration gates still open
1. Resolve Vulkan `VkDevice` creation on the target Adreno 610 firmware and verify the runtime API version is at least 1.1.
2. Keep temporal allocations opt-in. The pipeline now applies a 12 MiB nominal four-target budget by default, but it must still be enabled only with a verified consumer and measured on the 4 GB device; Vulkan tiling/allocation overhead is not included in the nominal estimate.
3. Connect temporal capture to the actual Axmol level traversal with stable object IDs and restore all sprite materials/state on every failure path.
4. Verify motion/depth shader formats, alpha masking, depth convention, synchronization, frame discontinuity invalidation, and resize handling.
5. Measure frame time, draw batches, CPU time, process PSS/RSS, Vulkan heap budget/usage, and GPU time on the Samsung Galaxy M14 4G. Do not report RAM/GPU savings from nominal structure sizes alone.
6. Continue Cocos2d-x source compatibility separately; do not change physics equations, collision ordering, or simulation timing while wiring renderer adapters.

## Status rule
A compiled helper is not considered an integrated runtime feature. Mark each item as implemented, wired into the active scene, and device-validated separately.
