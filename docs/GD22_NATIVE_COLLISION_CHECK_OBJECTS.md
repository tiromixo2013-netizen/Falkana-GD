# Geometry Dash 2.2081 native collision-check evidence

Source: verified ARM64 native library extracted from the user's original 2.2081 APK and analyzed with Ghidra.
Function: `GJBaseGameLayer::collisionCheckObjects`
ELF VA: `0x0088b734`
Ghidra VA: `0x0098b734`
The function was successfully normalized/decompiled by Ghidra. This note records only behavior visible in that decompilation; it is not a complete replacement implementation.

## Verified outer-loop sequence

1. Obtain the player's collision rectangle through the player vtable slot at `+0x520`; cache min/max X/Y.
2. Iterate the supplied object vector in its existing order.
3. Skip an object when its raw type field at object offset `+0x388` equals `7`, or either raw byte flag at `+0x28a` / `+0x3ba` is nonzero.
4. Raw types `0` and `0x15` are appended to a separate game-layer vector (the native code uses the storage around `this+0x3200`) and do not enter the ordinary per-object dispatch in this loop.
5. For other objects, call the object's virtual predicate at vtable offset `+0x5f8` with the player. A true result skips the remaining processing for that object.
6. Build the candidate rectangle. Raw type `0x19` takes a special rectangle path through vtable slot `+0x528` with two float arguments whose bit patterns are `0x40000000` (2.0f); other types use vtable slot `+0x520`.
7. If the raw float at object offset `+0x374` is non-positive, use inclusive rectangle overlap against the cached player rectangle. If it is positive, call `playerCircleCollision` instead.
8. For objects with raw byte flag `+0x2e8` set, and subject to the game-layer condition visible in the native branch, obtain both OBBs (vtable slot `+0x608`) and require `OBB2D::overlaps1Way(A,B)` and `OBB2D::overlaps1Way(B,A)`. A failed OBB test rejects the candidate.
9. Re-fetch the special slope rectangle for raw type `0x19` where the native branch does so, then call `canTouchObject`. Only candidates accepted by that predicate reach the type switch.
10. The switch dispatches into distinct native handlers: gravity portals, mode portals, bump/ring interactions, toggle triggers, item/coin pickup, dual-mode toggles, slope collision, teleport, spawn-trigger processing, and other object-specific paths. It is not a generic AABB response.

## Important raw fields

These are byte offsets in the native object layout, **not semantic field names**. Do not expose them as stable public fields or assume their meaning outside the exact function until cross-referenced.

| Raw offset | Native use in this function |
|---|---|
| `+0x388` | integer switch discriminator |
| `+0x28a`, `+0x3ba` | early byte-flag skip conditions |
| `+0x374` | selects rectangle path (<= 0) vs circle-collision path (> 0) |
| `+0x2e8` | gates OBB overlap validation |
| `+0x404` | read by several activation branches as a byte/flag |

## Porting constraints

- Preserve the incoming object order; this function processes the vector sequentially.
- Preserve the separate queueing behavior for raw types `0` and `0x15`.
- Do not replace the circle branch or two-way OBB test with a single generic AABB/SAT helper.
- Do not collapse the type switch into one generic trigger callback. Each case has different side effects and native calls.
- This evidence is suitable for implementing narrow, testable adapters and a native collision-dispatch manifest. It does **not** establish exact player physics, all object dimensions, or full runtime parity.
- The Ghidra candidate output is retained in the Actions artifact `geometry-dash-2.2081-native-physics-research` from workflow run `47540564567`; this document intentionally summarizes the verified function rather than copying the full decompilation.
