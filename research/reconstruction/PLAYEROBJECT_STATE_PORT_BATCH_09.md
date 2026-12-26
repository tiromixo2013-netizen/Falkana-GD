# PlayerObject state recovery — Batch 09

## Source and provenance

This batch ports three small, independently testable Geometry Dash 2.2081 methods from the manually verified reconstruction repository:

- Source: https://github.com/StarryDawn72/open-source-gd-project
- Version directory: `versions/2.2081`
- Source file: `PlayerObject.cpp`
- Source commit inspected: `1387a6b53dac079a8a131ea6d849b3e6fae23d2b`
- License: MIT (repository LICENSE)

The source project describes its complex reconstructions as manually verified by overriding the original function in-game. The exact source bodies used here are `updatePlayerForce`, `updateStaticForce`, and `updateStateVariables`.

## Cross-reference against the iArtie 2.2081 decompilation

The separate iArtie repository was also inspected at https://github.com/iArtie/GD-2.2081-Decompiled (commit `8e11e6ee9774a27d548955403c3b7aad63a593cb` for `PlayerObject.cpp`). Its `updateStateVariables` body independently confirms the ten decrementing state counters, the force-vector reset, and clearing the jump-pad bookkeeping map. Its header identifies that bookkeeping as `std::map<int, bool>`, which is why the Falkana port uses a map rather than a flat ID list.

That repository has no declared license in GitHub metadata. Its code was used only as a read-only cross-reference; no iArtie source was copied into Falkana. The implementation in this batch is derived from the separately MIT-licensed, manually verified reconstruction listed above.

## Cross-check against fresh Android ARM64 Ghidra run 48

The new APK analysis independently confirms the ported methods and resolves the raw state mapping:

- `updatePlayerForce`: Ghidra `0x00729028`, ELF VA `0x00629028`, successful decompilation. It sets byte `+0x92A`; writes vertical velocity at `+0x978`; when byte `+0xB40` is set, writes horizontal velocity at `+0xAC8` and sets byte `+0xB64`. This matches the typed force-state gates used by the port.
- `updateStaticForce`: Ghidra `0x007290A0`, ELF VA `0x006290A0`, successful decompilation. It confirms the zero-force reset branch, `ccpForAngle(rotation * radiansPerDegree)`, vector normalization, sideways swap from byte `+0x99B`, and delegation to `updatePlayerForce`.
- `updateStateVariables`: Ghidra `0x00732174`, ELF VA `0x00632174`, successful decompilation. It decrements ten 32-bit counters at `+0xB44`, `+0xB48`, `+0xB50`, `+0xB4C`, `+0xAAC`, `+0xAB4`, `+0xAB8`, `+0xABC`, `+0xAC0`, and `+0xB58`; clears the point at `+0xB5C`; and clears/reinitializes the `std::map<int,bool>` tree rooted at `+0xB68`.
- `resetStateVariables`: Ghidra `0x00732260`, ELF VA `0x00632260`, successful decompilation; same fields, reset to zero, with the same map clear/reinitialization.

The Ghidra output confirms that the map must be a map and not a vector of IDs. The current pure state struct retains field names for readability but intentionally does not claim a packed `PlayerObject` layout.

## What is ported

| GD 2.2081 method | Falkana port | Behavior retained |
|---|---|---|
| `PlayerObject::updatePlayerForce(CCPoint,bool)` | `PlayerObjectStatePort::updatePlayerForce` | uncaps velocity; additive/non-additive Y velocity; platformer X velocity and affected-by-forces flag |
| `PlayerObject::updateStaticForce(float,float,bool)` | `PlayerObjectStatePort::updateStaticForce` | Cocos-style float angle-to-vector conversion, normalization, sideways axis swap, additive force, zero-force reset branch |
| `PlayerObject::updateStateVariables()` | `PlayerObjectStatePort::updateStateVariables` | decrements all ten listed timers; clears force vector and active force IDs |

## Deliberate boundary

These ports use narrow state structs and do not claim the complete Android `PlayerObject` ABI or field offsets. They are not yet wired into the generic `PlayerState` or Axmol runtime. That integration must wait for matching 2.2081 ARM64 member-access evidence and exact class layout.

The much larger `PlayerObject::update(float)` remains unported: it contains mode-dependent physics, force timers, collisions, dash/time modifiers, and engine calls. We must recover its dependent methods and constants before replacing the current callback-based orchestration.

## Validation

A dedicated standalone test covers additive and non-additive force, platformer force state, sideways static force, zero-force reset, timer decrement, and collection clearing. CI results determine whether this batch is accepted.

## License

The source reconstruction is MIT-licensed. This port is derived from its 2.2081 method behavior; retain the upstream MIT notice when redistributing the derived work. The original source is credited above.
