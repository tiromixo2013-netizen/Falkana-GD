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


## Direct-callee recovery — run 52416125186

The next extraction completed successfully on the exact branch HEAD `eca8ba5501ef0e18fc5a892afbff0eb6ac86335e6fff32ceae11d9efd2c615f3`.
- Workflow: run `52416125186`, conclusion `success`.
- Artifact: `falkana-targeted-ghidra-recovery-52416125186`, artifact ID `18099209653`, 517,330 bytes.
- Artifact SHA-256: `2b20932ebcc6014eb25f10461adce7b0840e10ad9354c45cfd4e748cba1ccd8f`.
- The run uploaded 251 files. The nine requested exact-address targets are present with C decompilation, ARM64 assembly and xrefs (where emitted).

### Recovered mutation contracts

| Callee | VA | Body bytes | Evidence and dependency conclusion |
|---|---:|---:|---|
| `processAreaEffects` | `0x0099c22c` | 2956 | Sorts the supplied EnterEffectInstance vector using the registered comparator, calls transition updates, resolves target objects/groups, changes GameObject position/offset and cached-rect fields, dirtifies rects, appends to layer pending-object vectors, and invokes virtual callbacks. Strongly serial; its caller's three action-type passes are semantically significant. |
| `processAdvancedFollowAction` | `0x00983aa8` | 4180 | Resolves special-key/group mappings and iterates group objects; reads/writes per-object physics stamps, positions and follow state, can call moveObject/moveObjects, uses random values and mutates the AdvancedFollowInstance. Serial; not a pure per-instance calculation. |
| `prepareTransformParent` | `0x00962884` | 104 | Retains the current parent object, clears/reinitializes it through a virtual call, selects one of two layer-owned parent containers based on the bool, inserts the parent via a virtual method, then releases it. Mutates shared parent/container state. |
| `claimMoveAction` | `0x00962dd0` | 308 | ARM64 confirms lookup in the effect-manager move-command hash buckets by action ID, checks two claim flags, sets the move-claimed flag, and either returns stored coordinates or zeros the selected command's accumulated per-object values. The decompiler's recovered C parameter mapping is ABI-inconsistent (register x8 is the hidden CCPoint return pointer; w1 is the ID and w2 the bool), so do not translate the decompiled signature literally. Claim operation is shared mutable state. |
| `claimRotationAction` | `0x0096e04c` | 784 | Searches the effect manager's ordered map keyed by two integers, marks matching command objects as claimed, accumulates angle deltas into caller-provided outputs, and removes/erases tree nodes in cleanup paths. Serial and order-sensitive. |
| `getMoveCommandNode` | `0x009aec0c` | 428 | Looks up/creates a CCMoveCNode in the effect manager's hash table, obtains/reinitializes a pooled command node, inserts it into the map and manager vector, and appends the GroupCommandObject2 association to the node. Allocation, pool and hash/vector mutation: serial. |
| `getTempGroupCommand` | `0x009a9be0` | 196 | Pops a GroupCommandObject2 from a reusable pool or allocates/constructs one, then appends it to the manager's active temporary-command vector. Serial allocator/pool/container mutation. |
| `stepTransformCommand` | `0x00b6b9cc` | 160 | Updates command timing/previous-value fields; in one branch calls the base step, then advances the stored double accumulator and conditionally synchronizes the second value. Mutates the command object; can only run in its existing ordered command pass. |
| `getRotateCommandAngleDelta` | `0x00963528` | 552 | Reads object positions/rotations, optionally applies position limits, computes direction angles with atan2/sqrt, then calls convertToClosestDirection with the trigger's stored angle offset. The trigonometric subcalculation is locally read-oriented, but its inputs include virtual object state and position-limit helper outputs; no safe standalone parallel boundary is established. |

### Updated parallelization decision

This recovery does **not** reveal a new safe runtime parallel region among these callees. In particular:
- Command lookup/claim/create/step functions share effect-manager maps, pools, vectors and command-object claim flags.
- Transform-parent preparation and rotation claims modify shared manager/layer structures.
- Area and advanced-follow routines mutate cross-object state, stamps, cached rectangles, vectors and callbacks.
- Angle computation is a possible future read-only precompute candidate only after stable immutable snapshots are defined and virtual getter/limit semantics are reproduced. No dispatch is approved yet.

