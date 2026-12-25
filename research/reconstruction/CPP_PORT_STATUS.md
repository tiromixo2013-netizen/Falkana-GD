# C++ gameplay-core port status

## Implemented and CI-verified
- `include/falkana/gameplay/physics.hpp` / `src/gameplay/physics.cpp`: typed engine-independent player state, bounded substep motion scaffold, callback seams for jump/move, AABB detection and response, OBB SAT overlap and bounds.
- `include/falkana/gameplay/collision_pipeline.hpp` / `src/gameplay/collision_pipeline.cpp`: candidate filtering, deferred object queue, AABB/circle/OBB callback gates, touch callback and ground-contact state/event adapter.
- `include/falkana/gameplay/player_collision_contacts.hpp` / `src/gameplay/player_collision_contacts.cpp`: typed ports of `updateCollideTop/Bottom/Left/Right`, the direction dispatcher `updateCollide`, and the velocity quantization behavior in `setYVelocity` / `addToYVelocity`. The binary precision constant is recovered as double 1000.0 at ELF VA `0x00622B00`; the C++ port follows `FCVTZS` plus `FRINTA` rounding.
- `include/falkana/gameplay/player_object_collision.hpp` / `src/gameplay/player_object_collision.cpp`: first typed swept-contact resolver for ordinary vertical landing/head contact and platformer side contact. It uses previous/current player and object bounds plus relative motion; exposes landing, head, side, reposition, dash-stop, destruction, death and snap callbacks. Also includes a separate typed slope-support candidate scan with mode filtering, current/previous bounds and the recovered ±2-unit slope-height window. Tests cover floor landing, head contact, hazard dispatch, slope candidate selection and invalid gravity input. It is a bounded first slice, not a full translation of the 993-line original routine; slope support-list probing, exact tolerance/field predicates, dual-player logic and special branches remain open.\n- `include/falkana/gameplay/player_boundary_collision.hpp` / `src/gameplay/player_boundary_collision.cpp`: isolated floor/ceiling boundary resolver with explicit world-space inputs, clamp/velocity response, and callbacks for original safe-flip/head behavior; dedicated regression tests. The boundary callback can now route into `GroundContactSystem::hitBoundary`, which reuses the recovered no-object `hitGround` state/event adapter. This is a tested state bridge, not yet wired into the full original `checkCollisions` sequence.\n- `include/falkana/gameplay/player_update.hpp` / `src/gameplay/player_update.cpp`: typed orchestration port of the confirmed `PlayerObject::update(float)` sequence: capture previous position, clear frame displacement, call jump update, mode-dependent vertical-physics callback, optional move update, position-delta application, jump-variable update, then state-variable update.
- `tests/gameplay/physics_tests.cpp`, `tests/gameplay/collision_pipeline_tests.cpp`, and `tests/gameplay/player_update_tests.cpp`, and `tests/gameplay/player_collision_contacts_tests.cpp`: standalone regression tests; the new player test asserts callback ordering and delta scaling.
- `.clang-tidy` enables `clang-analyzer-*`, `bugprone-*`, and `performance-*`; CI discovers and analyzes every `.cpp` translation unit under `src/` and `tests/`, while `HeaderFilterRegex` includes project headers under `include/`, `src/`, and `tests/`.
- No Cocos headers or runtime calls are required by this core.

The player-contact batch adds four more recovered routines plus the dispatcher and velocity helpers; its dedicated test checks gravity-dependent extrema, object tracking, collision callback IDs, and truncation behavior. The original decompiler sources are retained in the APK-analysis artifact.

Historical CI verification: workflow run #24 (tested checkout `f65a63c9`); later runs expanded the suite. Latest completed verification: workflow runs #46–#48 all completed successfully; latest run #48 analyzed 14 C++ translation units, built all targets, and CTest passed 7/7. The new player-object collision slice is now committed and included in the CMake test suite; its CI run is pending.

