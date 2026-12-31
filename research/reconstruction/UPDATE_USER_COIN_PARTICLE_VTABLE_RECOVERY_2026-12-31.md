# ARM64 recovery addendum: updateUserCoin particle virtual methods

Date: 2026-12-31
Binary: Android64 Geometry Dash 2.2081 `libcocos2dcpp.so`
SHA-256: `dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7`

## Exact virtual method names recovered

The prior instruction-level trace of `EnhancedGameObject::updateUserCoin()` identified four virtual calls on the returned `cocos2d::CCParticleSystemQuad*` but left their names unresolved. The class vtable and ELF dynamic relocation table now resolve them.

- Vtable symbol: `_ZTVN7cocos2d20CCParticleSystemQuadE`
- Vtable address: `0x1217250`
- Vtable size: 1696 bytes
- Object vptr points at the vtable address point (symbol + 0x10).
- The call sites in `updateUserCoin` use byte offsets from that address point.

| vtable byte offset | Resolved method | ELF target |
|---:|---|---:|
| `0x538` | `cocos2d::CCParticleSystem::getStartColor()` | `0xafd2d0` |
| `0x540` | `cocos2d::CCParticleSystem::setStartColor(cocos2d::_ccColor4F const&)` | `0xafd2d8` |
| `0x558` | `cocos2d::CCParticleSystem::getEndColor()` | `0xafd300` |
| `0x560` | `cocos2d::CCParticleSystem::setEndColor(cocos2d::_ccColor4F const&)` | `0xafd308` |

These addresses are supported by `readelf -Ws` symbol records and `readelf -rW` AArch64 relative relocations at vtable slots `0x1217798`, `0x12177a0`, `0x12177b8`, and `0x12177c0`.

## Exact behavior after the particle is created

When the particle is non-null and the object's integer at `this+0x3f4` is not `0x8e`:

1. Read start color, preserve its alpha component, set RGB to `(1,1,1)`, then call `setStartColor`.
2. Read end color, preserve its alpha component, set RGB to `(0.5,0.5,0.5)`, then call `setEndColor`.

This confirms the earlier “two color-like getter/setter pairs” interpretation and resolves their exact method identities. The separate position write `CCPoint(0,-19)` to `this+0x31c` still occurs on the non-unique-coin path regardless of whether particle creation succeeded or the `0x8e` color condition was met.

## Readable reconstruction (offset-backed fields intentionally remain unnamed)

```cpp
void EnhancedGameObject::updateUserCoin_reconstructed() {
    if (*reinterpret_cast<const std::uint8_t*>(this + 0x289))
        return;

    auto* baseLayer = GameManager::sharedState()->m_playLayer;
    const bool unique = baseLayer->hasUniqueCoin(
        static_cast<EffectGameObject*>(this));
    *reinterpret_cast<bool*>(this + 0x596) = unique;
    if (unique)
        return;

    auto* particle = createAndAddParticle(
        *reinterpret_cast<const int*>(this + 0x388),
        "coinEffect.plist", 0, /* raw position-type value */ 2);

    if (particle &&
        *reinterpret_cast<const int*>(this + 0x3f4) != 0x8e) {
        auto start = particle->getStartColor();
        particle->setStartColor({1.f, 1.f, 1.f, start.a});

        auto end = particle->getEndColor();
        particle->setEndColor({0.5f, 0.5f, 0.5f, end.a});
    }

    *reinterpret_cast<cocos2d::CCPoint*>(this + 0x31c) =
        cocos2d::CCPoint(0.f, -19.f);
}
```

The pseudocode above is explanatory, not a compilable port: `this + offset` is intentionally schematic; `GameManager` member naming and enum spelling must be checked against exact source headers before implementation. The machine code passes integer `2` as the position-type argument; do not substitute an enum name until its numeric mapping is verified.

## Remaining work

- Map `this+0x289`, `+0x596`, `+0x388`, `+0x3f4`, and `+0x31c` to verified members/layout offsets for the Android64 target.
- Confirm the exact field represented by the GameManager pointer at `+0x1d8`.
- Keep the Core port independent of Cocos types; use an EngineAdapter interface for particle creation and start/end color operations.
- Do not modify the PlayLayer collection until the qsort caller's object type, ownership, and collection lifecycle are fully established.
