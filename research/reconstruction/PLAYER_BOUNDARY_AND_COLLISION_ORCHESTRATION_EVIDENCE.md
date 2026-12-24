# Player Boundary and Collision Orchestration Evidence

Source: original APK Ghidra decompilation, `GJBaseGameLayer::checkCollisions(PlayerObject*, float, bool)`, virtual address `0x00994970`.

This note records behavior visible in the decompiled function. It is evidence for a typed port, not a claim that the original function has already been reproduced in C++.

## Confirmed call/order structure

1. Reads and clears a per-player collision/result flag, then calls `PlayerObject::preCollision()`.
2. Derives vertical boundary offsets from player height and a scale-related field. The lower boundary calculation includes a fixed constant and a correction based on the player's scale.
3. Selects boundary behavior based on game-layer flags and player state, including flying/mode-related checks.
4. Performs lower-world-boundary handling before scanning object buckets. In the ordinary branch it clamps player Y to the computed boundary, calls `hitGround(nullptr, false)`, and updates directional collision state. A separate safe-flip branch uses `hitGround(nullptr, true)` and a different collision direction.
5. Checks the upper portal/world boundary and handles head contact separately. The response can push the player down, call `hitGround`, update collision direction, and conditionally preserve/restore vertical velocity. Safe-head and stick-to-ground checks affect the response.
6. Computes a spatial bucket range from player position and velocity, then iterates selected bucket lists. Before the scan it clears two per-frame candidate counts. Each bucket delegates object processing to `collisionCheckObjects(...)`.
7. Processes the first candidate list in reverse order. It skips group-disabled objects, checks object rectangles against the current player rectangle, calls `collidedWithObject(...)`, and refreshes the player rectangle after each response because collision resolution may move the player.
8. Removes a placed checkpoint when required.
9. Processes a second/deferred candidate list. Rectangular candidates use AABB overlap; candidates with a positive special radius use `playerCircleCollision`. Selected candidates additionally require two-way OBB overlap tests. A confirmed candidate invokes the layer collision callback unless the caller requested query-only behavior.
10. Calls `PlayerObject::postCollision(...)` on the normal completion path.

## Port implications

- Keep world-floor/ceiling resolution separate from ordinary object collision candidates. They are direct player-boundary responses, not merely AABB candidates.
- Preserve the order: pre-collision state → boundary checks/responses → spatial bucket collection → immediate object responses → deferred/special candidates → post-collision.
- Refresh the player's bounds after every immediate object response; using one stale rectangle for the whole list would diverge from the source.
- Preserve query-only mode for the final candidate callback path.
- Keep circle and OBB checks as distinct narrow-phase paths; a generic AABB-only replacement is insufficient.
- The two spatial bucket dimensions and the constants/fields used to derive them still require a named field map before implementing the exact bucket selector.
- Raw offsets and Ghidra's inferred local variable names are not stable C++ interfaces. They must be mapped to named state fields before a production port.

## Current confidence / limits

The orchestration and branch ordering above are directly visible in the decompilation. Exact numeric constants, several player flags, layer fields, and the full meaning of the candidate arrays are not yet mapped to named types. The existing C++ collision pipeline is a useful independent seam, but it is not yet a behavior-equivalent implementation of this whole function.
