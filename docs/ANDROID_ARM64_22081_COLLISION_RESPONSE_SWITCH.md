# Geometry Dash 2.2081 Android ARM64 — collision response switch map

Source: verified native research artifact from workflow run 50921834686,
file `physics-candidates.c.priority.c`. Function:
`GJBaseGameLayer::collisionCheckObjects`, ELF VA `0x0088b734`, size 4132 bytes.

This map records the original switch after the candidate gates. It is a routing
inventory, not a portable implementation of the called methods. Preserve the
original per-object vector order and every side effect/call order.

## Pre-switch routes

| Object type | Original route |
|---|---|
| `0`, `0x15` | Append to the first deferred per-frame vector immediately after skip flags; bypass activation, geometry, OBB and touch gates. |
| `2`, `0x2f` | Append to the distinct secondary vector only after geometry/OBB and `canTouchObject` pass. |
| `7` | Skip. |
| `0x27` | Explicit no-op case after the common candidate gates. |

## Post-gate response switch

| Type(s) | Exact original action family |
|---|---|
| `3` | Gravity flip to true; canBeActivatedByPlayer; update player portal position/last portal; flipGravity; shine; virtual activation; game event `0x32`. |
| `4` | Gravity flip to false; corresponding event `0x33`. |
| `5` | Mode-switch preamble then switchToFlyMode mode `5`; shine and activate. |
| `6` | Mode-switch preamble, set portal position, switchedToMode(6), modeDidChange, shine and activate. |
| `8`, `9`, `0x22`, `0x2c` | `bumpPlayer`. |
| `0x0a` | `gravBumpPlayer`. |
| `0x0b`, `0x0c`, `0x0d`, `0x1d`, `0x20`, `0x23`, `0x24`, `0x25`, `0x26`, `0x2b` | `playerTouchedRing`. |
| `0x0e` | Flip portal true, subject to layer gate and activation; event `0x35`. |
| `0x0f` | Flip portal false; event `0x36`. |
| `0x10` | Switch-to-roll-mode path. |
| `0x11` | Toggle player scale false; event `0x37`. |
| `0x12` | Toggle player scale true; event `0x38`. |
| `0x13` | SwitchToFlyMode mode `0x13`. |
| `0x14`, `0x2d` | `playerTouchedTrigger`. |
| `0x16` | Coin/pickup path, guarded by layer flag; virtual object action, deactivate/destroy, unique-coin check, optional pickupItem, event `0x3e`. |
| `0x17` | Toggle dual mode on; shine, deactivate, event `0x39`. |
| `0x18` | Toggle dual mode off; shine, deactivate, event `0x3a`. |
| `0x19` | `PlayerObject::collidedWithSlope(player, rect, object, false)`; refresh player bounds for remaining scan. |
| `0x1a` | Layer-gated SwitchToFlyMode mode `0x1a`. |
| `0x1b` | Switch-to-robot-mode path. |
| `0x1c` | Teleport path; event `0x3b`; refresh player bounds for remaining scan. |
| `0x1e` | Trigger-ID guarded spawn-trigger path; optional remap-key update for special object subtype; virtual trigger action; event `0x3f`; deactivate/destroy. |
| `0x1f` | Layer-gated triggered pickup/coin path; trigger-ID guard, virtual action, unique-coin check, optional pickupItem, event `0x3e`, deactivate/destroy. |
| `0x21` | Switch-to-spider-mode path. |
| `0x28` | `PlayerObject::touchedObject`. |
| `0x29` | Layer-gated SwitchToFlyMode mode `0x29`. |
| `0x2a` | Toggle gravity relative to current gravity; event `0x34`. |
| `0x2e` | `playerTouchedRing`, then refresh player bounds for remaining scan. |

Unlisted types fall through without a response in this switch.

## Ordering and integration constraints

- The two deferred vectors are separate; never merge or process them as a generic trigger list.
- `canBeActivatedByPlayer`, layer flags, trigger-ID storage, unique-coin checks,
  event forwarding, object activation/deactivation, and destruction are per-case
  semantics. A generic `TriggerDispatcher` cannot substitute for this switch.
- Some cases mutate player position, gravity, mode, velocity, event state, or object
  lifetime. The scan continues in original object order.
- The player collision rectangle is refreshed after the slope, teleport, and type
  `0x2e` paths via PlayerObject vtable slot `+0x520`; other ring cases do not share
  this exact refresh branch.
- Virtual object calls use different slots and argument lists. In particular, slot
  `+0x500` and slot `+0x5c0` must retain their distinct signatures and call order.
- This map does not resolve all derived-class overrides, manager ownership, event-map
  storage, or complete method ABIs. Do not call these functions by guessed casts.

## Current Falkana boundary

Falkana now has:
- the ordered broad-phase/chunk candidate query;
- scalar candidate filtering and separate first/secondary deferred-index outputs;
- accepted-only trigger decoding on the spatial path;
- a bounded reader for the verified GameObject scalar fields at offsets
  `+0x28a`, `+0x374`, `+0x388`, `+0x2e8`, and `+0x3ba`.

It still does not execute this complete response switch against a live native
BaseGameLayer. The missing work is the verified virtual-operation adapter,
player-state mutation/response bindings, effect-manager/event/trigger services,
secondary-pass body, and live gameplay integration.


## Newly resolved GJBaseGameLayer gravity-effect slot

The calls through `GJBaseGameLayer` vtable byte offset `+0x598` in the
gravity portal cases (object types 3 and 4) resolve against the primary
`GJBaseGameLayer` vtable:

- Vtable symbol: `_ZTV15GJBaseGameLayer`, ELF VA `0x01190200`.
- Primary address point: `0x01190210`.
- Address point + `0x598` resolves through the ELF relocation at
  `0x011907a8` to `GJBaseGameLayer::playGravityEffect(bool)`,
  ELF VA `0x0065b1f8`, size 4 bytes.
- The decompiled call sites pass `true` for gravity-flip-to-up and `false`
  for gravity-flip-to-down, before the corresponding `flipGravity` operation.

The compatibility header now records this separately as
`GJBaseGameLayerVSlot::PlayGravityEffect = 0x598`. It is not a
`GameObject` slot. The base identity is resolved; derived overrides and
the required layer/effect-manager lifetime are still not implemented.