## Recovered original behavior represented in the port
- Player update ordering and substep constraints are documented in `PLAYER_MOTION_AND_COLLISION_EVIDENCE.md`.
- The collision candidate pipeline represents recovered filters and geometry gates from `GJBaseGameLayer::collisionCheckObjects`.
- `PlayerUpdatePort` captures the observed ordering from `PlayerObject::update` at VA `0x0073F4D8`; unknown mode-dependent acceleration and horizontal displacement modifiers remain explicit callbacks rather than guessed constants.
- Ground-contact adapter represents observed state writes and landing-event threshold checks from `PlayerObject::hitGround`.
- The C++ code deliberately uses callbacks for engine-specific object eligibility, circle checks, touch behavior and event dispatch.

## Remaining ordinary port work (not blocked by updateMove/updateJump)
- Integrate the tested floor/ceiling boundary resolver with the recovered `checkCollisions` ordering and directional-contact processing, once original field/flag mappings are available.
- Expand `PlayerObject::collidedWithObjectInternal` beyond the initial swept-contact slice: support-list/slope probing, exact mode-dependent thresholds, head-hit/destruction predicates, moving-platform edge cases, safe flips, spider flips and original offset mapping.
- Map the observed player fields into named C++ members rather than leaving raw offset names in evidence.
- Port the recovered game-layer update coordinator, trigger ordering and remaining successfully decompiled helper routines.
- Add regression tests for slopes, moving/rotated objects, upside-down gravity, dual players and contact edge cases.

## Two primary movement routines awaiting C++ reconstruction
- `PlayerObject::updateMove(float)`, VA `0x0072B290`, body 5,224 bytes.
- `PlayerObject::updateJump(float)`, VA `0x00734C40`, body 4,224 bytes.

Raw AArch64 instruction exports for both functions are now present in the successful APK-analysis artifact (Ghidra-Decompilation/libcocos2dcpp/disassembly/). They are no longer blocked on extraction; the remaining work is instruction-level semantic reconstruction and tested C++ translation. Do not replace them with guessed formulas.

## Other unresolved specialist routines
Gravity inversion, ring impulse, spider-mode tests and mode-transition helpers still need their own instruction-level reconstruction. They are not being conflated with the two primary movement blockers.

## Important limitations
This is an engine-independent gameplay-core library and test harness, not yet a complete Geometry Dash replacement. The constants and mode-specific behavior in the motion scaffold are intentionally unpopulated; no bit-exact parity, Axmol integration, Android package, or device test is claimed.

## Build
`cmake -S . -B build -DCMAKE_BUILD_TYPE=Release && cmake --build build --parallel 2 && ctest --test-dir build --output-on-failure`


### Additional recovered PlayerObject helpers
- `PlayerModeModifiers::flipMod` and `reverseMod` reproduce the exact `+1/-1` results from the original flag checks (`0x00723f90`, `0x0072447c`).
- `snapRotation360` ports the recovered threshold/wrap branching from `0x007234bc`; all three binary constants are injected as `RotationSnapConstants` pending extraction, rather than guessed. A separate test exercises the branches with explicit test constants.

- `updateLastGroundObject` (`0x007232fc`) now has a typed C++ port. It preserves null-input no-op behavior, records the object handle, and resets each corresponding timer to 2 only when its original object flag is set.

## Latest collision and gameplay orchestration additions (CI pending)
- Added `CollisionImmediatePass` as a narrow adapter around the already recovered candidate collector. It traverses the collected immediate candidates in reverse order, rechecks eligibility against the current player query through an engine callback, resolves the candidate, then requests refreshed player bounds before continuing.
- Deferred object types 0 and 0x15 remain in the separate deferred queue; this addition does not claim to implement their special-resolution pass or the complete `checkCollisions` routine.
- Regression coverage asserts reverse order and bounds-refresh sequencing. The test suite now explicitly undefines `NDEBUG` for test executables so Release builds execute `assert` checks. A test fixture was corrected to keep candidate storage alive, and ground-event threshold predicates were corrected after assertions exposed the mistakes.
- Added `GameLayerMoveActionStep` (`include/falkana/gameplay/game_layer_move_actions.hpp` / `src/gameplay/game_layer_move_actions.cpp`) as a callback coordinator preserving the recovered `processMoveActionsStep` order: queued command marking, dynamic-object actions before/after transforms, transforms, rotations, move actions, player/advanced/general follow actions, area actions, then dual-player changed-object quick updates. Its regression test checks order and dual-player gating. This does not port the internals of those subsystems.
- Workflow checkout is now pinned to the triggering commit SHA for reproducible CI. The move-action test also checks both values of the final-step flag. Latest comprehensive CI run #72 (run ID 51676272270) is pending; it should cover the collision pass, active Release assertions, and move-action coordinator. Do not treat these latest additions as verified until it completes.

