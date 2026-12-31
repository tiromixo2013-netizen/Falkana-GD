# PlayLayer coin path: HPP field mapping and Axmol-neutral ordering helper

Date: 2026-12-31
Branch: falkana-core

## HPP facts verified against generated Android64 bindings

- `GameObject.hpp` declares virtual `cocos2d::CCPoint getRealPosition()`.
- `EnhancedGameObject.hpp` declares `void updateUserCoin()` and has a field named `m_hasUniqueCoin`.
- `EffectGameObject.hpp` declares `int m_secretCoinID`.
- `GJBaseGameLayer.hpp` declares `bool hasUniqueCoin(EffectGameObject* object)`.
- `PlayLayer.hpp` declares both `m_coinArray` and a distinct `m_unk37c0`, each as `cocos2d::CCArray*`.

These declarations confirm class/API names, but generated HPP files do not by themselves prove each field's byte offset. The binary accesses at `this+0x596`, `this+0x6f0`, and `PlayLayer+0x37c0` remain separately recorded as binary offsets until a platform-specific layout/offset assertion confirms their exact member mapping.

## Original comparator behavior

The Android64 ELF's exported symbol `_Z12xCompRealPosPKvS0_` is at ELF virtual address `0x5c8574` (84 bytes). Direct disassembly confirms:
- arguments point to `GameObject*` slots;
- virtual call at vtable byte offset `0xc0` obtains `getRealPosition()`;
- the returned X float is converted by AArch64 `FCVTZS` to signed 32-bit integer (truncate toward zero);
- comparator returns the 32-bit subtraction of the two integer keys.

`GameObject::getRealPosition()` at `0x640c3c` reads double X/Y from object offsets `0x3a0` and `0x3a8`, converts both to float, and returns CCPoint.

## Implemented engine-neutral helper

Added `Core/Gd22RealPositionOrder.h`:
- `gd22RealPositionSortKey(float)`
- `gd22RealPositionXLess(float,float)`

This is the ordering-equivalent strict-weak-order predicate for `std::sort` over valid finite gameplay coordinates representable as int32. It deliberately compares integer keys, not raw floats, so e.g. 12.1 and 12.9 remain equivalent, and negative values truncate toward zero. It avoids reproducing signed-subtraction overflow in a C++ comparator.

Added `Core/tests/gd22_real_position_order_tests.cpp` and registered it in Core/CMakeLists.txt.

## Explicitly not done

- No production PlayLayer array replacement has been wired yet.
- No CCArray ownership conversion has been applied to this specific path.
- The binary's qsort comparator returns subtraction; using a strict less-than predicate in std::sort is ordering-equivalent only within the valid gameplay coordinate range and avoids undefined signed overflow.
- updateUserCoin's virtual particle color getter/setter identities and exact member offsets still require explicit mapping.
- Keep `m_coinArray` separate from `m_unk37c0` until call-site and layout evidence proves which collection each routine operates on.
