# Native 2.2081 collision orchestration: checkCollisions

Source: pinned Geometry Dash 2.2081 ARM64 ELF, symbol
`GJBaseGameLayer::checkCollisions(PlayerObject*, bool, bool)`
(`_ZN15GJBaseGameLayer15checkCollisionsEP12PlayerObjectfb`, ELF VA `0x00894970`, size `0x0f74`).

This document records control-flow and direct-call evidence from the symbol-bounded disassembly. It is not a reconstructed C++ implementation and does not authorize replacing the routine with a generic collision loop.

## Confirmed orchestration landmarks

- `0x8949cc`: calls `PlayerObject::preCollision()`.
- The routine branches on its two boolean inputs and player state; it is not one unconditional pass.
- `0x894adc`: queries `PlayerObject::isFlying()`.
- `0x894b3c` and `0x894b48`: obtains the maximum and minimum portal Y bounds from `GJBaseGameLayer`.
- `0x894b9c`: may call `destroyFromHitHead()`.
- `0x894bc0`, `0x894c18`, `0x894c2c`, and `0x894c64`: reads vertical velocity, applies `pushDown()`, updates collision direction through `updateCollide()`, and may set vertical velocity.
- `0x894e58`: first call to `collisionCheckObjects(...)`.
- The first candidate vector is passed through the C++ introsort/insertion-sort helpers at `0x894f1c`, `0x894f44`, and `0x894f70`; sorting is therefore part of the observed native sequence, not an optional optimization to silently remove.
- `0x895024` onwards: additional branches query flying/safe-flip state and may call `hitGround()` and `updateCollide()`.
- `0x8951ec`: insertion-sort helper is called on another candidate sequence.
- `0x895214`: second call to `collisionCheckObjects(...)`.
- `0x8952a4` / `0x8952b4`: queries group-disabled state and object rectangle.
- `0x8952d8`: calls `PlayerObject::testForMoving(float, GameObject*)`.
- `0x895334`: calls `PlayerObject::collidedWithObject(float, GameObject*)`.
- `0x895468`: calls `GJBaseGameLayer::playerCircleCollision(...)`.
- `0x8954ec` and `0x895500`: calls `OBB2D::overlaps1Way` in both directions.
- `0x895560`: calls `PlayerObject::postCollision(...)`.
- Later branches include `removePlacedCheckpoint()`, `destroyFromHitHead()`, `isSafeHeadTest()`, `getYVelocity()`, `pushDown()`, `updateCollide()`, `canStickToGround()`, and `hitGround()`.

## Integration constraints

1. Preserve the two distinct `collisionCheckObjects` calls and their separate control-flow contexts. Do not merge them into one generic candidate pass.
2. Preserve native candidate ordering and the observed sorting stage until comparator inputs, stability requirements, and both vector lifetimes are fully recovered.
3. Keep rectangle overlap, circle collision, and the two directional OBB separating-axis checks as distinct branches. Do not substitute AABB-only overlap.
4. Keep player callbacks (`preCollision`, `postCollision`, `testForMoving`, `collidedWithObject`, `hitGround`, `updateCollide`, `canStickToGround`) in native order; they can mutate player/object state.
5. Portal bounds, flying/safe-flip/head tests, and the two boolean parameters affect branch selection. A simplified always-on pass is not equivalent.
6. Raw object offsets and discriminator bytes remain opaque until cross-referenced against constructors, accessors, and other call sites. This document intentionally assigns no semantic field names to them.

## What this evidence does not establish

- It does not recover all branch predicates or prove every call is reached for every player mode.
- It does not provide a safe drop-in C++ replacement.
- It does not prove that the current Axmol scene has the original gameplay manager, object activation, or full collision phase installed.
- The current runtime still must not mark its gameplay update as active until all required phase callbacks are connected and verified.