## Game-layer frame-step coordinator (CI pending)
- Added `GameLayerFrameStep` in `game_layer_frame_step.hpp/.cpp` as an ordered callback coordinator for the recovered high-level `GJBaseGameLayer::update` substep sequence.
- Preserves first-substep-only movement/action-tree reset and spawn-trigger scheduling; then time modifiers, layer update, queued commands, per-player ring/collision reset, effects pre-collision, move-action preparation/coordinator, effects post-move, layer post-move, per-player internal actions/update/collision/special update, optional spawn/rotation/position/portal/collision-block updates, effects post-collision, repulsion, state objects/triggers, tweens, camera, post-simulation hook, and checkpoint tests.
- The adapter deliberately leaves raw branch predicates and subsystem algorithms injected. It is not yet a full replacement for the original update function; the substep scale constant is now recovered as 60.0, while exact upstream delta normalization and per-substep button decision logic still need porting.
- Added two-player ordering and first-substep/conditional-hook regression coverage. The CI workflow will verify this commit; no result claimed yet.


## Game-layer substep planner (CI pending)
- Added `GameLayerSubstepPlanner` as a typed utility for the recovered substep-count formula: modified delta × explicit recovered scale constant ÷ `min(baseFrameInterval, 1)` × 4, truncation, and minimum count of one.
- It divides caller-supplied frame, normalized, and movement deltas by the computed count, with the observed button-sensitive half-step represented explicitly.
- The original binary scale constant is recovered as a double 60.0 at ELF VA 0x0089e930 (Ghidra address 0x0099e930) and is now the input's default. Exact upstream delta normalization and the per-substep button decision remain caller inputs; invalid values are rejected. This is not yet bit-exact timing parity.
- Dedicated tests cover truncation/minimum count, interval clamping, button half-steps, and invalid inputs. CI verification is pending.


## State-trigger queue cleanup (CI pending)
- Added `StateTriggerQueue::removeExpired` to port the ordered-prefix removal in `GJGameState::processStateTriggers` (`0x0095699C`). The comparison is strict: entries are removed only when `entry.triggerIndex < currentStateIndex`; equal-index entries remain queued.
- The test covers prefix removal, equality retention, empty queues and repeated cleanup. This does not implement trigger execution or insertion semantics.


## Simulation runner integration (CI pending)
- Added `GameLayerSimulationRunner` to connect the substep planner to `GameLayerFrameStep`. It rejects invalid plans and executes the recovered frame-step callback sequence once per planned substep, setting `firstSubstep` only for the first iteration.
- The runner passes per-step `frameDelta` to the frame-step coordinator and exposes `frameDelta`, `normalizedDelta`, and `movementDelta` through `applySubstepDeltas` for the host player/move systems. The original numeric scale constant is now recovered as 60.0; exact upstream normalization formulas and per-substep button decisions remain unresolved.
- Added regression coverage for repeated execution and invalid input rejection.


## Verified original gameplay timing constant and movement disassembly (2026-12-24)
- Successful full-analysis run: GitHub Actions run 51678545484; artifact ID 17808611257.
- GJBaseGameLayer::update(float) reads the 64-bit double at ELF VA 0x0089e930; Ghidra reports the same location as 0x0099e930 because its imported memory map is shifted by +0x100000. The exported little-endian bytes decode to 60.0. Adjacent values decode as float 75.0 at +8, 0.1 at +12, and 0.9 at +16.
- Added gameplay_constants.hpp with kGameLayerSubstepScaleConstant = 60.0; GameLayerSubstepInputs::recoveredScaleConstant now defaults to it. A regression test verifies that a 0.5 s modified delta and 0.5 s base interval produce 240 substeps under the recovered formula.
- The same artifact contains raw ARM64 instruction listings for PlayerObject::updateMove(float) at ELF VA 0x0062B290 (Ghidra address 0x0072B290; 5,224-byte body) and PlayerObject::updateJump(float) at ELF VA 0x00634C40 (Ghidra address 0x00734C40; 4,224-byte body), plus gravity, ring and spider helper disassemblies. These functions now await semantic reconstruction and C++ implementation, not export.


