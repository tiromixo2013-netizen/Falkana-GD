# Gameplay update coordinator evidence

## Sources
- `GJBaseGameLayer::update(float)`, VA `0x0099D808`, Ghidra output `0x99d808.c` (622 lines).
- `GJBaseGameLayer::processMoveActionsStep(float, bool)`, VA `0x0099D1B4`, output `0x99d1b4.c`.
- `GJBaseGameLayer::processCommands(float, bool, bool)`, VA `0x0098CAA0`, output `0x98caa0.c`.
- `GJGameState::processStateTriggers()`, VA `0x0095699C`, output `0x95699c.c`.
- `GJBaseGameLayer::updateCollisionBlocks()`, VA `0x00960E4C`, output `0x960e4c.c`.

## Confirmed frame/substep planning
In the active simulation branch, `update` obtains a modified delta, reads the base frame interval at `this+0x330`, and derives a substep count from the modified delta multiplied by binary constant `DAT_0099e930`, divided by `min(baseInterval, 1.0)`, then multiplied by 4. The float is truncated to an integer and clamped to at least one. The function then distributes the frame delta, normalized delta, and scaled movement delta across that count. A button-sensitive branch halves the per-step deltas when `shouldUseSubstepForButton` returns true.

The numeric value of `DAT_0099e930` and the semantic names for several state flags/offsets are not asserted here; they must be extracted/mapped before claiming exact parity. The planner must accept these as explicit inputs.

## Observed per-step ordering
The decompiled `update` body establishes this broad order within its simulation loop:
1. Clear per-step event accumulators and advance internal time values.
2. On the designated first substep, clear movement/action trees and update spawn-trigger scheduling.
3. Apply time modifiers and call the game-layer virtual update hook.
4. Process queued commands; reset touched-ring and collision-log state for each active player.
5. Call effect-manager pre-collision preparation.
6. Capture player movement deltas/velocities and prepare move actions.
7. Run `processMoveActionsStep`, then effect-manager post-move actions.
8. Call the game-layer post-move virtual hook.
9. In dual-player mode, first copy the two 8-byte control-state fields at player offsets `+0x9A8` and `+0x9B0` from player 1 to player 2. Then run `PlayerObject::updateInternalActions` for all active players; only after that run each player's virtual `update`, `checkCollisions`, and `updateSpecial` in player order. This is not an interleaved per-player internal-actions/update sequence.
10. In the player-simulation branch, update spawn objects only on the half-tick; update rotations, saved positions, and portal bounds each time. Update collision blocks on the half-tick before the player-simulation branch decision.
11. Run effect-manager post-collision work, player-repulsion checks, state-object processing, and `GJGameState::processStateTriggers` when either the half-tick is active or raw layer byte `+0x32AA` selects the alternate branch.
12. Update tween actions, camera, game-layer virtual hooks, checkpoint tests, and other presentation/state hooks.

This is a call-order map, not a replacement implementation. Some branches are gated by raw flags at offsets such as `0x32aa`, `0x32b8`, `0x3250`, and `0x412`; their meanings remain unresolved.

## Independently recovered move-action order
`processMoveActionsStep` first scans queued move commands and marks valid effect-manager command nodes as active. It then calls, in order:
1. `processDynamicObjectActions(1, delta)`
2. `processTransformActions(finalStep)`
3. `processRotationActions()`
4. `processDynamicObjectActions(0, delta)`
5. `processMoveActions()`
6. `processPlayerFollowActions(delta)`
7. `processAdvancedFollowActions(delta)`
8. `processFollowActions()`
9. `processAreaActions(delta, finalStep)`
10. In editor mode (raw byte `+0x310C`), quick-update changed object positions when the changed-object count at `+0xF2C` is positive.

This order can be ported as a typed callback coordinator without inventing the internal transform/follow algorithms.

