# PlayLayer / EnhancedGameObject HPP and comparator evidence

Date: 2026-12-31
Target: Geometry Dash 2.2081 ARM64 gameplay reconstruction
Reference Ghidra artifact: run 52831739957, artifact 18275596011
Generated bindings artifact: run 52867355578 / 52867326396

## Confirmed HPP declarations

The generated Geode bindings contain Android64 and Win64 headers for:
- `PlayLayer.hpp`
- `EnhancedGameObject.hpp`
- `GameObject.hpp`
- `GJBaseGameLayer.hpp`

In Android64 `PlayLayer.hpp`:
- `m_coinArray` is a `cocos2d::CCArray*` field at the declaration around line 1210.
- `m_unk37c0` is a separate `cocos2d::CCArray*` field around line 1236.
- Therefore the previously inspected `this + 0x37c0` collection must not be relabeled as `m_coinArray` without new evidence.

In Android64 and Win64 `EnhancedGameObject.hpp`, the declaration `void updateUserCoin();` exists. This confirms the class-level API/signature only; generated HPP does not provide the function body.

## Comparator evidence recovered from Ghidra

The previous targeted Ghidra artifact contains:
- `0x009547dc_mIDCompSort_decompile.c`
- `0x009547dc_mIDCompSort.asm.txt`
- `0x00995d80_sortSectionVector_decompile.c`
- `0x00995d80_sortSectionVector.asm.txt`

The recovered `mIDCompSort(GameObject* const&, GameObject* const&)` body is:

```cpp
bool mIDCompSort(GameObject **a, GameObject **b) {
    return *(uint *)(*a + 900) < *(uint *)(*b + 900);
}
```

Assembly confirms the compared field offset is `0x384` (900 decimal). `GJBaseGameLayer::sortSectionVector` calls this comparator for GameObject and EffectGameObject vectors, then writes per-element indices at offset `0x270`.

**Important:** this is the group/object-ID comparator, not the `xCompRealPos` comparator referenced by the separate PlayLayer coin-related path. Do not substitute it for `xCompRealPos`.

## Still unresolved

- The body and exact ordering semantics of `xCompRealPos` are not present in the currently inspected targeted artifact.
- The body of `EnhancedGameObject::updateUserCoin` is not present in that artifact either. Its HPP signature and symbol inventory entry at `0x00752708` are known, but that is not enough to recreate behavior.
- No `std::sort`/Axmol migration should be committed for the unresolved path until the original comparator and update routine are recovered and validated.

## Migration guidance

Keep the generated Geode headers immutable as ABI/layout evidence. Convert Cocos collection and object semantics at the existing EngineAdapter boundary. Keep Core engine-neutral. The confirmed `mIDCompSort` can be implemented as a distinct, separately tested comparator only in the context where its `0x384` field has been mapped to a verified GameObject member; it is not evidence for the PlayLayer `xCompRealPos` ordering.