## Player fall predicates and updateJump instruction reconstruction (2026-12-25)

- Added `PlayerFallPredicates` as a standalone C++ port of `PlayerObject::playerIsFalling(float)` and `playerIsFallingBugged()`, preserving gravity-flip comparisons and the original float/double precision asymmetry.
- Latest CI verification: run #103 (ID 51686755797), commit `dda578068c8f5659e8965777f2e4890bb160d1de9f3cfa5580ab8219e355b82c`; Clang-Tidy completed for 28 translation units, all targets built, and CTest passed 14/14 including `player_fall_predicates_tests`.
- Added `PLAYER_UPDATE_JUMP_RECONSTRUCTION.md`: instruction-level branch map for `PlayerObject::updateJump(float)`, exact original ELF literal values, helper call inventory, mode/flying split, gravity-flip path, and jump/event side-effect regions.
- The updateJump file is an evidence/reconstruction document only. It does not claim a complete C++ translation. The next implementation slice is the non-flying vertical-velocity branch, followed by the flying branch and event/rotation side effects.
- Current port remains an engine-independent gameplay-core library. No complete updateJump/updateMove parity, Axmol link, Android APK, Vulkan rendering, or device validation is claimed.


## Velocity quantizer correction from raw ARM64 (2026-12-25)

- A direct `llvm-objdump` inspection of the original ELF at VA 0x00622AD0 showed that `PlayerObject::setYVelocity` uses `FCVTZS w1,d0` (signed 32-bit truncation/saturation), then `FRINTA` on the fractional remainder multiplied by a double literal at ELF VA 0x00622B00.
- The literal is exactly 1000.0. `FRINTA` means nearest integer with halfway cases away from zero; the earlier C++ truncation of fractional thousandths was incorrect and has now been corrected.
- `gameplay_constants.hpp` now defines `kPlayerVelocityPrecisionScale = 1000.0`; the API uses it by default while retaining an explicit override for isolated tests.
- Regression tests now expect 3.14159 -> 3.142 and -3.14159 -> -3.142, plus positive and negative half-way cases. CI run #109 (ID 51688144171) succeeded: Clang-Tidy analyzed 28 translation units, all targets built, and CTest passed 14/14.


## updateJump velocity arithmetic slice (CI #115 verified; typed API cleanup pending)

- Added `PlayerJumpVelocityMath` for the repeated single-precision arithmetic sequence observed in the updateJump ARM64 listing: multiply scale by frame delta, multiply by the gravity modifier, multiply by the selected branch scale, negate in float precision, convert to double, then call the recovered `addToYVelocity` quantizer.
- Branch selection is deliberately not guessed: the caller must provide the branch-selected scale and the already-derived gravity modifier.
- CI #115 (run ID 51688391646) verified the initial implementation: 30 C++ translation units analyzed, all targets built, and CTest passed 15/15.
- That run reported two Clang-Tidy parameter-order warnings. The API has now been changed to accept a named `PlayerJumpVelocityStep` structure rather than adjacent scalar parameters. A follow-up CI run is required to verify the cleanup.
- This is one arithmetic slice, not a full `updateJump` translation. Mode predicates, flying-specific branches, velocity clamps, jump counters, events, and rotation side effects remain separate work.


## updateJump non-flying velocity slice (2026-12-25; CI #121 pending at commit time)

- Recovered the register setup immediately before the non-flying velocity update: S8 starts at 0.9581990242f, is multiplied by PlayerObject +0xB54 only when that field differs from exactly 1.0f, and S10 is loaded as 0.6000000238f.
- Recovered the arithmetic sequence at Ghidra 0x00734DF8–0x00734E20: multiply S8 by incoming frame delta, multiply by flipMod(), multiply by S10, negate in float precision, convert to double, then call addToYVelocity.
- Added PlayerNonFlyingJumpVelocityInput and addNonFlyingBaseDelta; added regression cases for unit speed, modified speed multiplier, and inverted gravity.
- CI #121 (run ID 51774860430) is the validation run for this change. The function deliberately does not claim the surrounding branch guards or later clamps/rotation/event side effects.


