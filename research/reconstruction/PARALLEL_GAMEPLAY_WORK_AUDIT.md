# Recovered gameplay action bodies — dependency audit

## Run and source identity
- Targeted Ghidra workflow run: `52414609478` — completed successfully.
- Source Android64 analysis run reused: `52307581186`.
- Artifact: `falkana-targeted-ghidra-recovery-52414609478` (215 files; 475,519 bytes).
- Artifact SHA-256: `b830fd151f18a0b2c50f3e37d3513e2090eb24c20cad30c7e2aa885d6594dae2`.
- Library: `libcocos2dcpp.so`; the decompiler recovered the seven action routines below as C source, plus ARM64 assembly, xrefs, and variable-storage CSVs.

## Exact recovered routines

| Routine | VA | Body bytes | Evidence files |
|---|---:|---:|---|
| `processAreaActions(float,bool)` | `0x0099cdc4` | 1008 | C, ASM, xrefs, variables |
| `processTransformActions(bool)` | `0x0096ea88` | 2836 | C, ASM, xrefs, variables |
| `processRotationActions()` | `0x0096e35c` | 1832 | C, ASM, xrefs, variables |
| `processDynamicObjectActions(int,float)` | `0x009797fc` | 1752 | C, ASM, xrefs, variables |
| `processPlayerFollowActions(float)` | `0x0096328c` | 568 | C, ASM, xrefs, variables |
| `processAdvancedFollowActions(float)` | `0x0099661c` | 972 | C, ASM, xrefs, variables |
| `processFollowActions()` | `0x00963b48` | 672 | C, ASM, xrefs, variables |

All seven are called from `processMoveActionsStep` at `0x0099d1b4`; their exact call sites in that coordinator are preserved in the xref files. The order documented in `GAMEPLAY_UPDATE_COORDINATOR_EVIDENCE.md` remains the required serial commit order.

## What the bodies establish

### Area actions — serial mutation path
- Starts by setting a per-step index and calls `processAreaEffects` three times for area-action types 2, 1, and 0.
- Iterates a pending `GameObject*` collection and directly changes object flags, position/offset-related fields, per-step stamps, and cached rectangle values.
- Calls virtual object methods and `GameObject::dirtifyObjectRect`; calls back into the layer through a virtual slot when position-related deltas are nonzero.
- Compacts/requeues pending objects and may grow a vector; a later pass writes object fields again.
- Therefore this routine is not safe to parallelize as-is. The nested `processAreaEffects` body must be recovered before its semantics can be fully mapped.

### Transform actions — serial group/parent mutation path
- Saves and restores state from the camera/view object at `this+0x1030`.
- Copies a transform-action collection into a temporary buffer, then iterates it.
- Uses group lookup variants, `tryGetMainObject`, `prepareTransformParent`, `claimMoveAction`, and `claimRotationAction`.
- Mutates object scale/rotation/position-related state; invokes `addToCustomScaleX/Y`, `fastRotateObject`, `calculateOrientedBox`, and `dirtifyObjectRect`.
- Group membership, transform-parent relationships, claims, and object updates are shared state. No safe per-object worker boundary is proven.

### Rotation actions — serial group/parent mutation path
- Uses the same group lookup, transform-parent preparation, move/rotation claim, object bounds, and dirtification helpers as transform actions.
- Calls `GameObject::addRotation` and affine point transformation while iterating grouped objects.
- Its dependency on transform-parent state and the shared claim helpers means it must remain serial relative to transform actions and other group mutations.

### Dynamic-object actions — serial command-graph path
- Processes effect-manager command structures and invokes `getMoveCommandNode`, `getTempGroupCommand`, `registerRotationCommand`, and `GroupCommandObject2::stepTransformCommand`.
- Uses an internal hash-table insertion path and temporary vector/memory operations.
- This changes command-graph / effect-manager state; parallel command processing is not approved without recovering the command-node and manager mutation contracts.

### Player-follow and follow actions — serial object fan-out
- Player-follow reads player old-position data and group membership, then updates object position/rect bookkeeping and invokes layer callbacks.
- Follow actions compute deltas from current and cached object positions, update follow-instance state, query/update effect-manager following state, iterate group members, and mutate their positions.
- These are order-sensitive cross-object writes, not independent object-local calculations.

### Advanced-follow actions — serial ordering and container mutation
- Sorts `AdvancedFollowInstance` entries using the recovered comparator path, calls `processAdvancedFollowAction`, removes/compacts inactive entries, and mutates a linked/hash-bucket-like structure.
- Sorting, per-instance processing, compaction, and container mutation must remain serial until the callee's semantics and stable partition boundaries are established.

## Parallelization decision after this recovery

| Work | Decision | Reason |
|---|---|---|
| Existing AABB overlap prefilter over immutable snapshots | Keep parallel | Pure per-candidate reads with ordered serial callback/compaction stage. |
| Area, transform, rotation, dynamic-object, player-follow, advanced-follow, follow routines | Keep serial | Each routine mutates shared game objects, group/manager/container state, emits callbacks, or depends on previous phase results. |
| Potential transform math precompute | Candidate for a later isolated experiment only | Must first recover helper bodies and prove immutable inputs, no parent/group dependencies, and ordered commit. Not approved for runtime dispatch now. |

## Next targeted extraction

Recover the direct callees that define the mutation contracts:
- `processAreaEffects` (`0x0099c22c`)
- `processAdvancedFollowAction` (`0x00983aa8`)
- `prepareTransformParent` (`0x00962884`)
- `claimMoveAction` (`0x00962dd0`)
- `claimRotationAction` (`0x0096e04c`)
- `getMoveCommandNode` (`0x009aec0c`)
- `getTempGroupCommand` (`0x009a9be0`)
- `stepTransformCommand` (`0x00b6b9cc`)
- `getRotateCommandAngleDelta` (`0x00963528`)

Then build a field-level read/write and alias graph. Do not add worker dispatch until an isolated read-only calculation can be separated from all mutations and tested against the original serial output. No phone speedup is claimed; M14 and A05 measurements remain pending.
