# Collision and ground-contact reconstruction — batch 03

Date: 2026-12-26  
Target: Geometry Dash 2.2081 Android64, `libcocos2dcpp.so`  
Ghidra import base: `0x00100000`; ELF VA = Ghidra VA - `0x00100000`.

## Scope: one connected collision pipeline

This batch groups the per-side contact writers, frame collision reset, ground-contact response, object collision resolver, candidate filtering, and top-level collision coordinator.

| Routine | Ghidra VA | ELF VA | Body bytes | Decompile |
|---|---:|---:|---:|---|
| `updateCollideBottom` | `0x0072332C` | `0x0062332C` | 96 | success |
| `updateCollideTop` | `0x0072338C` | `0x0062338C` | 96 | success |
| `updateCollideLeft` | `0x007233EC` | `0x006233EC` | 104 | success |
| `updateCollideRight` | `0x00723454` | `0x00623454` | 104 | success |
| `updateCollide` | `0x00724310` | `0x00624310` | 364 | success |
| `preCollision` | `0x00733130` | `0x00633130` | 320 | success |
| `hitGround` | `0x0072CFD0` | `0x0062CFD0` | 1,620 | success |
| `collidedWithObjectInternal` | `0x0072EA78` | `0x0062EA78` | 6,728 | success |
| `collisionCheckObjects` | `0x0098B734` | `0x0088B734` | 4,104 | success |
| `checkCollisions` | `0x00994970` | `0x00894970` | 3,956 | success |
| `postCollision` | `0x007389B0` | `0x006389B0` | 5,716 | success |

## 1. Contact accumulator layout and exact rules

The four contact coordinates are separate double fields:

| Direction | PlayerObject offset | Rule |
|---|---:|---|
| Top | `+0x930` | first value wins initially; normal gravity keeps the minimum; flipped gravity keeps the maximum |
| Bottom | `+0x938` | first value wins initially; normal gravity keeps the maximum; flipped gravity keeps the minimum |
| Left | `+0x940` | first value wins initially; subsequent values keep the maximum |
| Right | `+0x948` | first value wins initially; subsequent values keep the minimum |

The per-side functions read the collision key from `GameObject +0x384`. When it is nonzero they call `PlayerObject::storeCollision` with direction 0=top, 1=bottom, 2=left, 3=right.

For left/right contacts, the object pointer is retained at `PlayerObject +0x5F8` (left) or `+0x600` (right), and the opposite pointer is cleared. This is distinct from the collision dictionary key.

`updateCollide(direction, object)` obtains the player's current collision rectangle through virtual slot `+0x520`, uses half-width/half-height, obtains position through virtual slot `+0xC0`, and calls the relevant side writer. Top and bottom coordinates multiply the half-height by `flipMod()`; left/right use the unflipped X half-width.

## 2. preCollision is a real frame reset, not just contact clearing

At the start of collision processing, `preCollision`:
- copies `+0x9E4` to `+0xB08`;
- clears `+0x820`;
- copies `+0x988` to `+0x989`, then clears `+0x988`;
- zeros all four double contact accumulators `+0x930`, `+0x938`, `+0x940`, `+0x948`;
- conditionally resets `+0xB0C` and copies `+0xA70` to `+0xB10`;
- updates `+0x659` / `+0x660` state;
- deletes the linked nodes rooted at `+0x6D8`, clears the collision pointer array at `+0x6C8` for `+0x6D0` entries, and resets `+0x6E0` and `+0x6D8`;
- if a remembered object pointer exists at `+0x660`, reads that object's `+0x384) key and updates the frame collision state.

This means the original collision step owns transient per-frame lists and contact state. The port must preserve reset ordering before any candidate collection or response.

## 3. hitGround: verified gameplay state plus side effects

