# Geometry Dash 2.2081 ARM64 native physics audit

## Scope and provenance

This is a symbol/disassembly inventory of the original APK-extracted ARM64 `libcocos2dcpp.so`, not a replacement physics implementation. The original library remains the canonical gameplay implementation and must remain byte-for-byte unchanged in the integration build.

- Package: `com.robtopx.geometryjump`
- Version: Geometry Dash 2.2081 / versionCode 41
- Original APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`
- Native ELF BuildID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- ABI: `arm64-v8a`

The CI research artifact `geometry-dash-2.2081-native-physics-research` contains ELF symbols, relocations, exact-address disassembly, string references, a Ghidra candidate decompilation, and the extracted `OBB2D::overlaps1Way` disassembly.

## Verified native function inventory

Addresses below are ELF virtual addresses from the APK-extracted original library. Sizes are exact symbol sizes from its dynamic symbol table.

| Function | ELF VA | Size | Role indicated by symbol |
|---|---:|---:|---|
| `GJBaseGameLayer::update(float)` | `0x89d808` | `0x1128` | Main gameplay-layer update |
| `GJBaseGameLayer::collisionCheckObjects(...)` | `0x88b734` | `0x1024` | Player/object collision pass |
| `GJBaseGameLayer::updatePlayerCollisionBlocks()` | `0x860d40` | `0x10c` | Collision-block update |
| `GJBaseGameLayer::updateObjectSection(GameObject*)` | `0x8614c8` | `0x134` | Object-section update |
| `PlayerObject::update(float)` | `0x63f4d8` | `0xcfc` | Player update |
| `PlayerObject::updateMove(float)` | `0x62b290` | `0x1588` | Player movement |
| `PlayerObject::updateJump(float)` | `0x634c40` | `0x10bc` | Jump update |
| `PlayerObject::flipGravity(bool,bool)` | `0x62e7d8` | `0x208` | Gravity mode transition |
| `PlayerObject::hitGround(GameObject*,bool)` | `0x62cfd0` | `0x680` | Ground-hit handling |
| `PlayerObject::collidedWithSlopeInternal(float,GameObject*,bool)` | `0x6374a8` | `0x10ec` | Slope collision handling |
| `PlayerObject::updateCollide(...)` | `0x624310` | `0x16c` | Directional collision response |
| `PlayerObject::collidedWithObject(float,GameObject*)` | `0x638880` | `0x84` | Object collision callback |
| `OBB2D::computeAxes()` | `0x58d340` | `0x10c` | Oriented-box axes |
| `OBB2D::orderCorners()` | `0x58d44c` | `0x224` | Oriented-box corner ordering |
| `OBB2D::init(CCPoint,float,float,float)` | `0x58d83c` | `0xa8` | Oriented-box initialization |
| `OBB2D::overlaps1Way(OBB2D*)` | `0x58da54` | `0x1fc` | One-direction separating-axis test |
| `OBB2D::overlaps(OBB2D*)` | `0x58dc50` | `0x44` | Full overlap test wrapper |

## Confirmed collision detail: OBB2D

The exact disassembly of `OBB2D::overlaps1Way` shows projections of the other box's corners onto the current box's two local axes, interval min/max comparisons, and rejection when projected intervals do not overlap. The wrapper `OBB2D::overlaps` is a separate symbol and should be inspected alongside this routine before implementing any compatibility layer.

This is consistent with a separating-axis oriented bounding-box test. It is not permission to replace it with an approximate AABB test, a different epsilon, reordered comparisons, or altered floating-point precision. Such changes can change edge-contact outcomes and gameplay.

## Decompilation limits

The Ghidra candidate file is a targeted set selected from physics/gameplay-related strings plus one-hop callers/callees. It is not a complete source reconstruction. The exact disassembly bundle includes these eight high-value routines: player update, movement, jump, gravity flip, ground hit, slope collision, game-layer update, and time-warp update.

Function names and symbol boundaries are verified from the ELF. Higher-level semantics, call order, state dependencies, and all collision edge cases still require control-flow/call-site review and differential tests against the unmodified game.

## Integration rules

1. Keep the APK-extracted `libcocos2dcpp.so` unchanged and record its SHA-256 in every integration package.
2. Do not transplant or rewrite reconstructed physics into Falkana. The original game library remains authoritative for player motion, collision, gravity, triggers, and update order.
3. Keep Falkana's rendering/compatibility work outside gameplay state and collision code.
4. Any future CPU scheduling or batching optimization must not change the order, timing, or floating-point behavior of gameplay updates.
5. Verify against the original game with repeatable levels covering ground contact, slopes, portals/gravity flips, jump modes, dual mode, and high-speed collision cases.

## Next audit gate

Before any runtime loader patch is accepted, inspect call sites and control flow in `GJBaseGameLayer::update`, `collisionCheckObjects`, `PlayerObject::updateMove`, and `PlayerObject::updateJump`; map calls to collision response and OBB2D tests; then establish a baseline trace/behavior comparison. This research alone does not prove ANGLE is connected to the retail Geometry Dash process.
