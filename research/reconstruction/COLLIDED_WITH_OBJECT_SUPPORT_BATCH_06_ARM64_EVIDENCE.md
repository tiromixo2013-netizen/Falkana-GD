# collidedWithObjectInternal — support and contact branch evidence (batch 06)

Date: 2026-12-26  
Function: `PlayerObject::collidedWithObjectInternal(float, GameObject*, CCRect, bool)`  
Ghidra VA: `0x0072EA78`; ELF VA: `0x0062EA78`.

This note records the next source-equivalent region from the ARM64 Ghidra decompilation. It is evidence for implementation; it is not a claim that the existing generic AABB resolver has full Geometry Dash parity.

## 1. Input rectangle and object selection

- Player rectangle is obtained through the PlayerObject vtable slot `+0x520`.
- When the supplied CCRect differs from the static default rectangle at `DAT_01342038`, the routine uses the supplied rectangle and sets the tracked collision object to null.
- Otherwise it obtains the player's rectangle through `+0x520`; if GameObject is non-null, it obtains the object's rectangle through the object's `+0x520` and keeps that object as `this_02`.
- The supplied rectangle is copied before collision tests. The later routine builds trimmed rectangles using the computed vertical tolerance.

## 2. Support/slope linked-list traversal (+0x6D8)

The support list is traversed only when the mode predicates allow it:
- If `+0x994` is true and signed `+0xB48 < 1`, the function skips support-list traversal and takes the direct branch.
- Otherwise, if `+0x988` is false, traversal is enabled only when `+0x989` is true or pointer `+0x6E0` is non-null.
- If `+0x988` is true, traversal is enabled.
- The list head is pointer `PlayerObject +0x6D8`; each node's GameObject is at `node[2]`; next node is `*node`.
- Candidate eligibility: traverse all candidates when the computed `bVar29` gate is true; otherwise only the object equal to `PlayerObject +0x668` is eligible.
- For an eligible candidate, call its virtual rectangle method at vtable slot `+0x528` and intersect against the copied input rectangle. If that succeeds, call the same virtual method again and intersect against the player's current rectangle.
- Only after both intersections pass, call `GameObject::slopeYPos(candidate, inputRect)` and `GameObject::slopeFloorTop(candidate)`.

## 3. Exact slope classification

Let:
- `Y` = slopeYPos result;
- `Ylo = inputRect.minY`;
- `Yhi = inputRect.maxY`;
- `F = slopeFloorTop()`;
- `T = (PlayerObject +0x668 == candidate)`.

The decompilation compares `Y-2` and `Y+2` against the rectangle edges. It updates three state values, not a simple boolean "support found":
- `bVar6`: at least one qualifying slope candidate was seen;
- `bVar4`: floor-top/support classification;
- `bVar5`: secondary overlap/tracked-slope classification.

Observed branch structure:
1. If `Y+2 < Yhi`:
   - If `Y-2 <= Ylo`, set `bVar6`; if `F` is true, set `bVar4` and, when `bVar5` was already true, finish traversal with both classification flags true.
   - If `Y-2 > Ylo`, set `bVar6`; when `bVar4` is already true, set `bVar5` and finish traversal.
2. If `Y+2 >= Yhi` and `F` is false:
   - If `Y-2 <= Ylo`, set `bVar5`; set `bVar6`; if candidate is tracked (`T`), continue through the shared floor-top branch.
   - Otherwise set `bVar6` and `bVar5`.
3. If `F` is true:
   - tracked candidate sets `bVar5`;
   - if `Ylo < Y-2`, set `bVar6` and take the branch that can combine with a prior `bVar4`;
   - otherwise set `bVar6` and `bVar4`.

These flags must remain separate in the port. The current `probeSlopeSupport` helper collapses them into a single result and is therefore only a probe, not a faithful replacement for this traversal.

## 4. Special object and mode setup after traversal

- Special-object classification is virtual slot `+0x6F8` returning `0x15`.
- A trimmed collision rectangle is constructed with `local_a4 * 0.5` vertical inset and height `local_3c - local_a4`.
- The main vertical-contact state machine then depends on `+0x997`, `+0x993`, `+0xB40`, `+0x988`, `+0x989`, `+0x990`, `+0x966`, `+0x992`, `+0x994`, `+0xB48`, and the moving-object values computed earlier. Do not infer friendly field names until the full state machine is mapped.

## 5. Confirmed side effects and ordering in the contact branch

The decompilation shows these operations in the vertical contact paths:
- A position setter through vtable slot `+0xB8` is called before selected ground/head callbacks.
- `checkSnapJumpToObject` may run before velocity reset.
- `setYVelocity`, `hitGroundNoJump` or `hitGround`, `updateCollideTop/Bottom`, `updateLastGroundObject`, and `didHitHead` occur in distinct branches; their order differs by branch.
- `+0x618` stores moving-object relative velocity and is subsequently used to restore/cap Y velocity.
- Some head-hit paths destroy type-`0x15` objects through GameObject or GJBaseGameLayer depending on whether `+0xC18` is null.
- Platformer horizontal collision is a separate later block. It uses `updateCollideLeft/Right`, position correction, `+0xAC8` sign-based reset, dash cancellation, and `+0xB29/+0xB2A` to clear `+0xB0C`.
- Safe gravity flip and safe spider flip are checked after ordinary contact handling; hazard/death callbacks follow those checks.

## 6. Porting rule for batch 07

Implement support traversal as an ordered state machine retaining the three independent flags and the two separate rectangle intersections. Keep vtable/engine calls behind typed callbacks. Do not route this through the current generic `probeSlopeSupport` result until the exact flags and branch order are preserved. Next map the vertical-contact decision table (including `+0x997` and `+0x993`) before writing its production implementation.
