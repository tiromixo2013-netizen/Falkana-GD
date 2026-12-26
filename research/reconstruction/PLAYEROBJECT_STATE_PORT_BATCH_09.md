# PlayerObject state recovery — Batch 09

## Source and provenance

This batch ports three small, independently testable Geometry Dash 2.2081 methods from the manually verified reconstruction repository:

- Source: https://github.com/StarryDawn72/open-source-gd-project
- Version directory: `versions/2.2081`
- Source file: `PlayerObject.cpp`
- Source commit inspected: `1387a6b53dac079a8a131ea6d849b3e6fae23d2b`
- License: MIT (repository LICENSE)

The source project describes its complex reconstructions as manually verified by overriding the original function in-game. The exact source bodies used here are `updatePlayerForce`, `updateStaticForce`, and `updateStateVariables`.

## What is ported

| GD 2.2081 method | Falkana port | Behavior retained |
|---|---|---|
| `PlayerObject::updatePlayerForce(CCPoint,bool)` | `PlayerObjectStatePort::updatePlayerForce` | uncaps velocity; additive/non-additive Y velocity; platformer X velocity and affected-by-forces flag |
| `PlayerObject::updateStaticForce(float,float,bool)` | `PlayerObjectStatePort::updateStaticForce` | angle-to-vector conversion, normalization, sideways axis swap, additive force, zero-force reset branch |
| `PlayerObject::updateStateVariables()` | `PlayerObjectStatePort::updateStateVariables` | decrements all ten listed timers; clears force vector and active force IDs |

## Deliberate boundary

These ports use narrow state structs and do not claim the complete Android `PlayerObject` ABI or field offsets. They are not yet wired into the generic `PlayerState` or Axmol runtime. That integration must wait for matching 2.2081 ARM64 member-access evidence and exact class layout.

The much larger `PlayerObject::update(float)` remains unported: it contains mode-dependent physics, force timers, collisions, dash/time modifiers, and engine calls. We must recover its dependent methods and constants before replacing the current callback-based orchestration.

## Validation

A dedicated standalone test covers additive and non-additive force, platformer force state, sideways static force, zero-force reset, timer decrement, and collection clearing. CI results determine whether this batch is accepted.

## License

The source reconstruction is MIT-licensed. This port is derived from its 2.2081 method behavior; retain the upstream MIT notice when redistributing the derived work. The original source is credited above.
