# Parallel gameplay work audit

## Scope
Audit the recovered `GJBaseGameLayer::update(float)` and
`processMoveActionsStep(float, bool)` ordering before introducing more worker
pool work. This is a safety gate, not a claim that the original game has been
fully reconstructed or integrated.

## Evidence currently available
- `GJBaseGameLayer::update(float)` at VA `0x0099D808` provides the frame and
  substep ordering documented in `GAMEPLAY_UPDATE_COORDINATOR_EVIDENCE.md`.
- `processMoveActionsStep(float, bool)` establishes this serial sequence:
  queued command marking, dynamic-object actions (phase 1), transform actions,
  rotation actions, dynamic-object actions (phase 0), move actions, player
  follow, advanced follow, follow actions, area actions, then editor quick
  updates.
- The currently checked-in decompiler evidence does not include complete,
  validated bodies for `processAreaActions`, `processTransformActions`,
  `processRotationActions`, or the dynamic-object action routines. Their
  internal read/write sets and cross-object dependencies therefore remain
  unknown.
- The name `processAreaEffects` is not established by the inspected
  decompiled source. Do not conflate it with the confirmed
  `processAreaActions` call.

## Parallelization decision

| Work unit | Decision | Reason |
|---|---|---|
| AABB overlap prefilter over immutable snapshots | Allowed | Independent read-only candidate tests; results compacted and callbacks run serially in original order. |
| Collision narrowphase callbacks / membership mutation | Serial | Callbacks may mutate state and section membership. |
| Player update, jump, and internal actions | Serial | Stateful player transitions and recovered ordering must remain intact. |
| Transform / rotation action routines | Not approved yet | Full bodies and object dependency graph are not available in current evidence. |
| Dynamic-object actions | Not approved yet | Phase ordering is known, but per-object read/write sets are not. |
| Player-follow / advanced-follow / follow actions | Not approved yet | Potential dependency on player and previously updated object state. |
| Area actions | Not approved yet | Full routine and mutation behavior not yet recovered. |

## Required evidence before adding a worker stage
1. Recover the complete ARM64 decompilation and raw disassembly for the exact
   routine, including all direct callees and relevant global/table references.
2. Identify each object's inputs, outputs, shared state, and mutation points.
3. Establish whether each candidate can be evaluated from an immutable
   pre-step snapshot without observing another candidate's writes.
4. Preserve original ordering for reductions, event emission, callbacks,
   object-list changes, and all state commits.
5. Add deterministic serial-versus-parallel tests, including adversarial
   cross-object dependencies and repeated runs.
6. Benchmark on both target Android devices before enabling the worker path by
   default. No phone speedup is claimed by this audit.

## Current implementation boundary
The worker pool remains suitable for independent read-only calculations such
as the existing AABB prefilter. This audit does not add speculative worker
dispatch to the game-layer action pipeline. The typed action coordinator is
still an ordered callback seam; it is not the original action implementation.

## Next extraction target
Recover the exact bodies and xrefs for `processAreaActions` and
`processTransformActions`, then inspect their callees and object mutation
sites. Choose a parallel candidate only after the dependency graph is
demonstrably safe.