The current approved parallel work remains the immutable-snapshot AABB overlap prefilter, with ordered serial compaction and callbacks. Physics phase order remains unchanged. No measured M14/A05 speedup is claimed.

### Next reconstruction step

Build a field-level read/write and alias map for the recovered helpers and their callers, then identify the narrowest deterministic read-only calculation that can be lifted without changing random-number consumption, group iteration order, command claims, callback order, or object mutation timing. Also recover the remaining direct helpers used by these routines (especially the registered sort comparator, transition update, target/group resolution, and position-limit helpers) before assigning semantic names to raw offsets.


## Second nested-helper recovery — run 52458599129

- Workflow run: `52458599129`, conclusion `success`, branch HEAD `7bb9587659e89eb38dd915b5b011659535bbf1b5c2e92fc35644d22ed0f78286`.
- Artifact: `falkana-targeted-ghidra-recovery-52458599129`, ID `18118377469`, 526,099 bytes.
- Artifact SHA-256: `3346babd1c92842a4e6ca80c5fd218fcd98c3dfa681f7c0b248098b6a40b84db`.
- The archive contains the four newly requested targets plus additional collision, section-ordering, and transition helpers emitted by the workflow.

### Newly recovered direct helpers

| Helper | VA | Body bytes | Recovered behavior | Dependency decision |
|---|---:|---:|---|---|
| `EnterEffectInstance::updateTransitions` | `0x00b6bd78` | 272 | Walks a linked transition list; advances each entry's elapsed value by delta; applies the final value and unlinks/deletes completed entries; otherwise computes easing via `getEnterEasingValue` and interpolates through `setValue`. Copies three current values into previous-value slots after the pass. | Serial: mutates list nodes, instance values and deletion state; iteration order and easing calls are observable. |
| `Global::applyPositionLimits` | `0x0095c2d0` | 412 | Applies up to four optional object-provided coordinate bounds to a CCPoint using virtual getter slot `+0x540`: lower/upper constraints for x and y. | The arithmetic is small, but the inputs require virtual object reads and the function mutates the supplied point. Could be folded into a pure snapshot calculation only after getter semantics and bounds are copied into immutable inputs. |
| `GJBaseGameLayer::moveObjects` | `0x00962f04` | 304 | Iterates the supplied CCArray; updates per-object movement stamps and cached position values, dirtifies rectangles, conditionally adds x/y deltas to object positions, dirtifies position, and invokes a layer virtual callback for each object; then invokes a final layer callback for the array. | Strictly serial: writes shared objects and cached geometry and emits per-object plus final callbacks. |
| `GJBaseGameLayer::moveObject` | `0x00963034` | 84 | Adds one object to the layer's temporary movement array, calls `moveObjects`, then removes the first array element. | Serial wrapper around shared temporary-container mutation and callback-producing movement. |

### Additional recovered evidence

- `Global::mIDCompSort` at `0x009547dc` is a 28-byte comparator that orders `GameObject*` by the unsigned 32-bit value at object offset `+900` (decimal). Its xrefs include `sortSectionVector` and `checkCollisions`. This establishes an ID-based ordering key, but does not by itself prove that every section vector is globally sorted at every point.
- `updateTransitions` is called from `processAreaEffects` at `0x0099c2f0`, and from `updateEnterEffects` at `0x009583b8` and `0x009583f4`.
- `applyPositionLimits` is called from `getRotateCommandAngleDelta` at `0x00963640`.
- `moveObjects` is called from `processMoveActions` at `0x0096313c`, three sites inside `processAdvancedFollowAction`, and `moveObject`. `moveObject` itself is called from two sites inside `processAdvancedFollowAction`.
- The workflow also emitted exact decompilation for `updateCollisionBlocks`, `checkCollisionBlocks`, `checkCollisions`, `collisionCheckObjects`, `updatePlayerCollisionBlocks`, `sortSectionVector`, `removeObjectFromSection`, `reorderObjectSection`, `updateObjectSection`, and `addToSection`. These are useful for the next collision/section dependency pass; they are not yet translated into the new engine-neutral implementation by this extraction alone.