`PlayerObject::hitGround(GameObject*, bool)` begins by:
1. Reading a **signed 16-bit** event/material ID from `GameObject +0x3E6` (or zero for a null object), sign-extending it into `PlayerObject +0x9C4`.
2. Clearing `+0xAF8`.
3. Reading the pre-reset vertical velocity from `+0x978) and obtaining `flipMod()`.
4. If the game-layer pointer `+0xC18` exists and flag `+0x994` is false, checking `playerIsFalling` thresholds in this exact order: -14, -8, -4, -1. It emits event IDs 5, 4, 3, then 2 or 1 (the last depends on `+0x9E4`).
5. If `+0xC34` is nonzero, compares it with the current position's Y coordinate and emits one of events `0x41`–`0x44` according to binary thresholds, then clears `+0xC34`.
6. Calls `setYVelocity(0.0, type)` and clears `+0xAE9`.

Additional state and presentation work:
- A landing-particle branch depends on `param_2`, `+0x9E4`, `levelFlipping()`, `+0x70B`, particle state `+0x8D8), particle nodes `+0x8E0/+0x8E8), and scale `+0x9C8). It configures particle speed/position and resets the selected system.
- If `+0x588` is false, it calls `placeStreakPoint()` and sets `+0x588`.
- When `+0x9E4` and `+0x9BC` allow it, mode-specific landing animation is selected using `+0x995` and `+0x996`.
- It sets `+0x9E4=1`, `+0xA01=!param_2`.
- If the saved velocity times `flipMod()` is <= 5, it sets `+0x999=1` and copies `+0xA70` to `+0x9E8`.
- It sets `+0x7C8=1` and `+0xAAC=2`.
- It runs a complex rotation/action cleanup path involving `+0x993`, `+0x708), `+0x989`, `+0x658), `+0x709), `+0x988), and flying-mode checks.
- It copies the current position to `+0xA04`, may deactivate streak and set `+0x951`, then clears `+0x7C3`.

### Important field distinction fixed in the current branch

The collision dictionary key used by `updateCollide*` is `GameObject +0x384` (32-bit). The event/material ID used by `hitGround` is `GameObject +0x3E6` (signed 16-bit). They are **not interchangeable**.

The C++ candidate model now carries both:
- `CollisionCandidate::body.id` for the `+0x384` collision key;
- `CollisionCandidate::groundEventId` for the signed `+0x3E6` landing-event material.

`GroundContactSystem` now dispatches the latter and stores it as a signed 32-bit value. Its regression test uses deliberately different values (collision key 1, ground event ID 42) and also tests negative sign extension.

## 4. collisionCheckObjects and checkCollisions ordering

`GJBaseGameLayer::collisionCheckObjects` iterates its supplied vector in forward order. It:
- skips object type 7 and objects whose flags at `+0x28A` or `+0x3BA` are set;
- defers types 0 and `0x15` into another list;
- applies object eligibility and collision-rectangle selection;
- for type `0x19`, calls the object's special rectangle virtual with 2.0/2.0 parameters; other types use the ordinary rectangle;
- performs AABB and, when enabled, OBB checks;
- calls `canTouchObject` before entering the type-specific activation/collision switch;
- includes separate trigger, collectible, slope, portal, and destroy-object branches.

`GJBaseGameLayer::checkCollisions`:
- saves/clears per-frame collision state and calls `PlayerObject::preCollision`;
- computes player-size adjustment from `+0x9C8) and `+0xA80);
- walks grouped collision lists, including sorted object arrays, and invokes `collisionCheckObjects` for each relevant batch;
- then walks the immediate special-candidate list from the end (index `count - 1 - i`), checking group-disabled state and current player bounds before `collidedWithObject`;
- refreshes player bounds after each response because collision handling may reposition the player;
- handles additional world-boundary, gravity/spider safe-flip, platformer, checkpoint, and special-contact paths;
- finishes with `PlayerObject::postCollision(dt, betweenSteps)`.

Do not conflate the forward traversal inside `collisionCheckObjects` with the reverse traversal of the later immediate-candidate list in `checkCollisions`. They are different phases.

## 5. Current C++ implementation boundary

Already represented in the branch:
- directional contact extrema and collision-key handling;
- player bounds / candidate broadphase and deferred types;
- a partial swept AABB resolver for ordinary vertical and platformer-side contacts;
- a partial ground-contact state/event adapter;
- the distinct signed `+0x3E6` ground-event ID correction.

Still missing before gameplay parity:
- complete `hitGround` event gating, moving-platform delta events, particle/streak/animation/rotation effects;
- complete `preCollision` transient list lifecycle and remembered-object handling;
- full `collidedWithObjectInternal` support-list/slope, moving-object, orientation, head-hit, hazard, safe-flip, spider-flip, and platformer branches;
- complete `collisionCheckObjects` object-type switch and special-object activation/defer behavior;
- complete `checkCollisions` grouped candidate generation, per-bucket sorting/masks, boundary checks, and post-collision orchestration;
- complete `postCollision` cleanup and between-step behavior.

The current resolver uses an explicitly limited AABB model and must not be described as a full Geometry Dash collision port.

## Next large batch

Recover `hitGround` into a typed state-transition plus side-effect command model, then map the per-frame reset and collision-list fields from `preCollision`. After those are stable, port the object collision path in layers: moving-object motion → slope support probe → vertical contact → platformer side contact → hazard/safe-flip handling. Keep Axmol-specific sprite/particle actions behind adapter callbacks.
