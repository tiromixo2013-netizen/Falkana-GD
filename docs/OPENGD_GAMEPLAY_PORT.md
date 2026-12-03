# OpenGD gameplay extraction status

Reference project: https://github.com/Open-GD/OpenGD
Reference revision: `2a0e30793d86247ad5839a26a8f0ee586f9e84dd`
Reference source files:
- `Source/PlayerObject.h`
- `Source/PlayerObject.cpp`

OpenGD is GPL-3.0. This extracted implementation is derived from the referenced OpenGD player movement logic. Preserve GPL-3.0 notices and license obligations for this derived component and any distributed combined work.

## Implemented in Falkana

- `Core/PlayerMotionKernel.h/.cpp`: engine-independent vertical movement state and update.
- Cube/Robot/Spider shared ground-jump and gravity path.
- Ball gravity toggle and reduced jump impulse.
- Ship vertical acceleration, UFO tap impulse, and Wave velocity bounds.
- Mini size scaling, gravity direction, vertical speed caps, landing reset, and pad/ring-style propelling impulse.
- Core CI tests for Cube jump initialization, Ball gravity inversion, Ship thrust, and gravity-flip velocity transition.

## Fidelity boundary

The kernel mirrors the behavior in OpenGD's `PlayerObject::updateJump`, `flipGravity`, `hitGround`, and `propellPlayer` methods. It does not yet implement or claim:
- Player collision detection or hitbox compatibility.
- Ring/pad activation ordering and collision callbacks.
- Ship/UFO/Wave full animation and input presentation.
- Robot charged jump / Spider teleport behavior beyond the shared vertical movement path.
- Dual-player synchronization, platformer camera/input, slopes, portals, triggers, or level event timing.
- RobTop 2.2081 physics equivalence.

The original OpenGD implementation applies `updateJump(dt * 0.9f)` and then updates position using the resulting velocity. Falkana's host must preserve this call convention and establish the actual simulation tick from verified gameplay tests before integration.

## Next extraction targets

1. Object collision and hitbox data from `GameObject`.
2. Level object parsing and trigger dispatch from `BaseGameLayer` / `PlayLayer`.
3. Group movement and color/effect channels from `EffectManager` and related action classes.
4. Input, dual mode, portals, and gamemode transitions.
5. Axmol presentation adapters and resource mapping.

Do not bulk-enable the full OpenGD source tree: its current README states gameplay is unfinished and levels are not playable. Keep each extracted subsystem isolated and tested before wiring it into the Falkana app.
