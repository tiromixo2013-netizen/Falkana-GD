# GD 2.2081 Cocos Collection / Object Boundary — Axmol Migration Plan

Date: 2026-12-31
Branch: `falkana-core`
Pinned Axmol revision: `e0e8181770ff914e54ae33be61dab2595430303c`

## Decision

`ax::Vector<T>` is the direct practical Axmol counterpart to legacy `CCArray` when the stored elements are engine ref-counted objects. Use `std::vector<T>` for ordinary engine-neutral values (numbers, strings, plain structs).

This is a container/API migration, not binary or ABI compatibility. Do not reinterpret-cast Cocos objects to Axmol objects, and do not bulk-replace namespaces.

Keep the existing architecture:
- `Core`: engine-neutral gameplay data and algorithms.
- `EngineAdapter`: conversions and ownership bridges.
- Axmol: the sole runtime engine.

Generated Geode HPP files remain ABI/signature evidence, not implementation bodies.

## Pinned Axmol source verification

Verified against `axmol/base/Vector.h` at the pinned revision above:

- `ax::Vector<T>` has a compile-time ref-counted-type requirement (`tlx::is_ref_counted_v<T>`).
- `pushBack` and `insert` retain the inserted object.
- `popBack`, `eraseObject`, `erase`, `clear`, and destruction release removed/stored objects.
- Copy construction/assignment retain all copied elements; move operations transfer the underlying storage.
- `size`, `at`, `operator[]`, `front`, `back`, `contains`, `find`, and ordered iteration are available.
- `pushBack` and `insert` assert against null pointers.
- `eraseObject(object, removeAll=false)` removes only the first matching occurrence by default; pass `true` to remove all matching occurrences.

Axmol's ref-counted base in this pinned revision is `ax::Object`. Do not use the older `ax::Ref` name for this project.

Source: https://github.com/axmolengine/axmol/blob/e0e8181770ff914e54ae33be61dab2595430303c/axmol/base/Vector.h

## Binary evidence from GD

The repository's `research/reconstruction/ORIGINAL_ENGINE_GAME_BOUNDARY_CALLGRAPH_REVIEW_2026-12-27.md` reports 35,137 call/reference edges from candidate game functions to Cocos candidate functions. Relevant counts:
- `CCArray::addObject`: 6,331
- `CCArray::objectAtIndex`: 1,074
- `CCObject::release`: 694
- `CCObject::retain`: 655

The decompiled gameplay export also shows indexed `CCArray` iteration, `CCDictionary::objectForKey` lookups, and an autoreleased object passed to `CCDictionary::setObject`. These are concrete semantic patterns; reconstructed decompiler types are not authoritative declarations.

## First concrete collection traced: PlayLayer coin ordering

Source: `research/reconstruction/original-gameplay-core.decompiled.c`, function `PlayLayer::createObjectsFromSetupFinished()` (decompiled source section beginning at address label `006d7cb0`).

Evidence:
- The original function reads `PlayLayer + 0x37c0` as a `CCArray*`.
- During object construction, it checks each created object's vtable-dispatched type/mode value for `0x1f`; only those objects are appended to this array, and insertion is capped at three entries. The same object is also passed to the main `addObject(this, GameObject*)` path.
- `createObjectsFromSetupFinished()` checks `count()`, then directly accesses legacy CCArray internal storage and calls `qsort` on its pointer buffer, using `xCompRealPos` as comparator.
- It then indexes the first up-to-three entries with `objectAtIndex(i)`, casts each to `EnhancedGameObject*`, assigns `i + 1` at object offset `0x6f0`, and calls `EnhancedGameObject::updateUserCoin()`.
- At the end of the function, the original code calls `removeAllObjects()`, releases the CCArray itself, and clears the `PlayLayer + 0x37c0` pointer. This is explicit teardown evidence, but the excerpt does not yet show where/how the array was initially created.
- The matching generated Geode header `win64/Geode/binding/PlayLayer.hpp` identifies the field at this location as `cocos2d::CCArray* m_unk37c0`. The HPP name is still unknown/placeholder; the decompiled usage establishes a likely user-coin/ordered-enhanced-object role, but does not justify renaming the field yet.

