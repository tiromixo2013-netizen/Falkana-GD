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


## Central mode-transition coordinator recovered from successful decompilation

The function index confirms `PlayerObject::switchedToMode(GameObjectType)` at Ghidra VA `0x00730A6C` (328 bytes, decompilation succeeded). Its body is preserved in the full-library decompilation and establishes a central **mode shutdown sequence**: it calls the relevant mode toggles with `(false,false)` before the destination portal's mode is enabled by the caller.

The branch keys and shutdown call order are:

| `GameObjectType` value passed to `switchedToMode` | Mode-disable calls observed |
|---:|---|
| `0x05` — `ShipPortal` | Bird → Roll → Dart → Robot; then Spider; then Swing except where the shared branch returns early |
| `0x13` — `UfoPortal` | Fly → Bird → Roll → Dart → Robot → Spider → Swing |
| `0x10` — `BallPortal` | Fly → Bird → Dart → Robot → Spider → Swing |
| `0x1A` — `WavePortal` | Fly → Bird → Roll → Robot → Spider → Swing |
| `0x1B` — `RobotPortal` | Fly → Bird → Roll → Dart → Spider → Swing |
| `0x21` — `SpiderPortal` | Fly → Bird → Roll → Dart → Robot → Swing (Spider disable is skipped) |
| `0x29` — `SwingPortal` | Fly → Bird → Roll → Dart → Robot → Spider; return without the final Swing disable |

These values are recorded as raw enum values from the Android binary. Do not assign human-readable portal names until cross-checked against the exact 2.2081 `GameObjectType` enum and all relevant switch callers.

### Small but important state setters

- `PlayerObject::togglePlatformerMode(bool)` at `0x00722134` (8 bytes) writes its argument directly to byte flag `this+0xB40`. The `getCurrentXVelocity()` helper uses this same flag to choose between the normal speed product and the stored `+0xAC8` velocity. This is a verified connection between platformer-mode state and horizontal velocity selection.
- `PlayerObject::updatePlayerScale()` at `0x00729C40` (80 bytes) stops internal action type 6 through the action manager at `+0xC28`, then calls the object's virtual scale setters with the float at `+0x9C8` for both X and Y. This is the bridge between gameplay scale state and the engine's node scale.
- `PlayerObject::modeDidChange()` at `0x00726BFC` (36 bytes) calls `updatePlayerArt()` and `updateDashArt()`. It is a presentation refresh hook, not the central physics-state setter.
- `PlayerObject::updatePlayerFrame(int)` at `0x00727A68` clamps the player icon index to `0..0x1E5`, stores a nonzero selection at `+0x608`, loads the icon through GameManager, then replaces player, secondary, and glow sprite frames and updates sprite-extra content. This is clearly an asset/presentation responsibility for the Axmol adapter.
- `PlayerObject::updatePlayerShipFrame(int)` at `0x007284CC` clamps the ship index to `1..0xA9`, loads the ship icon, and updates ship, secondary, and glow frames. It is analogous presentation logic, not gameplay movement.

### Game-layer switch wrappers

The successful decompilations also identify:
- `GJBaseGameLayer::switchToSpiderMode` at `0x00959DC0` (108 bytes): invokes `PlayerObject::switchedToMode` with raw type `0x21`, processes the camera object, then enables Spider mode. The `noEffects` argument is selected from the camera object's field at `+0x404` when one is returned.
- `GJBaseGameLayer::switchToRobotMode` at `0x00959D54` (108 bytes): follows the same pattern with raw type `0x1B`, then enables Robot mode and propagates the same `+0x404` no-effects flag.

The decompiler's C-like parameter naming/order for these non-static member functions is unreliable; use the exact Geode 2.2081 prototypes and ARM64 register setup when writing wrappers.

## Port architecture consequence

Implement the mode transition as two explicit stages:
1. **Core transition:** destination GameObjectType, ordered disabling of incompatible modes, platformer flag, gravity/scale/velocity state, and any gameplay collision-state reset.
2. **Engine presentation:** icon/frame selection, glow/dash art, streaks, particles, fire animations, and sprite scaling.

Keep the exact disable-call order from `switchedToMode`; it is observable and may trigger cleanup in each individual mode toggle. Do not replace it with a set of independent parallel toggles.


### Portal enum mapping is now verified

The raw values above were cross-checked against the Geode 2.2081 `GameObjectType` enum in `bindings/include/Geode/Enums.hpp`: `ShipPortal=5`, `BallPortal=16`, `UfoPortal=19`, `WavePortal=26`, `RobotPortal=27`, `SpiderPortal=33`, and `SwingPortal=41`. The independent gameplay core now exposes these seven verified values as `PlayerPortalType`, while retaining the raw-`uint32_t` overload for unknown/future targets.
