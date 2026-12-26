# collidedWithObjectInternal — vertical contact decision evidence (batch 07)

Date: 2026-12-26  
Function: `PlayerObject::collidedWithObjectInternal(float, GameObject*, CCRect, bool)`  
Ghidra VA: `0x0072EA78`; ELF VA: `0x0062EA78`.

This batch maps the major vertical-contact decisions and side-effect order from the ARM64 decompilation. It intentionally does not invent semantic names for unresolved byte offsets.

## 1. Geometry and mode gates

After the support-list pass, the function:
- classifies special object type by virtual slot `+0x6F8 == 0x15`;
- builds a vertically trimmed rectangle using `local_a4 * 0.5`;
- evaluates `isInNormalMode()`;
- derives orientation/contact booleans using `+0x997`, `+0x993`, `+0xB40`, `+0x988`, `+0x989`, `+0x990`, `+0x994`, `+0x966`, `+0x992`, and support flags `bVar4/bVar5/bVar6`;
- may reject the ordinary rectangle path when the caller's `param_5` is false and the trimmed rectangle does not intersect the input rectangle.

The same geometric candidate can take different branches based on normal mode, flying, platformer, gravity/orientation and support-list state. A single "crossed floor plane" condition is not equivalent.

## 2. Vertical velocity and relative motion

- The moving-object velocity calculated in the function's prefix is retained in `+0x618`.
- In platformer-specific later handling, object delta is recalculated from last/current object position, scale-position delta, player axis selected by `+0x99B`, and `dt`.
- The later branches compare relative movement against the player and use `+0x978` as a velocity bound.
- Several branches set velocity to the calculated moving-object value and then clamp it against `+0x978`; other branches add or subtract 1.0 before clamping.
- Do not merge these into a single generic velocity clamp: the sign, gravity direction, contact face and mode gates differ.

## 3. Landing / ground-contact side-effect order

One major ground path (labels around `LAB_0072f5e8`) executes:
1. optional `gameEventTriggered(this, 6, 0)` when the branch gate, gravity sign and `+0xC18` conditions hold;
2. position correction through vtable slot `+0xB8`;
3. optional `checkSnapJumpToObject`;
4. either `setYVelocity(0)` plus top-contact bookkeeping, or `hitGroundNoJump` / `hitGround`;
5. `updateCollideTop` or `updateCollideBottom` according to mode/orientation;
6. on the landing branch, `updateLastGroundObject(this, param_2)` and save relative velocity to `+0x618`;
7. optional platformer `exitPlatformerAnimateJump`;
8. optional cleanup of `+0x95D` under the `+0xB44` / `+0x7C0` gate;
9. flying-specific velocity restoration may follow; `didHitHead` is invoked in selected no-jump/head branches.

A separate inverted-orientation path around `LAB_0072f49c` performs position correction, then `hitGround` or `hitGroundNoJump`, bottom collision update, last-ground update and a `+0x978` velocity clamp. In its head-contact variant it calls `updateCollideTop`, sets velocity, calls `didHitHead`, then may destroy the special object.

## 4. Head-hit and special object destruction

- `hitGroundNoJump` is used in selected head-contact/no-jump branches; it is not interchangeable with `hitGround`.
- `didHitHead` occurs after velocity adjustment in those branches.
- When the relevant `bVar7` gate is true, set `+0x966 = true`, then destroy the object. If `+0xC18` is null, call `GameObject::destroyObject`; otherwise call `GJBaseGameLayer::destroyObject`.
- Other type-`0x15` destruction appears in the later hazard/safe-flip region. Keep these destruction sites distinct and preserve their ordering.

## 5. Platformer horizontal collision (later block)

When platformer mode is active, the function:
- derives whether the object matches the stored references at `+0x5F8` and `+0x600`;
- builds a vertically trimmed rectangle;
- checks intersection and vertical-range conditions;
- chooses left or right using player X relative to the object and the stored-object gates;
- calls `updateCollideLeft` or `updateCollideRight`;
- corrects player position through vtable slot `+0xB8`;
- clears `+0xAC8` only for the corresponding velocity sign and byte predicates;
- stops dashing and clears `+0x95D` when `+0x9BC` is set and the dash-object guard allows it;
- clears `+0xB0C` when `+0xB29` (left) or `+0xB2A` (right) is set.

## 6. Safe flip, spider flip, and hazard ordering

After platformer handling, a further rectangle test gates the following ordered checks:
1. Safe gravity flip: `bVar30` and `isSafeFlip(...)`; position is corrected to the opposite face, `hitGround(..., true)` is called, `+0x9E4` is cleared, then the function exits this collision path.
2. Safe spider flip: when `+0x996` is set, compare the relevant X edge and call `isSafeSpiderFlip(...)`; success exits the path.
3. Special type-`0x15` object destruction through GameObject or GJBaseGameLayer depending on `+0xC18`.
4. If `+0x7C5` is false, invoke the GameManager collision/death callback through the object at shared-state offset `+0x1D8` (virtual slot `+0x500`) and exit.
5. Otherwise, if `+0xC3C` is false, set `+0x95C` and exit.

This ordering means safe flips and special-object handling must precede the generic death callback.

## 7. Implementation boundary

The current `PlayerObjectCollisionResolver::resolve` remains a generic experimental AABB prototype, not a source-equivalent implementation of this routine. Do not connect it to live GD player logic as a replacement yet. Production integration should wait until:
- support traversal retains `bVar4/bVar5/bVar6`;
- the normal/flying/platformer decision gates are ported in source order;
- landing, head-hit, horizontal and safe-flip paths have separate typed callbacks;
- regression tests cover the branch matrix and callback order.
