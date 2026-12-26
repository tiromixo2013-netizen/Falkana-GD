# Player mode transitions and dash reconstruction — batch 02

Date: 2026-12-26  
Target branch: `toolchain/reverse-engineering-lab`  
Binary target: Geometry Dash 2.2081 Android ARM64.

## Scope

This pass groups eight player-mode transitions, scale toggling, and dash initiation because these routines share state, animation, gravity, and presentation dependencies with the movement batch.

| Routine | Android VA | Body bytes | Instruction lines |
|---|---:|---:|---:|
| `togglePlayerScale` | `0x0072DCC4` |  — | 223 |
| `toggleSwingMode(bool,bool)` | `0x00730828` | 568 | 144 |
| `toggleSpiderMode(bool,bool)` | `0x00730BB4` | 840 | 212 |
| `toggleFlyMode(bool,bool)` | `0x00730F50` | 696 | 176 |
| `toggleDartMode(bool,bool)` | `0x007314A8` | 644 | 163 |
| `toggleBirdMode(bool,bool)` | `0x00731214` | 648 | 164 |
| `toggleRollMode(bool,bool)` | `0x0073173C` | 340 | 87 |
| `toggleRobotMode(bool,bool)` | `0x00731898` | 928 | 234 |
| `startDashing(DashRingObject*)` | `0x0072A718` | 1,600 | 402 |

The function index records all nine routines as decompiler failures (type/size recovery issue), while the instruction listings remain available. Body sizes above are from `functions.csv`; instruction-line counts are from the preserved ARM64 exports. The preserved exports are under `Ghidra-Decompilation/libcocos2dcpp/disassembly/`.

## Cross-routine structure

The mode toggles are not isolated enum assignments. Across the batch, the instruction exports show repeated calls into these shared operations:

- `PlayerObject::stopRotation` — cleanup of existing rotation actions.
- `PlayerObject::removePendingCheckpoint` — checkpoint-state cleanup on selected mode transitions.
- `PlayerObject::updatePlayerFrame` and mode-specific frame selectors: ship, bird, dart, spider, roll, swing, and robot.
- `PlayerObject::updatePlayerScale`, `updatePlayerGlow`, `resetPlayerIcon`, and `modeDidChange`.
- `PlayerObject::activateStreak`, `placeStreakPoint`, and `updateStreakSettings`.
- Particle-system reset/stop/deactivate operations.
- Fire/boost sprite animation and swing-fire updates.
- `PlayerObject::switchedToMode` in spider, roll, and robot transition paths.
- `PlayerObject::playDynamicSpiderRun` in spider mode.
- `PlayerObject::updatePlayerRollFrame` in scale/roll-related handling.
- `PlayerObject::updateRobotAnimationSpeed` in scale/robot handling.

This common call structure is evidence that mode changes coordinate gameplay flags with collision/rotation state and player presentation. A replacement that changes only `PlayerMode` would leave important original behavior out.

## Per-routine observations

### Scale transition — `togglePlayerScale` (`0x0072DCC4`)
- Strongly centered on scale state `+0x9C8` (21 accesses in the instruction export).
- Calls `updatePlayerRollFrame`, `updateRobotAnimationSpeed`, `updatePlayerFrame`, `runRotateAction`, and streak/particle configuration.
- Also uses player icon/sprite fields and action-manager cleanup.
- Port the scale-state transition separately from the visual scale animation. The scale multiplier affects movement and collision, while particles/streaks and sprite frames belong to the Axmol presentation adapter.

### Swing mode — `toggleSwingMode` (`0x00730828`)
- Stops/starts particle systems and fire animation, stops rotation, removes pending checkpoint state, updates the swing frame, and resets player icon/frame state.
- Reads gravity/velocity-related state including `+0x997`, `+0x978`, `+0xA70`, and the mode-related flag around `+0x99C`.
- The transition must preserve the physics-side mode and gravity state even if the original particle/action calls are replaced by Axmol equivalents.

