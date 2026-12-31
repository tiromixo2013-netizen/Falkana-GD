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

## First concrete collection behavior traced: PlayLayer user-coin ordering

Evidence comes from two independent 2.2081 sources and must not be conflated across ABIs:

1. In this repository's `research/reconstruction/original-gameplay-core.decompiled.c`, the Android64-style decompilation of `PlayLayer::createObjectsFromSetupFinished()` (address label `006d7cb0`) uses `PlayLayer + 0x37c0` as a `CCArray*`. During object construction, objects whose dispatched type value is `0x1f` are appended to that array, capped at three. The function sorts the array's raw pointer buffer with `qsort` and `xCompRealPos`, then takes up to three entries, writes `i + 1` at object offset `0x6f0`, and calls `EnhancedGameObject::updateUserCoin()`. It later calls `removeAllObjects()`, releases the array object, and nulls the `+0x37c0` field.
2. The independent `iArtie/GD-2.2081-Decompiled` 2.2081 source reconstructs the same routine using the named field `PlayLayer::m_coinArray`, confirms the insertion cap for `GameObjectType::UserCoin`, confirms `updateUserCoin()`, and shows initialization as `CCArray::create()` followed by an explicit `retain()`, with `removeAllObjects()`, `release()`, and nulling at teardown. Its source/header are useful semantic corroboration, but are not proof that its field offset matches this repository's Android64 binary.

Important ABI caution: the generated Geode `PlayLayer.hpp` inventory contains both `m_coinArray` and a separate `m_unk37c0` field in its member list (in both generated platform headers). Therefore the `+0x37c0` Android decompilation must **not** be assigned the `m_coinArray` name yet. The field-to-symbol offset mapping remains unresolved. Treat the user-coin behavior as proven for the routine, but the precise field identity in this Android64 dump as provisional until the class layout is correlated byte-for-byte.

Migration implication:
- The user-coin list is a strong behavioral candidate for `ax::Vector<GameObject*>` only after its exact Android field identity is resolved and the migrated `GameObject` hierarchy derives from `ax::Object`.
- The legacy `qsort` against CCArray's private storage must not be carried over. Use Axmol Vector iterators with `std::sort(begin(), end(), comparator)` after recovering the exact `xCompRealPos` comparator semantics. A separate symbol inventory gives the mangled comparator name `xCompRealPos(void const*, void const*)` and address `0x6b050` in its target binary, but the comparator body/ordering rule has not yet been recovered.
- Preserve the null check on the collection, ordering, first-three-only insertion cap, first-three update behavior, and explicit teardown. Check duplicate-pointer behavior before using Axmol Vector, whose insertion asserts non-null.
- The independent Windows reconstruction shows `CCArray::create()` plus an explicit `retain()` and later `removeAllObjects()` / `release()` / null. That pointer ownership must be translated deliberately; a value-member `ax::Vector` has different container-object lifetime semantics.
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

Resolve the Android64 `PlayLayer` member offset against the generated HPP layout (the two sources disagree on field identity), recover the `xCompRealPos` comparator body, and trace object ownership through the main `addObject` path. Confirm whether the migrated object hierarchy derives from `ax::Object`; only then migrate the user-coin list and sort together to `ax::Vector<GameObject*>` with tests. Do not create a generic Cocos emulation layer.

## Explicit limits

- `ax::Vector<T>` is the correct direct container counterpart for ref-counted engine objects, but it is not a binary drop-in for legacy `CCArray`.
- `CCDictionary` needs its own API/ownership mapping; it is not solved by the Vector migration.
- This audit does not claim all GD gameplay logic is fully separated from Cocos.
- This document does not claim the Android build has completed.
