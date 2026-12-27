# Falkana final engine/game separation boundary — 2026-12-27

Branch: `toolchain/reverse-engineering-lab`

## Purpose

This document defines the actual runtime boundary for replacing the Cocos2d-x services embedded in the original Geometry Dash 2.2081 Android library with Axmol. It is deliberately not a claim that the original monolithic `libcocos2dcpp.so` has already been split into two complete, independently linkable binaries.

## Separation result currently present in Falkana

### A. Engine-neutral Geometry Dash gameplay core

The CMake target `falkana_gameplay` is a standalone static library built from `src/gameplay` and `src/runtime`. Its public headers are under `include/falkana/gameplay` and `include/falkana/runtime`.

The core uses standard C++ state and callback seams. It must not include Axmol or Cocos headers, expose `ax::*` or `cocos2d::CC*` types, or link a rendering engine. Existing recovered slices include player update/movement, collision contacts and dispatch, frame-step/substep planning, object-record parsing/projection, color setup, object registration, and PlayLayer lifecycle coordination.

These are recovered/typed slices, not a complete port of every Geometry Dash function. In particular, the original `PlayerObject::updateMove`, `updateJump`, and the full collision orchestration still require further reconstruction; callback seams must not be mistaken for completed behavior.

### B. Axmol-only engine adapter

The Android integration owns the Axmol dependency. `include/falkana/axmol/adapter.hpp` and `android-integration/src/axmol/adapter.cpp` are the engine-facing boundary. The Android shared target links `falkana_gameplay` and Axmol; gameplay core remains a separate static target.

All scene graph, sprite, texture, action, director, coordinate conversion, scheduling, and presentation operations belong behind this adapter. New gameplay code must use engine-neutral values and callbacks rather than engine objects.

### C. Platform and third-party services

Android/JNI integration stays outside the gameplay core. FMOD and other third-party systems are separate service dependencies; they must not be misclassified as Cocos or copied into the Axmol adapter without identifying their actual ABI and ownership.

### D. Original binary evidence — preserve, do not rewrite

Ghidra pseudo-C, assembly, xrefs, symbol inventories, vtables, RTTI, and the original `libcocos2dcpp.so` remain evidence about the shipping binary. Cocos names in that evidence are expected and are not runtime dependencies of Falkana.

The separate Geode physics profiler also retains original Cocos ABI types because it hooks the original Geometry Dash process. It is not part of the Falkana Axmol runtime and must remain isolated.

## Original binary boundary evidence

The existing Ghidra boundary export contains 26,587 function records and 199,594 call/reference edges. Its conservative candidate buckets were:

- 3,912 engine candidates
- 10,718 game candidates
- 11,121 unclassified
- 283 platform API candidates
- 165 engine API candidates
- 256 external unclassified
- 132 third-party candidates

These are heuristic buckets, not a final ownership partition. The game bucket includes standard-library and other non-game namespaces; unclassified functions may belong to the engine, game, or third-party code. Cross-boundary call counts prove interaction, not ownership. A final binary-level partition requires demangled symbols, class/type evidence, vtables/RTTI, object ownership, and verified caller/callee behavior.

## Rules for completing the split

1. Match each original function against Android64 Ghidra body/assembly/xrefs first.
2. Use Geode SDK definitions to name classes, fields, signatures, and offsets; use iArtie/Web Decomp only as corroborating source references after matching version and behavior.
3. Classify each function as: gameplay logic, engine service, platform service, third-party service, or unresolved bridge. Record confidence and evidence.
4. Keep gameplay data structures engine-neutral. Replace engine-owned containers, reference counting, actions, scene nodes, textures, and director access with explicit Falkana values/callbacks and Axmol adapter operations.
5. Preserve original ordering, numeric behavior, object IDs, ownership/lifetime, and scheduling. Do not invent defaults or change the physics timestep.
6. Add tests for each recovered behavior and keep the Cocos-free runtime audit mandatory.
7. Only declare the split complete when the full required gameplay path is implemented and the Android shared library's dependency/symbol audit proves that no Cocos runtime is linked.

## Current completion statement

The source architecture is separated into an engine-neutral gameplay core and an Axmol-only Android integration. The original monolithic Geometry Dash library has **not** yet been fully decomposed into a complete standalone game-logic library. The remaining work is semantic recovery and replacement of all original engine/service bridges, followed by full-level runtime integration and device validation.