### Spider mode — `toggleSpiderMode` (`0x00730BB4`)
- Calls `switchedToMode`, updates glow and player frame, and starts the dynamic spider run path.
- Uses string/sprite-frame lookup for player art, plus state fields around `+0x718`, `+0x996), `+0xBF8), and `+0xB40`.
- This reinforces the split: mode-state transition in core; animation/sprite lookup in the engine adapter.

### Fly/ship mode — `toggleFlyMode` (`0x00730F50`)
- Calls the ship-frame update, stops rotation and platformer jump animation, removes pending checkpoint state, updates player glow/scale, and configures particles/streak.
- Uses state around `+0x991`, `+0x978`, `+0xB40), and `+0x718`.
- The transition contains both mode setup and cleanup of prior movement/presentation state.

### Dart/wave mode — `toggleDartMode` (`0x007314A8`)
- Updates dart frame, stops rotation, removes pending checkpoint state, resets player icon, updates scale, configures streak, and deactivates particles.
- Uses `+0x994`, `+0x978`, `+0x9C8), and player art/streak fields.
- Wave/dart mode must not be reduced to a constant horizontal velocity; it has a distinct frame and streak lifecycle.

### Bird/UFO mode — `toggleBirdMode` (`0x00731214`)
- Updates bird frame, stops rotation and platformer jump animation, updates glow/scale, deactivates particles, activates streak, and calls `modeDidChange`.
- Touches mode state around `+0x992), `+0x898), `+0x718), and `+0x738).
- Keep its transition effects separate from its per-tick jump behavior.

### Roll/ball mode — `toggleRollMode` (`0x0073173C`)
- Smallest transition in this set. Updates player frame and roll frame, stops rotation, calls `switchedToMode`, and may spawn a portal circle.
- Reads `+0x993), `+0x9C8), `+0xA88), and gravity flag `+0x997).
- Its compact body still has mode-transition side effects and should be covered by explicit state-transition tests.

### Robot mode — `toggleRobotMode` (`0x00731898`)
- Calls `switchedToMode`, updates glow/player frame, resolves sprite-frame names, and runs animation setup.
- Stops rotation and includes string/container cleanup paths.
- Shares some state fields with spider mode; do not assume the same jump or animation semantics.

### Dash initiation — `startDashing` (`0x0072A718`)
- A 402-line routine with multiple Cocos action constructions: sequences, scale/tint/delay/easing actions, and `CCNode::runAction`.
- Calls `doReversePlayer`, stops rotation, uses `fmod`, angle conversion, and rotation snapping.
- Reads/writes dash-related fields including `+0x650), `+0xB40), `+0x558), `+0x560), `+0x568), `+0x570), `+0x578), `+0x9BC), and `+0x99B).
- This is not a pure movement impulse: it coordinates player direction/reversal, rotation, and visual action sequences. Reconstruct the physics-state transition and its visual timeline as separate outputs.

## Implementation boundary

The new core should expose explicit, deterministic transition results, for example:
- mode before/after;
- gravity direction and reverse direction before/after;
- scale and collision-shape changes;
- velocity/jump-state resets;
- dash direction/rotation state;
- events to dispatch;
- presentation commands (frame, glow, streak, particle, sprite/action).

The Axmol adapter should consume presentation commands. The core must not own Cocos/Axmol nodes or depend on Cocos actions. Conversely, do not drop gameplay state updates merely because their original implementation also invokes animation.

## What is not yet safe to implement

- Do not infer enum values or semantic names for all raw offsets from a single toggle.
- Do not make the mode toggles parallel worker tasks: they mutate shared player state and call order is observable.
- Do not substitute generic `PlayerMode` changes for the original state transition.
- Do not claim dash parity from the call list alone; `startDashing` still needs branch-by-branch reconstruction and caller/ring context.

## Next combined reconstruction batch

Merge the mode-transition field map with batch 01's movement map, then recover:
1. `switchedToMode` and `modeDidChange` contracts;
2. `updatePlayerScale` and the scale-dependent hitbox/collision changes;
3. dash-ring caller and `startDashing` state transitions;
4. the full spider internal test and ring custom-trigger paths;
5. corresponding Geode 2.2081 class member declarations for types and signatures only (Android addresses must remain from this ELF's Ghidra output).

The production C++ movement callbacks remain intentionally unmodified until this combined map is complete.
