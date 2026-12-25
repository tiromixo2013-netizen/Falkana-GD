# Falkana CPU Worker Pool and Core Budget

## Decision

The runtime uses a persistent C++17 worker pool rather than creating threads per frame.

- The calling/game thread participates in task execution; it is not idle at the barrier.
- Default on an eight-core device: up to **6 worker threads + the caller**, leaving one logical CPU available to Android/system work.
- Eight-core full-load benchmark: up to **7 worker threads + the caller** when explicitly configured.
- On a six-core device, default reserve-one-core mode selects up to 4 worker threads + caller; the no-reserve benchmark selects up to 5 + caller.
- The pool caps itself at 7 worker threads and never pins threads to particular cores. Android's scheduler can place work across big/little cores and migrate it under thermal pressure.
- If hardware concurrency is unknown, the pool conservatively falls back to four logical CPUs before applying the configured cap.

## Safety properties

1. Persistent workers avoid per-frame thread creation/destruction.
2. The caller helps drain queued tasks while waiting, so configured worker threads plus the caller can all compute concurrently.
3. `parallelFor` partitions a range into deterministic contiguous, non-overlapping chunks.
4. Each task writes only to its assigned output range; shared game objects must not be mutated from worker callbacks.
5. The caller waits at a batch barrier before consuming results.
6. The first worker exception is rethrown on the caller after all tasks finish.
7. Nested dispatch from one of this pool's workers runs inline, preventing pool self-deadlock.
8. No CPU affinity is forced; this avoids hard-coding assumptions about Helio G85 or Snapdragon 680 cluster topology.

## Intended integration boundary

Parallelize only independent work initially:
- transform calculations into a separate write buffer;
- trigger visual/color parameter preparation when dependencies are explicit;
- spatial-grid construction and collision candidate generation;
- visibility culling and render-instance preparation.

Keep the following serialized until dependency and original call-order evidence proves otherwise:
- player kinematics and jump state;
- collision response and ground-contact state writes;
- order-sensitive trigger dispatch;
- Axmol scene graph mutation, action scheduling, and Vulkan command submission.

A worker callback must not call Axmol scene-graph APIs. Workers prepare plain data; the main/render thread commits it.

## Core budget

The six-worker default means six background workers plus the calling thread on an eight-core device. It is a conservative starting point, not a claim that this setting is always fastest. Benchmark 2, 4, 5, 6, and 7 workers on both target phones, recording frame time, CPU time, missed frames, memory, and thermal throttling. Select the best sustained setting, not the highest short burst score.

## Scope

This commit provides the worker pool primitive and tests only. It does not yet route the recovered game simulation, collision pipeline, or Axmol renderer through the pool. That integration must be incremental and preserve deterministic gameplay order.