## Verified non-flying updateJump arithmetic (2026-12-25)

- The first non-flying velocity arithmetic is now implemented using the binary register setup: base scale 0.9581990242f, optional +0xB54 multiplication when not exactly 1.0f, frame delta, flipMod (+1/-1), branch scale 0.6000000238f, float negation, double conversion, and the existing velocity quantizer.
- Added independent tests for normal gravity, flipped gravity, and a non-unit speed multiplier.
- CI #122 (run ID 51774864979) succeeded: 30 translation units analyzed, all targets built, and CTest passed 15/15.
- Added the next non-flipped clamp slice: compare vertical velocity against -15.0 and call the existing setYVelocity quantizer only when below the threshold. CI #124 (run ID 51775051360) is pending for this follow-up.
- These are bounded slices of updateJump; the complete state gates, flying path, rotation/event actions, and jump accounting are not yet fully ported.


## Non-flipped clamp and rotation gate work (2026-12-25)

- CI #125 (run ID 51775055990) verified the non-flipped -15.0 vertical-velocity clamp: 30 C++ translation units analyzed, all targets built, CTest passed 15/15.
- Added a raw-offset representation of the subsequent non-flying rotation gate, reusing the exact playerIsFalling(-0.25f) predicate and preserving the original +0x993/+0x996/+0x995/+0x708/+0x988/+0x648 and +0xB40/+0x9E4 conditions.
- The gate only returns whether runRotateAction(1, 12) should be called; it does not call the engine animation API. CI #126–#128 are pending for this addition.


## Non-flying updateJump rotation gate (2026-12-25)

- CI #126 (run ID 51775211747) and #127 (run ID 51775216721) succeeded: the raw-offset gate state, predicate reuse, and branch helper compiled and passed 15/15 tests.
- CI #128 (run ID 51775220615) also succeeded with 30 translation units and 15/15 tests. It exposed three non-fatal warnings: one easily-swappable double parameter pair and two C++20 designated-initializer extensions.
- Those warnings were corrected in commits 817f601 and 87437d3. CI #129 and #130 are queued/in progress to verify the cleanup.
- The rotation decision helper is not an engine animation implementation; the engine adapter still must invoke runRotateAction(1, 12) when the predicate returns true.


## updateJump activation state transition verified (2026-12-25)

- Added PlayerJumpActivationTransition to represent the exact +0x9BC / activationPriority vs +0xB40 guard and the reset stores at +0x9E4, +0x9F4, +0x999, +0x95E, +0x974 and +0x810.
- Added the conditional +0xB0C reset / +0xA70 to +0xB10 copy and the +0x968 - +0x96C sentinel 0xD5 check; +0x92A is set on activation.
- CI #134 (run ID 51775666021) succeeded: 32 C++ translation units analyzed, all targets built, CTest 16/16 passed.
- Added a separate PlayerJumpAccounting adapter from decompiled PlayerObject::incrementJumps at Ghidra 0x00722CDC: if +0x7C4 is set, call the PlayLayer accounting callback and set +0xA58. CI #138 (run ID 51775788969) verified the registered accounting target: 34 translation units and 17/17 tests. CI #139 (run ID 51775803644) also passed after making the test strictly C++17-compatible: 34 translation units and 17/17 tests.


## PlayerObject incrementJumps wrapper verified (2026-12-25)

- Decompiled helper confirms +0x7C4 gates the PlayLayer::incrementJumps callback; when enabled, PlayerObject +0xA58 is set afterward.
- Added PlayerJumpAccounting with callback seam and tests for enabled, disabled, and missing-adapter cases.
- CI #138 (run ID 51775788969) succeeded: 34 C++ translation units, all targets built, CTest 17/17 passed.
- The state transition and accounting wrapper are separate from the still-unported complete updateJump branch graph.


## Flying gravity flip transition added (2026-12-25; CI pending)

