# GD 2.2081 native update/collision call-site audit

This document records verified ARM64 call sites from the APK-extracted original `libcocos2dcpp.so`. It is a static call-site audit, not a reconstructed engine and not proof of runtime behavior on every frame.

## Canonical binary identity

- APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`
- ELF BuildID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- ABI: `arm64-v8a`
- Geometry Dash: `2.2081`

## Verified call sites

### PlayerObject::update

Symbol: `0x63f4d8`, size `0xcfc`.

Within this function the disassembly contains:
- `0x63fa78 -> PlayerObject::updateJump(float)` (`0x634c40`)
- `0x640018 -> PlayerObject::updateMove(float)` (`0x62b290`)

The call-site order inside this function is therefore **updateJump, then updateMove**. This does not establish where the Cocos scheduler invokes `PlayerObject::update` relative to every `GJBaseGameLayer::update` phase.

### GJBaseGameLayer::update

Symbol: `0x89d808`, size `0x1128`.

Direct call sites in the function establish this partial order along the relevant control-flow path:

1. `0x89de38 -> GJEffectManager::updateSpawnTriggers(float)`
2. `0x89de6c -> GJBaseGameLayer::processCommands(float,bool,bool)`
3. `0x89de9c -> GJEffectManager::preCollisionCheck()`
4. `0x89dff8 -> GJEffectManager::prepareMoveActions(float,bool)`
5. `0x89e008 -> GJBaseGameLayer::processMoveActionsStep(float,bool)`
6. `0x89e010 -> GJEffectManager::postMoveActions()`
7. `0x89e060 -> PlayerObject::updateInternalActions(float)`
8. `0x89e0a8 -> GJBaseGameLayer::checkCollisions(PlayerObject*,float,bool)`
9. `0x89e0c0 -> PlayerObject::updateSpecial(float)`
10. `0x89e124 -> PlayerObject::updateRotation(float)`
11. `0x89e220 -> GJBaseGameLayer::updateCollisionBlocks()`
12. `0x89e230 -> GJEffectManager::postCollisionCheck()`
13. `0x89e238 -> GJBaseGameLayer::checkRepellPlayer()`
14. `0x89e240 -> GJBaseGameLayer::processStateObjects()`
15. `0x89e248 -> GJGameState::processStateTriggers()`
16. `0x89e254 -> PlayerObject::updateCheckpointTest()`

A later control-flow region contains a second collision-related pass:
- `0x89e34c -> GJBaseGameLayer::updateTimeMod(float,bool,bool)`
- `0x89e35c -> PlayerObject::updateInternalActions(float)`
- `0x89e374 -> GJEffectManager::updateTimers(float,float)`
- `0x89e384 -> PlayerObject::updateRotation(float)`
- `0x89e390 -> GJBaseGameLayer::checkSpawnObjects()`
- `0x89e40c -> GJBaseGameLayer::checkCollisions(PlayerObject*,float,bool)`
- `0x89e424 -> PlayerObject::updateSpecial(float)`

The function contains branches, substep logic, and conditional paths. The numbered list is a call-site ordering aid, not a claim that every listed call executes unconditionally in every frame.

### GJBaseGameLayer::checkCollisions

Symbol: `0x894970`.

The exact disassembly has two direct call sites to `GJBaseGameLayer::collisionCheckObjects`:
- `0x894e58 -> 0x88b734`
- `0x895214 -> 0x88b734`

These are distinct control-flow sites within the collision routine. Their branch predicates and the object-vector construction must be reviewed before assigning semantic labels such as primary/secondary pass.

### Collision block maintenance

- `GJBaseGameLayer::updatePlayerCollisionBlocks()`: `0x860d40`, size `0x10c`.
- `GJBaseGameLayer::updateCollisionBlocks()`: call site `0x89e220`, target `0x860e4c`.
- The disassembly of `updateCollisionBlocks()` calls `updatePlayerCollisionBlocks()` at `0x860eb8`.
- `GJBaseGameLayer::updateObjectSection(GameObject*)`: `0x8614c8`, size `0x134`; keep this as a separate object-section routine until its callers and predicates are mapped.

### OBB2D overlap

- `OBB2D::overlaps1Way(OBB2D*)`: `0x58da54`, size `0x1fc`.
- `OBB2D::overlaps(OBB2D*)`: `0x58dc50`, size `0x44`.

The one-way routine performs floating-point projections and interval comparisons over box axes/corners. Its exact compare branches and precision conversions are gameplay-sensitive. Do not replace it with AABB-only testing, change epsilon/contact policy, reorder comparisons, or change floating-point precision.

## Safe conclusions

- Player update contains explicit jump-update then movement-update calls.
- The main game-layer update contains distinct movement-action, collision, collision-block, state-trigger, and later collision-related call sites.
- The collision dispatcher calls `collisionCheckObjects` at two separate sites.
- Collision-block maintenance calls the player collision-block update routine.

## Conclusions not yet justified

- A complete global frame order across Cocos scheduler callbacks, both PlayerObjects, and every game-layer branch.
- Exact meaning of the two `collisionCheckObjects` sites without predicate and vector provenance analysis.
- Exact per-frame invocation counts on a live level.
- Any safe opportunity to parallelize or reorder gameplay/physics calls.

## Integration constraints

1. Keep the APK-extracted `libcocos2dcpp.so` unchanged. Verify its BuildID and SHA-256 in every test package.
2. Preserve the original scheduler, delta/substep rules, call order, collision object vectors, and floating-point behavior.
3. Falkana/ANGLE work stays in the rendering and EGL/GLES compatibility boundary. Do not replace the original game engine, Cocos, player update, collision, or state-trigger logic.
4. Rendering optimizations may consume immutable snapshots only where proven safe; they must not mutate gameplay state or delay collision/state processing.
5. Before changing scheduling, establish deterministic differential tests against the original binary on ground contacts, slopes, portals, gravity changes, ship/wave/ufo/robot/spider modes, dual mode, platformer jumps, and high-speed collision cases.
