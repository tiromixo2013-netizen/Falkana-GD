# Particle Layer Routing and Object Guard Recovery (2026-12-31)

## Scope

This note records two additional field-level facts recovered from the Geometry Dash 2.2081 Android64 binary. It extends `GD_22081_PARTICLE_POOL_LIFECYCLE_RECOVERY_2026-12-31.md`; it does not claim the Axmol particle pool has been implemented.

Binary:
- `lib/arm64-v8a/libcocos2dcpp.so`
- ELF64 AArch64
- SHA-256: `dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7`

## GameManager active-layer pointers

`GameObject::createAndAddParticle` at ELF VA `0x644788` reads the pointer at `GameManager + 0x1D8` and calls `GJBaseGameLayer::createParticle` through it. The same method checks the GameObject byte at `+0x405` before creating the effect.

The active-layer interpretation is corroborated by `GameObject::claimParticle` at `0x6460BC` and `GameObject::unclaimParticle` at `0x641204`:
- When the editor flag at GameObject `+0x289` is clear, they read `GameManager + 0x1D8`.
- When the editor flag is set, they read `GameManager + 0x1E0`.

The Android64 generated `GameManager.hpp` declares these adjacent fields in this order:
- `PlayLayer* m_playLayer`
- `LevelEditorLayer* m_levelEditorLayer`
- `GJBaseGameLayer* m_gameLayer`

The observed offsets and call behavior identify:
- `GameManager + 0x1D8` = `m_gameLayer`
- `GameManager + 0x1E0` = `m_levelEditorLayer`

This means particle creation outside the editor uses the active gameplay base layer, while claim/unclaim routing switches to the editor layer when the editor flag is set. Do not hardwire every effect to PlayLayer: the binary explicitly uses the GJBaseGameLayer pointer.

## GameObject +0x405 guard

The Android64 `GameObject.hpp` declaration order around `m_objectID` is consistent with the binary offsets:
- `+0x3F4`: `m_objectID`
- `+0x3F8`: `m_unk3F8`
- `+0x3F9`: `m_intrinsicDontFade`
- `+0x3FA`: `m_ignoreEnter`
- `+0x3FB`: `m_ignoreFade`
- `+0x3FC`: `m_isSolidColorBlock`
- `+0x3FD`: `m_unk3FD`
- `+0x3FE`: `m_customSpriteColor`
- `+0x400`: `m_customColorType` (16-bit)
- `+0x402`: `m_isDontEnter`
- `+0x403`: `m_isDontFade`
- `+0x404`: `m_hasNoEffects`
- `+0x405`: `m_hasNoParticles`

Thus the byte tested by `createAndAddParticle` is `GameObject::m_hasNoParticles`, not a generic null guard. If true, particle creation is suppressed. This also explains why a semantically faithful adapter needs an explicit `hasNoParticles` input/decision.

## Adapter implications

1. Keep the existing opaque Core/backend boundary; do not add Cocos ABI or binary struct overlays.
2. Add a semantic `hasNoParticles` guard to the object-level particle request path.
3. Route gameplay requests through the active `GJBaseGameLayer` equivalent; route editor claim/unclaim through the editor layer when appropriate.
4. Preserve the layer-owned pool: key generation, per-key cache arrays, configured cap, prewarm-hidden state, claim/unclaim, active update and layer parenting are still required.
5. The current `AxmolCoinEffectAdapter` remains an orchestration adapter only. It is not yet a concrete pool or a complete particle lifecycle implementation.

## Evidence boundaries

The addresses and field accesses above are directly visible in the AArch64 disassembly. The field names are matched against the generated Android64 Geode bindings. The bindings provide declarations/layout evidence, not original implementation bodies. No binary struct overlay or ABI compatibility is implied.
