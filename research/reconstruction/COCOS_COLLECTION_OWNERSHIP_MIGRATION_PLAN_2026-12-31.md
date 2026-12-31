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

Prioritize the high-frequency `CCArray::addObject` sites. Trace the concrete arrays and element classes in the original decompiled export, correlate them with Geode HPP member offsets/type evidence, then migrate the first verified Axmol-owned collection using `ax::Vector`. Do not build a generic Cocos emulation layer.

## Explicit limits

- `ax::Vector<T>` is the correct direct container counterpart for ref-counted engine objects, but it is not a binary drop-in for legacy `CCArray`.
- `CCDictionary` needs its own API/ownership mapping; it is not solved by the Vector migration.
- This audit does not claim all GD gameplay logic is fully separated from Cocos.
- This document does not claim the Android build has completed.