### Parallelism conclusion

No new live gameplay worker region is approved. `moveObjects` confirms that object fan-out is not independent work: it performs object writes and callbacks in array order. `updateTransitions` similarly mutates a linked list and invokes value/easing operations. The only candidate for future isolated computation remains a snapshot-only calculation (for example, position-limit arithmetic or angle math) after all virtual reads and mutable state are materialized into immutable per-item inputs, followed by serial ordered application. Do not change random consumption, transition removal order, group iteration order, callback order, or the existing physics phase sequence.


## Area-action and advanced-follow recovery — run 52460350824

- Workflow run `52460350824`: success; artifact ID `18119274047`, 331 files, 594,869 bytes.
- Artifact SHA-256: `c2bb75a2a3a30c44f21770f6910035e7a774ddd8e24e6571d6b62ca4f75067ad`.
- New exact-address exports cover area Fade/Tint/Move/Rotate/Transform, group lookup, special-key encoding, follow-speed and saved-position helpers, object rotation, game-object physics lookup, and advanced-follow processing.

### Directly confirmed semantics

| Function | Confirmed behavior | Parallelism implication |
|---|---|---|
| `getSpecialKey` (`0x00960a10`) | Encodes `100000000 + param1 + (param2 ? 10000000 : 0) + (param3 ? 1000000 : 0)`. | Pure integer calculation, safe to compute independently when inputs are already captured. |
| `getGroup` (`0x0095d2bc`) | Clamps group index to [0, 9999], reads cached group slot; if absent creates a CCArray, inserts it in dictionary and cache. | Lookup/create is shared mutable state; keep serial or pre-resolve immutable group snapshots. |
| `getTargetGroup` (`0x00960b04`) | Selects array at index `param1 + 1` from the layer target-group array, then dictionary lookup by `param2`. | Read-only only if both containers are stable and no concurrent mutation occurs. |
| `getEnterEasingValue` (`0x0095846c`) | For easing type -1 returns input unchanged; -2 delegates to GameToolbox easing; otherwise interpolates adjacent entries in layer easing table at `+0x3098`, using fixed scale constants. | Candidate pure math only after easing-table values and parameters are copied to an immutable snapshot. |
| `EnterEffectInstance::setValue` (`0x00b6bc60`) | Switches property index 0–30 to a specific float field within the instance (including offsets 0x30–0x9c and 0xb0–0xb8). | Direct mutable instance write; serial. |
| `processAreaFadeGroupAction` (`0x00961abc`) | Iterates the input group in order; reads each object's virtual position; computes radial/axis distance and normalized/clamped fade; applies opacity directly or resolves target groups and applies opacity to each target. Updates layer counters. | Serial: virtual reads, object opacity writes, nested group iteration, and counters. |
| `processAdvancedFollowActions` (`0x0099661c`) | Sorts the active AdvancedFollowInstance vector with a comparator, processes entries in resulting order, then compacts/removes completed entries and updates an internal hash/list structure. | Strictly serial due sorting, mutable instance flags, per-entry processing, compaction, and linked/hash bookkeeping. |

### Area and follow handlers: extraction coverage

- Successful decompilation outputs exist for `processAreaTintGroupAction`, `processAreaMoveGroupAction`, `processAreaRotateGroupAction`, and `processAreaTransformGroupAction`; their full bodies are in the run artifact and should be mapped field-by-field before any replacement is written.
- Successful outputs also exist for `processAdvancedFollowAction`, `getFollowSpeedVal`, `getSavedPosition`, `getGameObjectPhysics`, `rotateObject`, and `rotateObjects`. Their presence is extraction evidence, not yet a verified engine-neutral port.
- `processAdvancedFollowActions` confirms ordering is determined by a comparator before action processing. Preserve that comparator and the resulting iteration order; do not parallelize action execution itself.

### Current safe parallel boundary

