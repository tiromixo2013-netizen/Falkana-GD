# Falkana CPU Worker Pool and Core Budget

## Decision

The runtime uses a persistent C++17 worker pool rather than creating threads per frame.

- Default: up to **6 worker threads**, with the game/main thread separate.
- Eight-core benchmark mode: up to **7 worker threads + main thread** when explicitly configured.
- On a six-core device, default reserve-one-core mode selects up to 5 workers; an explicit benchmark profile can use 6.
- The pool caps itself at 7 workers and never pins threads to particular cores. Android's scheduler can place work across big/little cores and migrate it under thermal pressure.
- If hardware concurrency is unknown, the pool conservatively falls back to two logical CPUs before applying the configured cap.

## Safety properties

1. Persistent workers avoid per-frame thread creation/destruction.
2. `parallelFor` partitions a range into deterministic contiguous, non-overlapping chunks.
3. Each task writes only to its assigned output range; shared game objects must not be mutated from worker callbacks.
4. The caller waits at a batch barrier before consuming results.
5. The first worker exception is rethrown on the caller after all tasks finish.
6. Nested dispatch from one of this pool's workers runs inline, preventing pool self-deadlock.
7. No CPU affinity is forced; this avoids hard-coding assumptions about Helio G85 or Snapdragon 680 cluster topology.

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

The six-worker default is a conservative starting point, not a claim that six is always fastest. Benchmark 2, 4, 5, 6, and 7 workers on both target phones, recording frame time, CPU time, missed frames, memory, and thermal throttling. Select the best sustained setting, not the highest short burst score.

## Scope

This commit provides the worker pool primitive and tests only. It does not yet route the recovered game simulation, collision pipeline, or Axmol renderer through the pool. That integration must be incremental and preserve deterministic gameplay order.
