# GD 2.2081 Cocos Collection / Object Boundary — Evidence-Based Migration Plan

Date: 2026-12-31
Branch: `falkana-core`
Scope: `CCObject`, `CCArray`, and `CCDictionary` usage at the original GD 2.2081 ↔ Axmol boundary.

## Decision

Do not perform a global Cocos namespace replacement and do not expose Axmol container/refcount types to `Core`.

Keep the existing split:
- `Core`: engine-neutral gameplay data and algorithms.
- `EngineAdapter`: conversions, ownership bridges, scene/presentation integration.
- Axmol: the sole runtime engine.

Generated Geode HPP files remain ABI/signature evidence. They are not implementation bodies and must not be rewritten as if they were source.

## Binary evidence

The repository's `research/reconstruction/ORIGINAL_ENGINE_GAME_BOUNDARY_CALLGRAPH_REVIEW_2026-12-27.md` reports 35,137 call/reference edges from candidate game functions to Cocos candidate functions. The most frequent relevant calls include:
- `CCArray::addObject`: 6,331
- `CCArray::objectAtIndex`: 1,074
- `CCObject::release`: 694
- `CCObject::retain`: 655

These counts establish that collections and reference ownership are high-priority compatibility surfaces. They do not establish that Axmol types are ABI-compatible with Cocos types.

The decompiled gameplay export also shows:
- `CCArray::count` followed by `CCArray::objectAtIndex` in indexed iteration.
- `CCDictionary::objectForKey` in gameplay lookup paths.
- An object being sent through `CCObject::autorelease` before `CCDictionary::setObject`.

These are concrete semantic patterns to preserve. The decompiler's reconstructed types and variable names are not authoritative C++ declarations.

## Candidate mapping and restrictions

| Original surface | Candidate Axmol / C++ side | Required adapter behavior | Current decision |
|---|---|---|---|
| `CCObject` | `ax::Object` for Axmol-owned presentation objects; plain value types or explicit handles in Core | Preserve lifetime transitions; never reinterpret-cast or assume layout/vtable compatibility | Conceptual mapping only; not drop-in |
| `CCArray` | `ax::Vector<T*>` only for Axmol-owned ref-counted objects; `std::vector<T>` for engine-neutral values | Preserve indexed order, count, null behavior, retain/release timing, and mutation behavior | Not a blanket replacement |
| `CCDictionary` | `ax::Map<K,T*>` only for Axmol-owned ref-counted objects; STL map for engine-neutral values | Preserve key conversion, missing-key behavior, overwrite/removal lifetime, and iteration expectations | Not a blanket replacement |
| Cocos strings used as keys/values | `std::string` in Core, explicit conversion at boundary | Preserve encoding and key normalization exactly | Requires call-site inventory |

## Rules before migrating any call site

1. Classify each object as gameplay-owned, presentation-owned, or shared.
2. Record every create/retain/autorelease/release path for the target object.
3. Identify whether a collection owns its elements or merely stores borrowed pointers.
4. Preserve order and mutation semantics for arrays; do not replace indexed access with unordered storage.
5. Preserve dictionary key type and lookup/missing-key behavior.
6. Keep Cocos pointer types out of Core public headers.
7. Do not cast between Cocos and Axmol objects. Their layouts and vtables are not binary-compatible.
8. Add focused tests for ownership, removal, replacement, missing keys, and destruction before switching a production call site.

## Migration order

1. Build a call-site inventory for the highest-frequency array and object operations.
2. Trace the ownership of the concrete objects stored in each high-frequency array.
3. Implement a narrow adapter for one verified collection use case, not a generic compatibility clone.
4. Add lifecycle and behavioral tests.
5. Migrate one gameplay subsystem at a time and verify no original Cocos symbol remains in its linked dependency path.

## Explicitly not claimed

- This document does not claim that `CCArray` and `ax::Vector` are interchangeable.
- It does not claim that `CCDictionary` and `ax::Map` are interchangeable.
- It does not claim that original GD gameplay logic is fully separated from Cocos.
- It does not claim that the Android build has completed.

## Next concrete investigation

Start with the array operations because `CCArray::addObject` is the dominant observed edge. Trace the array fields and element classes in the original decompiled export, then correlate them with Geode HPP member offsets and vtable/type evidence. Only after identifying one specific ownership pattern should an Axmol adapter be implemented.
