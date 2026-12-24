# Verified Geometry Dash 2.2081 Source Crosswalk

## Decision: preserve Falkana's compatibility layer

This work does not replace, reset, or redesign the existing Cocos2d-x-to-Axmol compatibility layer. External source repositories are behavior references for the missing gameplay implementation. Existing Falkana ABI adapters, object registries, field bridges, Vulkan resource bridge, ASTC path, spatial index, and phase dispatcher remain in place.

## Reference hierarchy

1. **Falkana's own Android ARM64 reverse-engineering evidence** is authoritative for the target binary's addresses, field offsets, call order, and ABI.
2. **StarryDawn72/open-source-gd-project, versions/2.2081** is the preferred externally reconstructed behavior reference where its README marks functions as manually verified by overriding the original in-game.
3. **camila314/gdp, branch 2.2** is a detailed decompilation reference for physics and collision flow; it is not automatically treated as verified source.
4. **gdsolver/geode-bindings, bindings/2.2081** is a declaration/ABI cross-check, not an implementation source.
5. **iArtie/GD-2.2081-Decompiled** is a broad class reconstruction aid only. Its own README states it has never been compiled and may contain incomplete or inaccurate large classes.

## Concrete source files inspected

- StarryDawn 2.2081: `versions/2.2081/GJBaseGameLayer.cpp`
  - `GJBaseGameLayer::collisionCheckObjects` performs candidate classification, early filtering, expanded slope bounds, circle checks, OBB overlap, and object-type-specific contact dispatch.
- StarryDawn 2.2081: `versions/2.2081/PlayerObject.cpp`
  - `PlayerObject::getModifiedSlopeYVel`
  - `PlayerObject::collidedWithSlopeInternal`
  - `PlayerObject::update(float)`
  - `PlayerObject::updateJumpVariables`
  - Additional verified collision/ground-state helpers in the same file.
- GDP 2.2: `GJBaseGameLayer/GJBaseGameLayer_update.cpp`
  - The full readable 15-phase update ordering and the three distinct delta domains.
- GDP 2.2: `PlayerObject/PlayerObject_collidedWithObjectInternal.cpp`
  - Detailed solid-object collision response.
- GDP 2.2: `PlayerObject/PlayerObject_collidedWithSlopeInternal.cpp`
  - Detailed slope contact and response behavior.
- GDP 2.2: `PlayerObject/PlayerObject_updateJump.cpp`
  - Mode-dependent jump and movement branches.
- GDP 2.2: `GameObject/GameObject_slopeYPos.cpp`
  - Slope surface projection and hazard offset.

## Falkana code already present and how it maps

| Existing Falkana implementation | Relationship to references | Status |
|---|---|---|
| `Core/ObjectCollision::slopeY` | Same slope projection and hazard offset behavior as GDP `GameObject::slopeYPos` | Existing implementation; parity cases added in this change |
| `Core/Gd22SlopeVelocity` | Same 0.1-second slope-exit multiplier and 0.4 minimum shown in StarryDawn's verified `getModifiedSlopeYVel` | Existing implementation; retain |
| `Core/Gd22SimulationPipeline` | Phase-order scaffold informed by GDP update | Dispatcher only; phase bodies still absent |
| `Core/Gd22CollisionPhaseAdapter` | Candidate filtering/trigger dispatch bridge | Adapter only; not full `collisionCheckObjects` or `checkCollisions` |
| `Core/Gd22PlayerMotionPhaseAdapter` | Selected state mutation bridge | Adapter only; not `PlayerObject::update` / `updateJump` |
| `Core/GdLevelSpatialIndex` + `Core/LevelSectionWindow` | Nearby-object/chunk candidate selection | Broad phase only; must feed the real collision loop |
| `EngineAdapter/Gd22081PlayerObjectCollisionBridge.h` | Ground pointer and collision timer fields | State bridge only; not collision geometry/response |

## Work performed in this change

- Added `Core/tests/gd22_slope_y_reference_tests.cpp`.
- Registered it in `Core/CMakeLists.txt`.
- The new tests cover uphill/downhill projection on both sides of the slope, the original extrapolation behavior outside slope bounds, hazard floor/ceiling offsets, and invalid rectangles.
- The test references GDP's 2.2 `GameObject::slopeYPos` implementation. It does not claim that the full PlayerObject slope-collision routine is ported.

## Remaining actual gameplay integration

These are still real missing implementations, not tasks to redo the compatibility layer:

1. Port and wire the full `GJBaseGameLayer::collisionCheckObjects` / `checkCollisions` object traversal, preserving object ordering and collision categories.
2. Port PlayerObject solid, slope, rotated, and OBB collision responses; connect them to the existing nearby-section candidate source.
3. Port `PlayerObject::update(float)` and its complete `updateJump` dependency graph, with the verified 2.2081 behavior as the source and Android ARM64 evidence as the ABI authority.
4. Connect the real phase bodies to the existing 15-phase dispatcher, retaining distinct `physicsDelta`, `physicsSecond`, and `warpedPhysicsDelta`.
5. Connect spawn-trigger resolution to the live effect manager and object queue.
6. Run Core CI and Android Vulkan 1.1 CI after each integration batch. Do not call the game playable until the Android package launches and real gameplay passes collision/physics tests.

## Non-negotiable constraints

- Do not remove or recreate the compatibility layer.
- Do not use Windows/macOS/iOS offsets as Android ARM64 offsets.
- Do not import the entire unbuilt decompilation repository as if it were a compilable source tree.
- Do not treat a passing isolated unit test as proof of whole-game parity.
- Keep Vulkan 1.1 as the only runtime graphics backend in Falkana.