## Commands and state-trigger queue
`processCommands` updates command/replay counters, processes queued buttons, records command timing deltas, and updates replay state. Its branches depend on delta, substep/button flags, and raw game-layer state; counter offsets are not yet named.
`GJGameState::processStateTriggers` walks an ordered trigger list and removes entries from the ordered-list head while the current state index is strictly greater than the stored trigger index (stored index < current index). This establishes queue cleanup ordering, but not the full trigger execution/creation semantics.

## Porting constraints
- Keep `updateMove` (`0x0072B290`) and `updateJump` (`0x00734C40`) as separate instruction-level blockers; do not invent their formulas.
- Do not collapse the update loop into one player update call: preserve substeps, button-sensitive half-steps, pre/post collision effect hooks, both-player ordering, collision checks, spawn updates, state triggers, and checkpoint/camera hooks.
- Treat this document as reverse-engineering evidence. No bit-exact parity, Axmol integration, Android build, or device validation is claimed.

## Typed substep planner

`GameLayerSubstepPlanner` now represents the recovered count formula as a typed, engine-independent utility. It accepts the modified delta, base interval, unresolved binary scale constant, and the three already-normalized total deltas as explicit inputs. It truncates the count, clamps it to at least one, uses `min(baseInterval, 1.0)`, and divides the supplied deltas across the count. The button-sensitive option halves each resulting per-step delta. Invalid/non-finite inputs and unsafe count conversion are rejected. Because the numeric binary constant and exact upstream delta normalization are still unknown, callers must supply them; this planner does not claim bit-exact frame timing.

## State-trigger queue cleanup port

The full decompilation of `GJGameState::processStateTriggers()` at `0x0095699C` shows a strict comparison: it advances while `currentStateIndex <= entry.triggerIndex`, and removes the first entry only when `currentStateIndex > entry.triggerIndex`. It repeats from the head, decrementing the queue count per removed node. `StateTriggerQueue::removeExpired` ports this ordered-prefix cleanup and deliberately retains entries equal to the current index. This recovers queue cleanup only; trigger execution and insertion remain outside this routine's evidence.

## Frame-step coordinator correction (run 48)

The original `GJBaseGameLayer::update(float)` body at Ghidra `0x0099D808` confirms the exact dual-player ordering: call `updateInternalActions` for player 1, then player 2 if active; then call player 1's virtual `update`, collision check, and `updateSpecial`; then do the same for player 2. The previous typed coordinator interleaved player 2's internal-actions call after player 1's full update/collision block. `GameLayerFrameStep` now uses two loops to match the original order.

The same body shows that `updateSpawnObjects` and `updateCollisionBlocks` are half-tick gated. Post-collision effects, repulsion, state objects, and state triggers execute when the half-tick is set **or** raw byte `+0x32AA` selects the alternate path. The typed options now expose `halfTick` and `suppressPlayerSimulationBranch` rather than guessing a semantic name for `+0x32AA`. Regression tests cover the two-player order, no-half-tick path, and the suppressed-player-simulation path.

The typed `GameLayerFrameStep` now exposes `synchronizeSecondaryPlayerControlState` and invokes it unconditionally in the player-simulation branch, before the all-player internal-actions pass. The copy occurs even when only one player is active; only the secondary player's update/collision pass is conditional. The host adapter owns the exact field copy; the coordinator preserves its call location.

## Collision gate and player position snapshot (Ghidra run 48)

Within the player-simulation branch, `checkCollisions` is not unconditional. For each player it is called only when global byte `+0x8AF` is clear **or** that player's byte `+0xA02` is clear. `PlayerObject::updateSpecial` still runs after the conditional collision check. The coordinator now exposes `shouldCheckPlayerCollisions(player)` so the adapter can apply this exact raw gate. Before `updateSavePositionObjects`, the original obtains each active player's current position through vtable slot `+0xC0` and stores it at player offset `+0x13A`; the coordinator now exposes a separate `capturePlayerPositions` callback immediately before the save-position callback.
