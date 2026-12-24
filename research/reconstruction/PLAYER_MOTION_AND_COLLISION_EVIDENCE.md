# Player motion and collision reconstruction evidence (GD 2.2081 ARM64)

## Scope and evidence
This note is derived from the preserved Ghidra output in `original-gameplay-core.decompiled.c` and the complete function index. It records only behavior visible in successful decompilations. It is not a claim that the original C++ class layout or an Axmol port is complete.

## Confirmed frame/update ordering
`GJBaseGameLayer::update(float)` at VA `0x0099D808` is the simulation coordinator. The recovered body shows:
- A modified delta path and a bounded substep calculation when the game layer is in active simulation.
- Per-step player state reset / previous-position capture.
- Calls into player update and collision processing, then subsequent gameplay/effect/camera work.
- A frame may be split into multiple simulation steps; the update path must not be replaced with a single unbounded delta.

`PlayerObject::update(float)` at VA `0x0073F4D8` is successfully decompiled (3,280-byte function body). Confirmed sequence:
1. Handles timed color interpolation and clamps two timing/speed-related doubles at offsets `0x978` and `0xAC8`.
2. If the early-exit flag at `0x998` is clear, captures the previous position into the player object at `this+0x4B8`, and clears a per-frame movement value at `this+0xA84`.
3. Computes a scaled delta `frameDelta * DAT_007401F8`; calls `updateJump(scaledDelta)`.
4. In the normal physics branch, derives vertical acceleration from mode flags and the scale field at `this+0x9C8`, applies it through `addToYVelocity`, and updates vertical velocity state.
5. In the moving branch, calls `updateMove(scaledDelta)`. This target routine is currently one of the failed Ghidra decompilations.
6. Computes horizontal displacement using `getCurrentXVelocity()`, delta, mode/dash modifiers and the stored horizontal adjustment at `this+0x9B0`; applies the resulting position delta through the virtual position setter.
7. Updates rotation/particle/streak presentation and calls `updateJumpVariables()` and `updateStateVariables()`.

Important distinction: this function is a successful original decompilation, but it contains Cocos virtual calls and raw offsets. Do not compile it directly as C++.

## Confirmed collision pipeline
- `GJBaseGameLayer::checkCollisions(PlayerObject*, float, bool)` at `0x00994970` (3,956 bytes) performs player-level contact checks. It calls `PlayerObject::preCollision`, calculates player half-height / scale adjustments, handles floor/ceiling boundaries and calls `hitGround` plus directional contact-state updates when appropriate.
- `GJBaseGameLayer::collisionCheckObjects(PlayerObject*, vector<GameObject*>*, int, float)` at `0x0098B734` (4,104 bytes) iterates candidate objects. It skips disabled/non-collidable categories, checks object/player bounds, handles special slope geometry, applies circle collision where required, and uses OBB overlap tests for selected rotated objects before invoking touch/activation logic.
- `PlayerObject::collidedWithObjectInternal(float, GameObject*, CCRect, bool)` at `0x0072EA78` (6,728 bytes) is successfully decompiled. It uses previous object position, current position, scale-position delta, player orientation/flip state and collision rectangles to classify and resolve contact.
- `PlayerObject::hitGround(GameObject*, bool)` at `0x0072CFD0` (1,620 bytes) resets vertical velocity, records the contacted object ID, updates landing/event state and controls landing presentation.

## High-priority unresolved functions
The index confirms these functions have known entries and body sizes but failed Ghidra decompilation:
| Function | VA | Body bytes | Why it matters |
|---|---:|---:|---|
| `PlayerObject::updateMove(float)` | `0x0072B290` | 5,224 | Horizontal motion / movement modes |
| `PlayerObject::updateJump(float)` | `0x00734C40` | 4,224 | Jump and vertical integration |
| `PlayerObject::flipGravity(bool,bool)` | `0x0072E7D8` | 520 | Gravity inversion |
| `PlayerObject::spiderTestJumpY(bool)` | `0x00735D68` | 2,756 | Spider-mode vertical test/jump |
| `PlayerObject::spiderTestJumpX(bool)` | `0x00736864` | 2,756 | Spider-mode horizontal test/jump |
| `PlayerObject::ringJump(RingObject*,bool)` | `0x0073BC08` | 2,924 | Ring-triggered impulse |
| `PlayerObject::toggle*Mode` | various | varies | Mode transitions |

There is also a successful `GJBaseGameLayer::flipGravity` at `0x00959B0C` (256 bytes); it is useful as the caller/context for the failed PlayerObject method, but is not a replacement for it.

## Porting constraints for Axmol
1. Preserve the original simulation substep policy and the order: player integration -> collision checks -> contact response -> trigger/effect processing.
2. Keep deterministic gameplay state independent from Axmol nodes, sprites, particles and actions. Represent position, velocity, gravity direction, mode flags, hitboxes and previous-frame state in typed C++ structures.
3. Port AABB and OBB geometry explicitly and test edge cases (slopes, rotated blocks, moving objects, dual players, upside-down gravity).
4. Reconstruct the failed movement/jump functions from the raw AArch64 instruction export and caller/callee evidence before assigning formulas or constants.
5. Treat all listed `this+` offsets as evidence to map, not as approved C++ members. Build a field map with width/type/use evidence before defining a stable class layout.

## Current status
- Original update and collision routines listed above: recovered as Ghidra C-like evidence.
- `updateMove`, `updateJump`, gravity/player-mode transitions and ring/spider routines: indexed but not yet reconstructed.
- Raw ARM64 export workflow: added; pending a completed run and artifact inspection.
- No claim is made here that the new Axmol gameplay implementation has been compiled or device-tested.
