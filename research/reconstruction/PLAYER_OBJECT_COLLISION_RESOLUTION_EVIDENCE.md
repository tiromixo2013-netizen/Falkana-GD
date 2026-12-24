# Player Object Collision Resolution Evidence

Source: original Geometry Dash Android 2.2081 ARM64 Ghidra decompilation
Function: `PlayerObject::collidedWithObjectInternal(float, GameObject*, CCRect, bool)`
Virtual address: `0x0072EA78`
Source archive: `falkana-gd-apk-analysis-51650038739`, file `Ghidra-Decompilation/libcocos2dcpp/decompiled/0x72ea78.c`

This document records behavior visible in the decompilation. It is a reconstruction guide, not a claim that the current C++ port is behavior-equivalent.

## Confirmed input and setup behavior

- Receives frame delta, a possibly-null `GameObject*`, a collision rectangle, and a boolean controlling collision-query/response behavior.
- Reads player mode/state flags and normalizes the collision rectangle: a sentinel rectangle causes the player bounds to be fetched, and for a non-null object the object's bounds are fetched too.
- Selects a vertical tolerance from player state (5 or 10 units, increased to 15 when a counter is positive); applies gravity/flip direction. Flying mode has a separate 6-unit tolerance path.
- For a moving object and positive delta, reads its previous position, current position, and scale-position delta. It derives relative movement and a movement velocity estimate. A sufficiently large relative vertical speed is treated specially; one branch stores it as player Y velocity.
- Chooses player coordinate axis based on orientation flag `this[0x99B]`; the other branch uses the corresponding X coordinate. The function therefore cannot be safely ported as a single fixed-Y collision routine.

## Support/slope probing

- Iterates a player-owned linked collection rooted at `this+0x6D8`; filters candidates according to player mode and a tracked object pointer at `this+0x668`.
- Calls each candidate's collision-rectangle virtual method twice and checks intersection against current/previous rectangles.
- Uses `GameObject::slopeYPos` and `GameObject::slopeFloorTop`, with ±2-unit comparisons, to classify slope support/top relationships.
- The resulting flags influence later landing/head-contact decisions. This is a separate support-probe stage and should remain explicit in the C++ port.

## Vertical collision resolution

- Uses current and previous player positions, player bounds, gravity direction, orientation, object flags/type, and relative object motion to classify top/bottom contact.
- Distinguishes ordinary landing from no-jump landing using `hitGround` and `hitGroundNoJump`.
- Updates contact state through `updateCollideBottom` / `updateCollideTop`, updates the last ground object, and may restore/cap Y velocity using the stored velocity at `this+0x618` and a limit at `this+0x978`.
- Handles head contact with `didHitHead`, including a separate path that can destroy an object when a condition flag is set.
- Has special behavior for object type `0x15`, including destruction through the game layer when available.
- Includes snap-to-object handling (`checkSnapJumpToObject`), platformer jump exit animation, flying-mode velocity restoration, and event 6 in a specific collision branch.

## Horizontal/platformer collision resolution

- A distinct platformer branch estimates relative horizontal movement from object previous/current positions and scale-position delta.
- It tests adjusted player rectangles against object rectangles, then resolves left or right contact with `updateCollideLeft` / `updateCollideRight` and moves the player to the relevant edge.
- It conditionally clears horizontal velocity state at `this+0xAC8`, stops dashing, clears dash state, and resets side-specific counters.
- Horizontal resolution depends on remembered object pointers at `this+0x5F8` and `this+0x600`, and on several player flags.

## Hazard / special-object path

- A final player-bounds overlap path handles safe gravity flips, safe spider flips, special object type `0x15`, death/trigger dispatch, and a player state flag that suppresses or delays the normal death response.
- Safe-flip overlap can reposition the player and call `hitGround(..., true)`; safe-spider-flip has a separate edge condition.
- Destruction uses `GJBaseGameLayer::destroyObject` when the game layer pointer at `this+0xC18` exists, otherwise `GameObject::destroyObject`.

## Porting requirements and unresolved mappings

Do not translate the decompiler's `this[index]` expressions directly into C++ array indices. Ghidra's decompiler view mixes byte offsets, pointer-sized fields, booleans, floats and doubles. Build a typed state map first.

Recommended C++ decomposition:
1. `MovingObjectMotion`: previous/current position, scale-position delta, object velocity estimate.
2. `PlayerCollisionFrame`: current/previous bounds and position, gravity direction, orientation, mode, delta and collision-query flag.
3. `SlopeSupportProbe`: linked support candidates, slope height/top classification and tracked-object filtering.
4. `VerticalContactResolver`: landing, no-jump landing, head contact, velocity caps and contact callbacks.
5. `PlatformerSideResolver`: left/right contact, edge placement, dash and horizontal-velocity effects.
6. `SpecialCollisionResolver`: safe flips, spider flips, special object destruction and death/trigger decisions.

Before implementing behavior, resolve the raw offsets and virtual calls against class layouts, the function index, and adjacent functions. Keep rendering/animation/game-layer effects behind callbacks. Add tests for each branch using source-backed fixtures. Do not wire this function into the runtime until the typed behavior and tests are validated.

## Current project boundary

The existing C++ modules cover motion orchestration, candidate collection, contact state, modifiers, ground state and a basic world-boundary adapter. They do not yet implement this full object-contact resolver. The existing collision candidate pipeline is broad-phase/query infrastructure, not a replacement for this function.
