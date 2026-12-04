# Axmol-first engine and OpenGD performance port

## Engine decision

Axmol is Falkana-GD's actual game engine: scene graph, lifecycle, input, audio,
asset loading, sprites, batching and GLES/Vulkan rendering all run through the
pinned Axmol engine. The gameplay core remains a deterministic C++ layer called
by the Axmol adapter; it is not a second renderer or a replacement engine.

## OpenGD study

OpenGD describes itself as an unfinished, unmaintained Geometry Dash remake
built on Axmol. Its README says its aim was 1:1 gameplay with performance
improvements, while noting that levels were not playable in the published
state. We use it as an architectural reference, not as a source of verified
performance numbers or a drop-in game implementation.

The inspected OpenGD gameplay code demonstrates these useful ideas:

- X-axis level sections, with object lists grouped by section.
- A camera-window visibility pass that activates nearby sections and removes
  distant sprites from the active scene graph.
- SpriteBatchNode grouping by texture atlas, z-layer and blending path.
- Collision work restricted to sections around the player, rather than
  scanning every level object.

These are design observations from OpenGD's public source, not proof that every
implementation detail is correct for GD 2.2 or that it improves every device.

## Falkana implementation policy

1. **Keep simulation and rendering windows separate.** Render streaming may
   defer off-screen visual nodes, but it must never suppress collision,
   trigger, portal, checkpoint, or gameplay-state processing.
2. **Use conservative collision candidates.** The collision window must include
   objects ahead of and behind the player far enough for the largest relevant
   hitboxes, speed and per-frame movement. Exact bounds will be tuned against
   RobTop reference behavior.
3. **Batch without changing draw order.** Group compatible sprites by atlas,
   blend state and layer only where the original z-order is preserved. Different
   textures or blend states cannot be merged into one ordinary sprite batch.
4. **Avoid per-frame allocations.** Reuse section lists, candidate buffers,
   transform data and render queues. Reserve capacity during level loading.
5. **Do not parallelize authoritative gameplay updates.** Player motion,
   collision response, trigger ordering, portals and state changes remain
   deterministic and ordered. Background parsing, decompression, texture
   preparation and immutable culling preparation may be asynchronous, with
   final Axmol node creation on the render thread.
6. **Measure before adding custom rendering.** First use Axmol's renderer and
   atlas batching. A custom quad/instance path is a later option only if
   profiling proves CPU submission is still the bottleneck and it preserves
   texture, blend, shader, color-channel and z-order semantics.

## Current code

- `Core/ObjectSectionIndex`: maps source object indices into X sections.
- `Core/LevelSectionWindow`: computes independent camera/render and
  player/collision section ranges. It only selects candidate sections and does
  not change simulation.
- `Core/GdLevelObjectStream`: lossless property-key/value records for decoded
  level object streams; decompression and full object construction are separate
  remaining steps.
- `EngineAdapter/Gd22AxmolRuntime`: attaches the ordered GD 2.2 simulation
  pipeline to Axmol's update lifecycle.

## Validation gates

- Unit tests for section boundaries, invalid coordinates and empty levels.
- Compare candidate collisions and trigger order against the RobTop reference.
- Compare rendered object ordering and blending against reference captures.
- Profile draw calls, CPU frame time, GPU frame time, allocations and memory on
  the Galaxy M14 4G before enabling aggressive streaming or custom batching.

## Upstream reference

OpenGD: https://github.com/Open-GD/OpenGD (GPL-3.0; unmaintained according to
its README). This document records high-level architectural observations only;
it does not copy OpenGD implementation code.
