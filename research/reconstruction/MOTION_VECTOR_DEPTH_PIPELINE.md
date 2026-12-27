# Motion vectors, depth samples, and CPU worker integration

## What is implemented

- A persistent process-wide `runtime::WorkerPool` is now exposed at the Axmol adapter boundary.
- `MotionDepthPipeline` converts immutable per-object previous/current clip-space snapshots into current-to-previous UV motion and pixel motion.
- Independent object samples are processed in deterministic output slots through the worker pool. Input order is preserved.
- A renderer-provided normalized linear depth sample is validated and carried alongside motion.
- Serial and parallel paths are tested for equivalent output.

## Required renderer inputs

The adapter must capture, at a frame boundary, for each object:

1. Previous-frame clip position from the previous camera/object transform.
2. Current-frame clip position from the current camera/object transform.
3. Current-frame linear depth in [0,1], produced by the renderer's depth calculation or depth attachment readback.

The gameplay core does not infer physical depth from Geometry Dash `zLayer` or `zOrder`; those are draw-order metadata, not camera-space depth. It also does not fabricate motion when either projected position is unavailable.

## Important remaining integration

This is a real CPU preparation pipeline and is accessible through `axmol_adapter::prepareMotionDepthFrame`, but it is not yet wired to the live Axmol render loop or populated by the reconstructed GameObject update path. The renderer must retain previous transforms per object, capture camera matrices consistently, provide a real depth sample, and submit the resulting buffer to a consumer such as temporal upscaling/frame generation.

No GPU depth attachment, Vulkan image, or device-side frame-generation path is claimed by this change.

## Parallelism boundary

Use the persistent worker pool only for pure calculations over immutable snapshots and disjoint output ranges. Keep PlayerObject kinematics, collision response, order-sensitive trigger dispatch, Axmol scene mutation, and command submission on their recovered serialized paths until disassembly proves independent scheduling safe.

The original GD substep planner remains authoritative. This work does not force a 240 Hz simulation tick or change physics timing.

## Device validation still required

Benchmark worker counts on the target Android devices with sustained frame-time, CPU, thermal, and memory measurements. A larger worker count is not automatically faster on heterogeneous big/little cores.
