# PlayLayer lifecycle reconstruction — 2026-12-27

## Source evidence

Based on the exported Geometry Dash 2.2081 ARM64 functions from targeted artifact 17940943198:

- PlayLayer::init — target 0x006E5FD0
- PlayLayer::setupHasCompleted — target 0x006DC284
- PlayLayer::createObjectsFromSetupFinished — target 0x006D7CB0

These C exports are decompiler evidence from the original combined library. Their Cocos calls are treated as engine-service boundaries, not copied into Falkana gameplay interfaces.

## Recovered lifecycle ordering

### Initialization

1. Initialize the GJBaseGameLayer base; abort immediately if it rejects initialization.
2. Retain/bind the selected level and initialize run state.
3. Reset active enter effects and create the layer-owned collections.
4. Set up game layers, particle/debug resources and the player objects.
5. Decode the level payload and perform the original level-type-specific integrity decision.
6. On integrity failure, show the load-failure state; the original routine still proceeds to prepare object creation.
7. Prepare incremental level-object creation.

### Incremental object creation

PlayLayer::init drains processCreateObjectsFromSetup batches synchronously while the original progress field is below 1.0, unless the caller's defer-processing argument is true. The port preserves this gate and does not impose an invented batch limit.

### Object-creation finalization

1. Sort user coins and update the first three coin entries.
2. Create/place the end portal when the original completion condition requires it.
3. Sort speed objects.
4. Order spawn objects.
5. Update maximum gameplay Y.
6. Release the temporary object batch.
7. Advance creation-history/color bookkeeping.

### Setup completion

The extracted setupHasCompleted body establishes this order: create text layers; update special groups; optimize color/opacity groups; scan dynamic/active save objects; update layer/batch capacities; ensure LevelSettingsObject; synchronize initial effect colors; create background/middleground/ground; configure platformer presentation; reset player; initialize music/audio effects; create attempt/info labels; update camera; setup level start; create start object and player collision block; prepare music/startup action; schedule game update; check spawn objects/apply initial effects; update level colors/proximity effects; enforce hacked-level exit.

## Falkana implementation

Engine-neutral contract and implementation:
- include/falkana/gameplay/play_layer_lifecycle.hpp
- src/gameplay/play_layer_lifecycle.cpp
- tests/gameplay/play_layer_lifecycle_tests.cpp

The coordinator exposes callbacks only. It does not expose Cocos classes, Cocos ownership types, or Cocos ABI. Axmol-specific scene graph, sprite, texture, audio and scheduling operations must be implemented behind the integration callbacks.

The implementation preserves the base-init early return, integrity-failure presentation while continuing object preparation, synchronous-vs-deferred object creation gate, and callback order for object finalization and setup completion.

## Verification status

A regression test target was added to CMake and a dedicated GitHub Actions workflow was added at .github/workflows/validate-play-layer-lifecycle.yml. Do not label the new target CI-passing until that workflow completes successfully.

This is lifecycle orchestration, not a full PlayLayer port. Remaining work includes the internal decompression/integrity algorithms, incremental object parser/instantiation, object registries and trigger wiring, level-specific state, and concrete Axmol adapter callbacks. Audio remains a separately identified FMOD integration boundary.