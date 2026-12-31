# PlayLayer user-coin ordering trace — 2026-12-31

## Verified source trace

Source: `research/reconstruction/original-gameplay-core.decompiled.c`, function `PlayLayer::createObjectsFromSetupFinished()` (decompiler lines 1435–1495 in the inspected revision).

The recovered routine performs these operations:

1. Checks `*(CCArray **)(this + 0x37c0)` for non-null and non-empty.
2. Calls C `qsort` on the CCArray's internal pointer storage:
   - element width: 8 bytes (pointer-sized on this 64-bit target)
   - count: the array's stored element count
   - comparator: `PTR_xCompRealPos_0132cc50`
3. Iterates the sorted array from index 0 while index < count and index < 3.
4. Casts each entry to `EnhancedGameObject*`.
5. Writes `index + 1` to object offset `0x6f0`.
6. Calls `EnhancedGameObject::updateUserCoin()`.

This proves the list is pointer-backed and that only the first three sorted entries receive the user-coin update in this routine. It does **not** prove the comparator's ordering direction or exact key.

## Header cross-check

The generated Android64 `PlayLayer.hpp` contains a field at the corresponding class-layout position named `m_unk37c0` with type `cocos2d::CCArray*`. The separate `m_coinArray` field is at a different offset and must not be conflated with this list.

## Comparator status

The decompiled routine references the comparator through the relocation-style symbol `PTR_xCompRealPos_0132cc50`. The comparator body is not present in the inspected decompiled C export, and repository code search finds no independent definition. The symbol name suggests a real-position comparator but is insufficient to infer ascending/descending order, tie-breaking, or null handling.

Do not implement a guessed comparator and do not migrate this field yet.

## Migration requirements once the comparator is recovered

- Recover the comparator function body and identify its exact compared fields and tie-break behavior.
- Confirm whether every entry is an `EnhancedGameObject` and whether nulls are possible.
- Preserve the original pointer ordering and first-three-only behavior.
- Replace direct CCArray-internal `qsort` access with an explicit sortable pointer sequence (likely `std::vector<EnhancedGameObject*>` at the engine-neutral Core boundary, or an Axmol-owned collection plus a temporary pointer view).
- Do not blindly use `ax::Vector` as the sorting buffer: its retain/release ownership semantics differ from the original raw CCArray pointer-storage manipulation and require lifecycle verification.
- Keep the generated Geode HPP immutable as ABI/layout evidence.

## Evidence

- `research/reconstruction/original-gameplay-core.decompiled.c`: `PlayLayer::createObjectsFromSetupFinished()`, qsort + first-three loop.
- Generated Android64 `PlayLayer.hpp`: `m_unk37c0` is a `cocos2d::CCArray*`; `m_coinArray` is a separate field.
- `research/reconstruction/gameplay-class-function-index.tsv`: `EnhancedGameObject::updateUserCoin` at `0x00752708`, status `OK`, size 320 bytes.

Status: trace confirmed; comparator body unavailable; no runtime code changed.
