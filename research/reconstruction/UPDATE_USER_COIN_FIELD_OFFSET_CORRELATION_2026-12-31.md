# updateUserCoin field-offset correlation addendum

Date: 2026-12-31
Target: Geometry Dash 2.2081 Android64

This note correlates binary offsets observed in `EnhancedGameObject::updateUserCoin` with generated Android64 Geode binding declarations. HPP declarations are layout evidence, but offsets are accepted only where the binary offset and the binding's offset-derived field naming/order support the match. The remaining ambiguous byte is not guessed.

## High-confidence field correlations

| Binary offset from `this` | HPP member | Evidence / confidence |
|---:|---|---|
| `+0x388` | `GameObject::m_objectType` | The GameObject field sequence places `m_objectType` immediately before `m_savedObjectType` and `m_unk390`; the latter name encodes offset 0x390, making the preceding 32-bit enum at 0x388. High confidence. |
| `+0x3f4` | `GameObject::m_objectID` | The HPP sequence and offset-derived names `m_unk3D8`, `m_unk3E8`, `m_unk3F8` place `m_targetColor` at 0x3f0 and `m_objectID` at 0x3f4. High confidence. Thus the binary condition `!= 0x8e` is an object-ID test, not a coin-ID test. |
| `+0x31c` | `GameObject::m_particleOffset` | The HPP declares `cocos2d::CCPoint m_particleOffset` in the particle member group; field order/offset-derived neighboring members align this point with 0x31c. High confidence. The binary writes (0,-19) to this particle offset. |
| `+0x596` | `EnhancedGameObject::m_hasUniqueCoin` | This bool is the final declared EnhancedGameObject field; the binary stores the `hasUniqueCoin` result at 0x596 and later returns on true. Strong correlation, pending a platform layout assertion before any direct struct access. |

## Still unresolved

- `+0x289`: the binary tests a byte and early-returns when nonzero. It lies in the inherited GameObject field region near the group/disable flags. The generated HPP ordering alone does not justify assigning a unique member name, so retain it as an unknown guard byte.
- The GameManager pointer read at `+0x1d8` is consistent with a game-layer pointer in the GameManager binding, but do not label it `m_playLayer` or `m_gameLayer` solely from the HPP member list without checking the actual offset. The hasUniqueCoin call receiver must be confirmed against its own instruction sequence.

## Reconstructed meaning of the known accesses

- `this+0x388`: object type passed to `createAndAddParticle`.
- `this+0x3f4`: object ID; special value `0x8e` suppresses particle color tint changes.
- `this+0x31c`: particle offset reset to (0,-19).
- `this+0x596`: cached unique-coin result.
- `this+0x289`: unknown early-return guard; do not rename.

No production port is made in this note. The Core implementation should use named semantic fields in an engine-neutral state structure, with the EngineAdapter responsible for actual Axmol particle creation and color operations. A binary-layout struct overlay is not an acceptable substitute for explicit conversion.