Migration implication:
- This is a strong first candidate for `ax::Vector<EnhancedGameObject*>` **only after** the migrated `EnhancedGameObject` derives from `ax::Object` and ownership is traced.
- The legacy `qsort` against CCArray's private storage must not be carried over. Use Axmol Vector iterators with `std::sort(begin(), end(), comparator)` after recovering the exact `xCompRealPos` comparator semantics. The comparator definition is not yet present in the searched decompiled C file; its imported/function-pointer target still needs resolution.
- Preserve the null check on the collection, ordering, first-three-only insertion cap, first-three update behavior, and explicit teardown. Check duplicate-pointer behavior before using Axmol Vector, whose insertion asserts non-null.
- The original teardown explicitly empties the array before releasing the array object. The Axmol member would instead be a value member whose destructor/clear releases its elements; do not mechanically retain the legacy container-pointer teardown sequence.
- Do not convert this member by changing only its declared type: all writers, readers, initialization, cleanup, and the sort call must migrate together.

This is the first concrete typed collection identified from both decompiled use and Geode member inventory. It is not yet an implemented migration.

## Other observed collection candidates

- `GJBaseGameLayer + 0xe10`: the decompiled export repeatedly appends `GameObject*` values through `CCArray::addObject`, including objects created or cloned in the shown function, and later iterates the array as `GameObject*`. The Geode HPP has `GJBaseGameLayer::m_objects` as a `CCArray*`, but this excerpt alone does not prove that the +0xe10 offset is that field. Keep the offset-to-member association provisional until verified against the exact target ABI layout.
- `GJBaseGameLayer + 0x38a0`: a separate `CCArray::addObject` site for selected `GameObject*` modes; member identity and lifetime remain unverified.
- `PlayLayer + 0x3278`: used as a `CCDictionary*`; `allKeys()` returns a `CCArray*` of `CCString*`, then the function iterates keys and calls `objectForKey`. This is a separate dictionary/key conversion migration, not part of the first Vector conversion.

## Migration mapping

| Legacy GD surface | Axmol / C++ target | Notes |
|---|---|---|
| `CCArray*` storing Cocos-style ref-counted objects | `ax::Vector<AxmolObject*>` | Direct practical counterpart; preserve order and retain/release behavior. The elements must actually derive from `ax::Object`. |
| `CCArray*` storing plain values | `std::vector<T>` | No engine retain/release semantics. |
| `CCObject` | `ax::Object` only for objects actually migrated into Axmol's object model | Conceptual base-class counterpart, not layout/vtable compatible. Gameplay Core should prefer values/handles. |
| `CCDictionary*` | `ax::Map<K, AxmolObject*>` for Axmol-owned ref-counted objects, otherwise STL map | Requires a separate key, missing-value, iteration, and ownership audit. |
| Cocos strings | `std::string` in Core; explicit conversion at adapter boundary | Preserve encoding and key normalization. |

## Common CCArray operation mapping

| Legacy operation | Axmol Vector operation |
|---|---|
| `addObject(obj)` | `pushBack(obj)` |
| `insertObject(obj, index)` | `insert(index, obj)` |
| `removeObject(obj)` | `eraseObject(obj)` |
| `removeLastObject()` | `popBack()` |
| `removeAllObjects()` | `clear()` |
| `objectAtIndex(i)` | `at(i)` or `operator[](i)` |
| `count()` | `size()` |
| `containsObject(obj)` | `contains(obj)` |
| first / last | `front()` / `back()` |

Do not assume all edge cases match automatically: null insertion, duplicate entries, out-of-range access, mutation during iteration, and autorelease timing need call-site checks.

## Rules for each migrated collection

1. Determine the actual element class and verify it derives from `ax::Object` after migration.
2. Trace creation, autorelease, retain, release, and collection ownership.
3. Preserve element order and duplicate-pointer behavior.
4. Check whether null elements are possible; Axmol Vector asserts on null insertion.
5. Preserve removal cardinality: one duplicate vs all duplicates.
6. Keep Cocos types out of Core public headers.
7. Add tests for retain/release balance, copy/move, duplicates, null handling, and indexed iteration.

## Next concrete step

For the PlayLayer coin-order collection, locate the initialization of `+0x37c0`, recover the `xCompRealPos` comparator, and trace the lifetime of the selected `EnhancedGameObject` objects through the main `addObject` ownership path. Confirm whether `EnhancedGameObject` is migrated to derive from `ax::Object`; only then migrate the entire field and sort together to `ax::Vector<EnhancedGameObject*>` with tests. Do not create a generic Cocos emulation layer.

## Explicit limits

- `ax::Vector<T>` is the correct direct container counterpart for ref-counted engine objects, but it is not a binary drop-in for legacy `CCArray`.
- `CCDictionary` needs its own API/ownership mapping; it is not solved by the Vector migration.
- This audit does not claim all GD gameplay logic is fully separated from Cocos.
- This document does not claim the Android build has completed.
