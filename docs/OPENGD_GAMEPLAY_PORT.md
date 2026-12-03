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


## Updated gameplay reference audit (OpenGD Remastered 1.3.0)

A newer GPL-3.0 derivative was audited as an additional reference:
- Project: https://github.com/vi1wer/OpenGD-Remastered
- Revision: `9e793a9d5d489e5b5674c5c11ea247991bec71df`
- Release: 1.3.0, dated 2026-09-09
- Inspected sources: `GameObject.cpp`, `PlayerObject.cpp`, `PlayLayer.cpp`, `BaseGameLayer.cpp`, and `CHANGELOG.md`.

The 1.3.0 changelog reports additional slope / mini-wave physics work, letter blocks, dash fire, treasure-room and vault/shop features. Its README describes playable official-style levels and broader portals, orbs, pads, dual mode, triggers, practice mode, and collision fixes, while still documenting incomplete online/account parity and remaining gameplay limitations. These are reference-project claims, not claims that Falkana has implemented them.

### Added to Falkana core

- `Core/ObjectCollision.h/.cpp`: engine-independent collision geometry.
- Eligibility filtering for no-touch, pixel-art, decoration, special, letter-block, passable-decoration, and touch-trigger objects.
- Hitbox-to-world AABB calculation using signed scale, flip flags, rotation, and object position.
- Strict AABB overlap test.
- Slope Y-position helper following the audited Remastered implementation's piecewise geometry and hazard offset.
- Unit tests for eligibility, transformed bounds, 90-degree rotation, overlap edge behavior, and slope sampling.

### Not yet ported

The new module is a geometry primitive only. It does not yet implement player-vs-hazard collision response, slope landing / leaving, player inner-vs-outer hitbox rules, object-specific hitbox tables, portal activation ordering, letter-block gameplay effects, or the full PlayLayer collision pass. It is not connected to Axmol or the live game scene.

### License and provenance

OpenGD Remastered is GPL-3.0. The extracted behavior and any directly derived code must retain required notices and comply with GPL-3.0 when distributed. Do not copy its complete source tree or proprietary Geometry Dash resources into Falkana. Keep attribution and license obligations explicit for each derived subsystem.


## Collision-pass extraction (Remastered 1.3.0)

Reference review of `PlayLayer::checkCollisions` and `GameObject::resolveObjectHitbox` identified the order and geometry used for:
- hazard circles when a radius is configured, otherwise hazard AABB overlap;
- fallback hazard bounds when an object has no usable loaded bounds;
- touch-trigger activation only when both trigger and touch-trigger flags are true;
- solid-object overlap before dispatching to object response or slope response.

Falkana now has `Core/CollisionPass.h/.cpp` as an engine-independent query layer:
- circle-vs-rectangle contact using closest-point distance;
- hazard contact with radius-first, rectangle-fallback behavior;
- explicit hitbox-based hazard fallback and the reference 6x12 fallback rectangle;
- touch-trigger gating;
- solid-contact query.

The slope hazard offset was corrected to match the reference convention: floor-top slopes offset by -4, ceiling slopes by +4.

These functions only answer contact queries. They do not yet execute death handling, ground snapping, slope state transitions, ring/pad/portal callbacks, player-specific inner/outer collision response, section traversal, or the reference loop's event ordering. Those require the full gameplay scene and Axmol object adapters.


### Player collision volumes

The collision pass now also exposes the reference player's collision rectangles:
- normal outer bounds: 30 × 30, centered on player position;
- mini outer bounds: 18 × 18 (0.6 scale);
- inner bounds: 7.5 × 7.5, unchanged by the mini outer-bound scaling in the audited collision pass.

Unit tests cover both normal and mini dimensions and offsets. This remains a standalone calculation and is not yet fed by a live Axmol PlayerObject.


### Coin and portal collision envelopes (Remastered 1.3.0)

A focused audit of `PlayLayer::checkCollisions` in the Remastered reference established two distinct collision envelopes:

- Coins: use the loaded object bounds expanded by 6 units on every side; if no valid bounds exist, use a 44×44 rectangle centered on the coin.
- Mode / dual / mirror portals: use the loaded bounds expanded by 8 horizontally and 16 vertically; if no valid bounds exist, begin with a 40×100 rectangle centered on the portal, then apply the same expansion.
- The collision loop handles coins first, then letter blocks, then the early portal family, before ordinary trigger, hazard, and solid handling. Portal contact also checks whether that player has already activated the object before dispatching the portal action.

Falkana now exposes these two envelope calculations in `CollisionPass` with unit tests for loaded and fallback bounds. This is geometry extraction only: it does not yet perform coin pickup, player-specific activation bookkeeping, portal state changes, or reproduce the complete reference event loop. Values are sourced from GPL-3.0 OpenGD Remastered behavior; retain attribution and GPL obligations for derived work.


### Trigger dispatch and per-player activation ledger

Added TriggerDispatcher as an engine-independent dispatch policy. It separates the early mode/mirror/dual portal family, touch triggers, hazard/solid contact, and later gameplay interactions. Touch triggers dispatch only when their touch flag is enabled and remain continuous rather than one-shot. Mode/gravity/teleport portals, pads, rings, modifiers, size portals and collectibles are one-shot per player. Ordering is stable by collision stage and original scan order.

The audited reference loop handles coins and letter blocks first, then early mode/mirror/dual portals, touch triggers, hazard/solid collision, and remaining interactions such as gravity portals, pads, rings, modifiers and size portals. This helper models dispatch policy only; it does not invoke Axmol objects or implement the effects.

Activation identity uses an explicit `{objectId, playerId}` pair record, avoiding hash-only identity ambiguity. This ledger is still a standalone helper and must be connected to the live player/object activation lifecycle.


### Portal state transition helper

Added `Core/PortalTransition.h/.cpp` as an engine-independent state update layer for mode, gravity direction, mirror, dual state, mini size, and teleport destination. The player-mode enum now also reserves Swing as the eighth mode reported by the Remastered reference.

This helper changes data only. It does not call `PlayLayer::changeGameMode`, update Axmol player nodes, mirror level geometry, create the second player, apply teleport placement rules, or play portal visuals/audio. Swing movement and RobTop 2.2-specific behavior remain unverified. The transition helper must be wired into the live collision/scene adapter before these can be called functional in-game effects.