- Reconstructed the +0x99C/+0x95E/+0x95D branch: clear +0x95E, toggle +0x997, scale the float-converted +0x978 velocity by the recovered 0.8f literal, call setYVelocity reason 10, and conditionally emit event 20 through +0xC18.
- Added FlyingGravityFlipTransition and tests for branch eligibility, exact float conversion/multiply, callback order, and optional event dispatch.
- CI #140 (run ID 51775952040) passed the flying-path header integration. CI #141–#143 are validating the implementation, test, and CMake registration.


## updateMove entry scaling slice added (2026-12-25)

- Re-opened original APK analysis artifact 17808611257 and reviewed the raw ARM64 body for PlayerObject::updateMove(float), ELF 0x0062B290 / Ghidra 0x0072B290.
- Recovered entry delta order: float +0x9CC -> double, multiply by double +0x798; when +0x988 is set and +0x67C/+0x990 are clear, multiply by double-converted cosf(float +0x5E0).
- Added PlayerMoveDeltaMath with raw-offset input flags and regression tests. This is only the entry delta prefix; no full horizontal movement parity is claimed.
- Added PLAYER_MOVE_RECONSTRUCTION.md with the call graph, field inventory, control-flow regions, and explicit remaining work.
- CI for this addition is pending.


- Additional cross-routine evidence: `PlayerObject::getCurrentXVelocity()` at ELF 0x00622B1C returns stored double +0xAC8 when +0xB40 is set; otherwise it returns double(float(+0x9CC)) * double(+0x798). Added this selector to PlayerMoveDeltaMath and tests. The +0xB40 field's broader meaning remains unassigned.


## updateMove entry and reverse transition work (2026-12-25)

- CI #145 (run ID 51776506100), #146 (run ID 51776509493), and #147 (run ID 51776514041) passed for the entry-delta C++ slice. CI #147 analyzed 38 translation units, built all targets, and passed 19/19 tests.
- Added exact getCurrentXVelocity selection from ELF 0x00622B1C: +0xB40 chooses stored +0xAC8; otherwise return double(float(+0x9CC)) * double(+0x798). CI #148 (run ID 51776667623) and #149–#150 passed: 38 translation units, all targets built, and 19/19 tests. #150 exposed one Clang-Tidy swappable-double-parameter warning; the API was changed to a typed PlayerCurrentXVelocityInput struct in commits #155–#157, whose validation is in progress.
- Extracted PlayerObject::doReversePlayer(bool), called by updateMove, including reverseMod sign, +0x99A state, +0x9A0 reset, sprite mirror/scale, glow/art, streak and rotation callback order.
- Added PlayerReverseTransition and tests. CI #154 (run ID 51776761998) verified the reverse transition: 40 translation units, all targets built, CTest 20/20. The run still included the now-fixed currentXVelocity signature warning from the earlier commit.
- Full updateMove remains incomplete: the main +0xAC8 acceleration/steering branches, mode-specific movement, animation selection, and virtual engine calls still require reconstruction.


## updateMove damping arithmetic slice (2026-12-25)

- Re-extracted the original 5,224-byte ARM64 function body from analysis artifact 17808611257 and verified literal pool values in the original ELF.
- Confirmed +0x72BA74 path: current velocity damping uses rate 0.2, frame delta, multiplier 0.15 if +0xAF8 or +0xB28 is set (otherwise 1.0), then fused FMADD writeback to +0xAC8.
- Confirmed +0x72B754 path: float accumulator +0xAE4 is decayed with the same rate/multiplier, stored as float, and +0xAE0 is cleared when abs(accumulator) < 1.0.
- Added PlayerMovementDamping with separate exact arithmetic functions and tests; implementation uses std::fma to preserve ARM64 FMADD rounding.
- CI validation for this addition is pending. This is not a complete updateMove port; upstream branch gates and remaining acceleration/steering curves are still being mapped.


- Added PlayerVelocityStep from ARM64 block 0x72B6D8–0x72B700: +0x988 && !+0xB08 && (+0xB0C > 0) && !+0x990 applies 0.8 to the existing +0xAC8 velocity; then `FMADD D0,D13,D4,D0` adds signed selected acceleration and writes +0xAC8. std::fma preserves fused rounding. Selection/capping of D13 remains to be reconstructed.
- PlayerMovementDamping and PlayerVelocityStep CI validation is pending.
