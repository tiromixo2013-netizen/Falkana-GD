# GD 2.2 Simulation Phase Pipeline

## Added scaffold

`Core/Gd22SimulationPipeline.*` now defines the explicit simulation phase order recorded in the GDP 2.2 source audit. Each phase has an optional callback, and the dispatcher invokes populated callbacks in order. The core CMake target includes the dispatcher, and `Core/tests/gd22_pipeline_tests.cpp` checks full ordering and skipped callbacks.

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

## Important limitation

This is an ordering scaffold only. It does not implement the phase bodies, own the player/effect state, perform collision resolution, or connect to Axmol. The next integration step is to pass the correct per-phase delta domain from `Gd22StepPlan`, then replace callbacks with real gameplay systems while preserving this order. A passing unit test would prove callback order only, not Geometry Dash physics parity or a playable game.
