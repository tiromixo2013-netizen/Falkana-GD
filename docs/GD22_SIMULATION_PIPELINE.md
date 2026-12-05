# GD 2.2 Simulation Phase Pipeline

## Step-plan integration

`Core/Gd22SimulationPipeline.*` now consumes a `Gd22StepPlan` and invokes the complete 15-phase sequence once per planned physics substep. Every callback receives an immutable phase context containing the phase and its index, zero-based substep index, total substep count, and all three timing domains from the plan: `physicsDelta`, `physicsSecond`, and `warpedPhysicsDelta`.

The dispatcher rejects invalid plans (non-positive step count or non-finite/negative timing values). Empty callbacks remain optional and are skipped without disturbing phase order.

## Phase sequence

1. Spawn triggers
2. Time modifications
3. Commands and collision reset
4. Effects before collision
5. Velocity sampling and effect timers
6. Damage and collision blocks
7. Player internal actions and player update
8. Collision checks and special updates
9. Spawn objects and rotations
10. End checks and save positions
11. Effects after collision
12. Repell and state objects
13. State triggers and tweens
14. Camera
15. Snapshots

## Important limitations

This is still a dispatcher scaffold, not the actual Geometry Dash update implementation. It does not implement phase bodies, own gameplay state, or connect to Axmol. The plan is fixed for the whole dispatch call: a timewarp change made by a callback is not recalculated mid-frame. GDP's decompiled update has special handling when timewarp changes during processing, so that behavior remains an explicit integration task rather than being approximated here.

The unit test validates per-substep phase ordering, timing-domain propagation, skipped callbacks, and invalid-plan rejection. It does not establish RobTop physics parity, successful Android builds, or a playable game.


## Production completeness gate (new)

The pipeline now exposes `hasAllCallbacks()` and `runComplete()`. Production gameplay must use `runComplete()`; it throws before advancing any phase if one of the 15 callbacks is missing. The permissive `run()` remains available for isolated phase-order tests only. This does not create missing RobTop phase bodies: it makes incomplete integration explicit and prevents a partially wired dispatcher from being treated as a complete replacement.

Production callers must also use `runCompleteAdaptive()` for frames that can change timewarp mid-step; it applies the same all-15-phases gate before any simulation callback runs.
