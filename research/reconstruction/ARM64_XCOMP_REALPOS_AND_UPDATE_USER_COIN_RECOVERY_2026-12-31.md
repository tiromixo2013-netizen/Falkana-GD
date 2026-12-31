# ARM64 Recovery: xCompRealPos and EnhancedGameObject::updateUserCoin

Date: 2026-12-31
Binary: Geometry Dash Android64 `libcocos2dcpp.so`
Source Ghidra run: 52165604551
ELF SHA-256: `dda3752ab3a912fd2293561e157ecc98eca799056abd9223a331c1c514175df7`

## Address normalization

The earlier Ghidra database addresses use a +0x100000 image-base adjustment relative to the ELF virtual addresses in this binary. For example, Ghidra `0x00752708` maps to ELF `0x00652708`.

## 1. xCompRealPos — body recovered

The decompiled PlayLayer path references `PTR_xCompRealPos_0132cc50`. In the ARM64 ELF, the corresponding data pointer is at `0x122cc50` and resolves to code at `0x5c8574`, symbol `_Z12xCompRealPosPKvS0_`.

Assembly establishes the following exact behavior:
1. Treat each qsort argument as a pointer to a `GameObject*`.
2. Dereference both object pointers.
3. Invoke each object's virtual method at vtable byte offset `0xc0`.
4. This virtual method is `GameObject::getRealPosition()`, confirmed by the generated HPP declaration and implementation at ELF `0x640c3c`.
5. Convert each returned X float using AArch64 `FCVTZS` (signed integer conversion, truncating toward zero).
6. Return `int(xA) - int(xB)`.

Therefore the comparator sorts in ascending order by integer-truncated `getRealPosition().x`. It returns a signed difference, not a boolean. Distinct floating-point positions in the same truncated integer bucket compare equal. This is the comparator used by the PlayLayer qsort path; it is not `mIDCompSort`.

Readable reconstruction:

```cpp
int xCompRealPos(const void* lhs, const void* rhs) {
    auto* a = *static_cast<GameObject* const*>(lhs);
    auto* b = *static_cast<GameObject* const*>(rhs);
    const int ax = static_cast<int>(a->getRealPosition().x);
    const int bx = static_cast<int>(b->getRealPosition().x);
    return ax - bx;
}
```

## 2. EnhancedGameObject::updateUserCoin — body recovered

The Android64 HPP declares `void updateUserCoin();`. The machine-code body at ELF `0x652708` is now disassembled.

Observed behavior:
- Return immediately if byte `this + 0x289` is nonzero.
- Obtain the game-layer pointer through `GameManager::sharedState()` and a pointer field at `+0x1d8`.
- Call `GJBaseGameLayer::hasUniqueCoin(this)`.
- Store the boolean result at `this + 0x596`; return if true.
- Otherwise call `GameObject::createAndAddParticle` using the integer at `this + 0x388`, plist `coinEffect.plist`, tag `0`, and position type `2`.
- If the returned particle is non-null and the integer at `this + 0x3f4` is not `0x8e`, two getter/setter virtual-call pairs update 4-component color-like values. The first sets RGB to `(1,1,1)`; the second sets RGB to `(0.5,0.5,0.5)`. Each preserves the fourth component obtained by its corresponding getter. Exact virtual method names are deliberately left unresolved.
- On the non-unique-coin path, write `CCPoint(0,-19)` to `this + 0x31c`, whether or not the particle was created.

The helper `GJBaseGameLayer::hasUniqueCoin(EffectGameObject*)` was also disassembled at ELF `0x85a6c0`. It reads a coin index at `+0x6f0`, obtains a coin key, and consults `GameStatsManager::hasUserCoin` on the user-coin branch, while retaining separate level-mode and other coin-type branches.

## 3. Relationship to HPP and migration

- `GameObject.hpp` declares virtual `CCPoint getRealPosition()`; implementation reads double coordinates at `+0x3a0` and `+0x3a8`, converts them to float, and constructs a `CCPoint`.
- `EnhancedGameObject.hpp` declares `updateUserCoin()`.
- `PlayLayer.hpp` has distinct `m_coinArray` and `m_unk37c0` CCArray fields; do not conflate them.
- Preserve integer truncation and signed-difference comparator semantics when replacing qsort. Do not substitute a float comparator or the unrelated `mIDCompSort`.
- Keep offset-backed fields and unresolved particle virtual method names explicit until they are mapped to exact HPP layout and verified.

This report records recovered binary behavior; it does not claim the Axmol migration of these routines is implemented or tested.