The latest evidence strengthens a narrow rule: only detached numeric work can be parallelized. Candidate calculations include special-key arithmetic and easing/geometry calculations after all object virtual reads, group resolution, random inputs, and source fields have been captured into immutable per-item records. Apply all resulting changes in original source order on the main simulation thread. Group creation, target resolution against mutable containers, area action fan-out, object rotation/movement, transition writes, callbacks, and advanced-follow sorting/compaction remain serial.

No new worker dispatch was added. The next implementation step is a field-access/dependency map for the five area handlers and advanced-follow chain, then identify exact snapshot inputs and verify their producer lifetime before creating any parallel calculation batch.



## Heavy physics and area-transform helper recovery — run 52548744604

- Workflow run `52548744604`: success; branch head `8fd42e677a2a826ce1c8c9b45a695c6cd49dbe794a2ee30e598f0a51d1677670`.
- Artifact ID `18157282102`, 634,756 bytes; SHA-256 `0f976921b68b6c86a8bedd8c9e2844108cbee06921ebaacf4e070874da3e0772`.
- Exact-address decompilation emitted for the new area-transform, color, follow and physics helpers.

### Newly inspected heavy routines

| Routine | VA | Evidence from recovered body | Parallel decision |
|---|---:|---|---|
| `rotateAreaObjects` | `0x00971a90` | Iterates group objects; flushes pending movement/rotation offsets, updates per-step stamps and cached rectangles, prepares shared transform parents, applies affine transforms, dirtifies bounds and invokes layer callbacks. | Keep the routine serial. Only detached transform-matrix / point math could later be precomputed from immutable snapshots. |
| `transformAreaObjects` | `0x00972c54` | Iterates the target group and applies transform-parent / object state changes with per-object cache and rectangle updates. | Keep serial; object writes, parent state and callbacks are shared. |
| `modifyObjectPhysics` | `0x00963938` | Applies randomized velocity multipliers and follow-speed adjustments; consumes several calls to `fast_rand_0_1`, then updates the physics record. | Keep serial as-is: shared RNG consumption and physics-state writes make naive parallel execution nondeterministic. |
| `transformColor` | `0x00680df0` | Converts RGB↔HSV, applies hue/saturation/value transforms and clamps channels. It also uses a shared last-input/result cache. | Arithmetic is a parallel candidate only after replacing the shared cache with a pure snapshot-based helper or proving thread-safe cache isolation. |
| `getMultipliedHSV` / `multipliedColorValue` | `0x006812c0` / `0x00681070` | Small color multiplier arithmetic helpers. | Candidate pure math once arguments are copied; no worker dispatch until exact callers and data lifetimes are mapped. |
| `convertToClosestDirection` | `0x009634c8` | Numeric angle quantization using absolute value, division and integer truncation. | Pure arithmetic candidate with validated nonzero divisor and captured inputs. |
| `getTargetGroupOrigin` | `0x00960b2c` | Small group-origin lookup helper. | Container stability and object lifetime must be established before any parallel read. |
| `tryGetObject`, `getLastPosition`, `getUnmodifiedPosition` | various | Object / cached-position reads. | Only safe against immutable snapshots; do not read live mutable objects from worker threads. |

### Heavy-function rule carried forward

Do not forget the expensive gameplay routines already identified: `updateMove`, `updateJump`, `processAreaEffects`, the five area group handlers, `rotateAreaObjects`, `transformAreaObjects`, `processAdvancedFollowActions`, and `processAdvancedFollowAction`. Their recovered bodies contain stateful iteration, callbacks, RNG, group/container changes, or cross-object writes. They remain serial until a specific read-only numeric substage is extracted and validated.

The immediate worker candidates are narrow calculations only: AABB overlap prefilter (already implemented against immutable snapshots), angle quantization, color math without shared cache, and transform/position math computed from immutable per-object records. Worker results must be committed in original object/group order. No RNG, object mutation, group lookup/create, parent preparation, callbacks, or collision resolution moves to workers in this pass.

The artifact also confirms that extraction is not implementation: these decompiled bodies are evidence for reconstruction, not drop-in C++ ports. No live Axmol wiring or phone performance gain is claimed.
