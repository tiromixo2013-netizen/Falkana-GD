# Gameplay target to Falkana C++ correspondence — 2026-12-27

Source: targeted 35-function export from run 52021649746, artifact 17940943198. This is a correspondence map, not a claim of complete source-level translation.

| Original function / Ghidra VA | Current Falkana C++ correspondence | Status |
|---|---|---|
| GJBaseGameLayer::update / 0x0099D808 | game_layer_frame_step, game_layer_substep_planner, game_layer_simulation_runner, game_layer_time_warp | Ordered coordinator and timing slices; original full body not ported |
| GJBaseGameLayer::processMoveActionsStep / 0x0099D1B4 | game_layer_move_actions | Callback coordinator for observed ordering; subsystem internals remain separate |
| GJBaseGameLayer::shouldUseSubstepForButton / 0x00964370 | game_layer_substep_planner | Button-sensitive half-step represented as explicit input; full upstream predicate remains open |
| GJBaseGameLayer::getModifiedDelta / 0x00966168 | game_layer_time_warp | Related time-warp slice; verify exact binary parity before marking complete |
| GJBaseGameLayer::processCommands / 0x0098CAA0 | No direct implementation identified | Not ported |
| GJBaseGameLayer::processAreaEffects / 0x0099C22C | No direct implementation identified | Not ported |
| GJBaseGameLayer::processAreaActions / 0x0099CDC4 | state_trigger_queue is adjacent infrastructure, not a direct port | Not ported as a routine |
| GJEffectManager::prepareMoveActions / 0x009B4F00 | No direct implementation identified | Not ported |
| GJEffectManager::postMoveActions / 0x009AF240 | No direct implementation identified | Not ported |
| GJEffectManager::activeColorForIndex / 0x009BF590 | No direct implementation identified | Not ported |
| PlayerObject::update / 0x0073F4D8 | player_update | Typed ordering/orchestration port; callbacks still own incomplete algorithms |
| PlayerObject::updateMove / 0x0072B290 | player_move_delta, player_movement_damping, player_velocity_step, player_reverse_transition | Several exact arithmetic/state slices; complete branch graph and animation/rotation behavior remain open |
| PlayerObject::updateJump / 0x00734C40 | player_fall_predicates, player_jump_velocity, player_jump_activation, player_jump_accounting, flying_gravity_flip | Several exact slices; complete flying/non-flying branch graph remains open |
| PlayLayer::init / 0x006E5FD0 | No direct lifecycle implementation identified | C body exported; lifecycle still to reconstruct |
| PlayLayer::setupHasCompleted / 0x006DC284 | No direct lifecycle implementation identified | C body exported; lifecycle still to reconstruct |
| PlayLayer::createObjectsFromSetupFinished / 0x006D7CB0 | No direct implementation identified | C body exported; object creation/ordering still to reconstruct |
| PlayLayer::levelComplete / 0x006D0B5C | No direct implementation identified | C body exported; completion lifecycle still to reconstruct |
| PlayLayer::resetLevel / 0x006E5158 | No direct implementation identified | C body exported; reset lifecycle still to reconstruct |
| GJBaseGameLayer::processAreaFadeGroupAction / 0x00961ABC | No direct implementation identified | Not ported |
| GJBaseGameLayer::processAreaTintGroupAction / 0x00961E40 | No direct implementation identified | Not ported |
| GJBaseGameLayer::rotateObject / 0x00962808 | No direct implementation identified | Not ported |
| GJBaseGameLayer::processMoveActions / 0x00963088 | game_layer_move_actions coordinates callback ordering only | Internal movement algorithm not ported |
| GJBaseGameLayer::moveObjectsSilent / 0x009631A0 | No direct implementation identified | Not ported |
| GJBaseGameLayer::processRotationActions / 0x0096E35C | game_layer_move_actions coordinates the phase only | Rotation algorithm not ported |
| GJBaseGameLayer::processTransformActions / 0x0096EA88 | game_layer_move_actions coordinates the phase only | Transform algorithm not ported |
| GJBaseGameLayer::rotateAreaObjects / 0x00971A90 | No direct implementation identified | Not ported |
| GJBaseGameLayer::processAreaRotateGroupAction / 0x009724C8 | No direct implementation identified | Not ported |
| GJBaseGameLayer::transformAreaObjects / 0x00972C54 | No direct implementation identified | Not ported |
| GJBaseGameLayer::processAreaTransformGroupAction / 0x00973818 | No direct implementation identified | Not ported |
| GJBaseGameLayer::getTargetGroup / 0x00960B04 | No direct implementation identified | Not ported |
| GJBaseGameLayer::getTargetGroupOrigin / 0x00960B2C | No direct implementation identified | Not ported |
| GJBaseGameLayer::getEnterEasingValue / 0x0095846C | No direct implementation identified | Not ported |
| GameToolbox::transformColor / 0x00680DF0 | No direct implementation identified | Not ported |
| GameToolbox::multipliedColorValue / 0x00681070 | No direct implementation identified | Not ported |
| GameToolbox::getMultipliedHSV / 0x006812C0 | No direct implementation identified | Not ported |

## Interpretation

- The current Falkana core is not a complete game port. The best-covered current area is the player update/physics slice, but updateMove and updateJump remain partial.
- The game-layer frame-step and move-action files preserve ordering through typed callbacks. They do not implement every effect, command, transform, rotation or trigger subsystem.
- The PlayLayer lifecycle functions are now exported as readable C evidence but have not yet been reconstructed into an engine-neutral lifecycle.
- The next high-value task is to recover PlayLayer lifecycle and object construction as explicit engine-neutral state/data operations, while routing node/sprite/texture/action operations through Axmol-native adapter APIs. Do not let Cocos types enter the gameplay core.
- Keep FMOD/audio lifecycle as its own dependency boundary; do not fold it into Axmol or classify it as Geometry Dash gameplay.

## Completion rule

A row may be marked complete only when all relevant branch predicates, state reads/writes, callback order, and externally observable effects are implemented and covered by tests against the original ARM64 C/assembly evidence. Merely having a similarly named C++ file or a successful build is not sufficient.