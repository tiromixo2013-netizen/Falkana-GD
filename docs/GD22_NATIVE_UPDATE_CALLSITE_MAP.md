# GD 2.2081 native update callsite map

## Evidence source

- Input: Geometry Dash 2.2081 Android ARM64 `libcocos2dcpp.so`.
- APK SHA-256: `51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`.
- Exact-range extraction artifact: `gd2081-exact-gameplay-ranges`, artifact ID `15920117930`.
- Function: `GJBaseGameLayer::update(float)`, ELF VA `0x0089d808`, symbol size 4,392 bytes.
- The manifest records direct AArch64 `BL` instructions by caller PC and callee ELF VA. These are instruction-level facts, not reconstructed C++ and not callable addresses in Falkana.

## Direct gameplay call sequence

| Caller PC | Callee ELF VA | Native callee |
|---:|---:|---|
| `0x0089de38` | `0x008a4d7c` | `GJEffectManager::updateSpawnTriggers(float)` |
| `0x0089de6c` | `0x0088caa0` | `GJBaseGameLayer::processCommands(float,bool,bool)` |
| `0x0089de78` | `0x00623dc4` | `PlayerObject::resetTouchedRings(bool)` |
| `0x0089de8c` | `0x00622ef8` | `PlayerObject::resetCollisionLog(bool)` |
| `0x0089de9c` | `0x008a44d4` | `GJEffectManager::preCollisionCheck()` |
| `0x0089dff8` | `0x008b4f00` | `GJEffectManager::prepareMoveActions(float,bool)` |
| `0x0089e008` | `0x0089d1b4` | `GJBaseGameLayer::processMoveActionsStep(float,bool)` |
| `0x0089e010` | `0x008af240` | `GJEffectManager::postMoveActions()` |
| `0x0089e060` | `0x00631f4c` | `PlayerObject::updateInternalActions(float)` |
| `0x0089e0a8` | `0x00894970` | `GJBaseGameLayer::checkCollisions(PlayerObject*,float,bool)` |
| `0x0089e0c0` | `0x00622b40` | `PlayerObject::updateSpecial(float)` |
| `0x0089e124` | `0x00625c20` | `PlayerObject::updateRotation(float)` |
| `0x0089e16c` | `0x00877c58` | `GJBaseGameLayer::updateSavePositionObjects()` |
| `0x0089e1a4` | `0x0088086c` | `GJGameState::updateTweenActions(float)` |
| `0x0089e1b0` | `0x0087d8a8` | `GJBaseGameLayer::updateCamera(float)` |
| `0x0089e220` | `0x00860e4c` | `GJBaseGameLayer::updateCollisionBlocks()` |
| `0x0089e230` | `0x008b71cc` | `GJEffectManager::postCollisionCheck()` |
| `0x0089e238` | `0x00866264` | `GJBaseGameLayer::checkRepellPlayer()` |
| `0x0089e240` | `0x0085b0d8` | `GJBaseGameLayer::processStateObjects()` |
| `0x0089e248` | `0x0085699c` | `GJGameState::processStateTriggers()` |
| `0x0089e254` | `0x0062e478` | `PlayerObject::updateCheckpointTest()` |
| `0x0089e328` | `0x00622ef8` | `PlayerObject::resetCollisionLog(bool)` |
| `0x0089e338` | `0x00623dc4` | `PlayerObject::resetTouchedRings(bool)` |
| `0x0089e34c` | `0x0085b220` | `GJBaseGameLayer::updateTimeMod(float,bool,bool)` |
| `0x0089e35c` | `0x00631f4c` | `PlayerObject::updateInternalActions(float)` |
| `0x0089e374` | `0x008abc40` | `GJEffectManager::updateTimers(float,float)` |
| `0x0089e384` | `0x00625c20` | `PlayerObject::updateRotation(float)` |
| `0x0089e390` | `0x00884b14` | `GJBaseGameLayer::checkSpawnObjects()` |
| `0x0089e40c` | `0x00894970` | `GJBaseGameLayer::checkCollisions(PlayerObject*,float,bool)` |
| `0x0089e424` | `0x00622b40` | `PlayerObject::updateSpecial(float)` |

The sequence contains repeated calls because the original update loop has more than one processing pass. Do not flatten it into one call per phase or reorder it based on the names of the helpers.

## Falkana integration status

- `Core/Gd22NativeUpdateCallsiteManifest.h` stores the 30 direct-call anchors as typed data.
- `Core/tests/gd22_native_update_callsite_manifest_tests.cpp` checks sorted caller PCs and key callsite/target pairs.
- `AxmolGdLevelScene` now owns the `Gd22AxmolRuntime` node and exposes it through `simulationRuntime()`. This places the guarded runtime host under the actual level-rendering scene.
- The scene reports `GD22 simulation=WAITING: phase callbacks` until all 15 real callbacks are installed. No no-op callbacks are used to fake readiness.

## What remains before player physics drives pixels

1. Recover and validate the original player update path, including indirect/vtable calls from the exact binary.
2. Map every state field used by movement, gravity, jump buffering, vehicle modes and collision against constructor/init writes.
3. Implement the real collision/object manager path and preserve the repeated passes and callback side effects.
4. Install the 15 callbacks only when their bodies are implemented; feed the resulting authoritative player/object transforms into Axmol nodes on the render thread.
5. Compare per-substep state traces against the original 2.2081 binary for all modes and collision cases.

The active scene now owns the runtime host, but the original player simulation is not yet connected to visible player motion. The gate remains intentionally closed.
