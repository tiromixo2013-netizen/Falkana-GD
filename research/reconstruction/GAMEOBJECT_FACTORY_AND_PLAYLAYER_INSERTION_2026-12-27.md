# GameObject factory and PlayLayer insertion recovery (2026-12-27)

## Extracted routines

All evidence below comes from the successful 180-function export artifact from workflow run `52024778005` (artifact `17942635017`).

- `GameObject::objectFromVector`, Ghidra VA `0x00754DB0`, 4,892 body bytes.
- `PlayLayer::addObject`, Ghidra VA `0x006CC428`, 3,016 body bytes.
- Both decompiled successfully to C. These are original-binary observations, not yet a semantic C++ port.

## GameObject::objectFromVector — observed factory path

The routine consumes two parallel vectors (serialized string fields and an auxiliary pointer/vector table), a `GJBaseGameLayer*`, and a boolean.

1. It checks the auxiliary record at field/slot `0x338` and the corresponding serialized numeric value. If the required auxiliary data is absent or the selector is zero, the routine can return null.
2. It reads the object ID from serialized field offset `0x8`, then applies explicit special-ID remapping before creation. The selected ID is passed to `GameObject::createWithKey`; the visual frame key is obtained through `ObjectToolbox::intKeyToFrame`.
3. It reads the position components from serialized fields at `0x10` and `0x18`, converts them to floats, and applies the binary's default/fallback values. It then initializes object type/state fields, Z layer, rotation, flips, custom scale, and many additional object properties.
4. It resolves group-parent data through `GJBaseGameLayer::loadGroupParentsFromString` when the layer and serialized group-parent string are present. It also calls `loadGroupsFromString`.
5. It applies object-specific settings including rotation constraints, start/user-coin special handling, HSV/custom color data, opacity/color-related values, and a large set of flags/IDs from the serialized field table.
6. It invokes object virtual initialization/update methods, then applies glow and color-sprite data before returning the created object.
7. Several paths intentionally return null; callers must not assume every serialized record yields a live GameObject.

The source uses many raw string-vector offsets (for example `0x10`, `0x18`, `0x100`, `0x148`, `0x158`, `0x200`, `0x338`, `0x400`, `0x408`, `0x4D8`, `0x4E0`, `0x890`, `0x8B8`, `0xAB8`, `0xDF0`, `0xF78`, `0xFD8`, `0xFF8`). These are serialized field-slot offsets in the decompiler's vector representation, not yet named schema fields. Do not hard-code them into a new C++ parser without mapping the field table and checking the corresponding auxiliary-vector slots.

## PlayLayer::addObject — observed insertion/registration path

The routine is not just a scene-graph add:
- Rejects null objects.
- Determines slope direction for virtual object type `0x19`; otherwise updates oriented-object state.
- Calls a virtual object update, reads its position, and updates the layer's maximum real X coordinate.
- Uses `GameObject::isSettingsObject` and object-type/flags to decide whether to perform the layer's scene insertion virtual call or set a sentinel field.
- Adds the object to the primary object `CCArray`, then calls `GJBaseGameLayer::addToGroups`.
- Updates object counters and active color channels; some object types are also inserted into secondary arrays (including type IDs `0x1E` and `0x1F`).
- Registers eligible objects in another tracked-object array based on flags and virtual predicates.
- Has substantial type-specific behavior:
  - Teleport portal handling creates and configures a paired front portal, copies transform/color/group-related state, and recursively registers it.
  - Some object IDs create auxiliary player/ball/portal or guide-art sprites and synchronize transforms, groups, Z-order, colors, and scale.
  - Speed objects are updated and inserted into the speed-object array when their predicates/flags permit.
- The routine therefore coordinates logical registration, groups, counters, color channels, special-object relationships, and scene insertion.

## Architecture implications for Falkana

The correct separation is a three-stage contract, not a direct replacement of `CCArray::addObject`:

1. **Engine-neutral object factory:** parse a validated serialized record and auxiliary data into typed GameObject state. Keep object IDs, field semantics, group IDs, transforms, color channels, special type state, and null/rejection conditions independent of Axmol.
2. **Gameplay registration:** reproduce the ordered layer bookkeeping (maximum X, groups, counters, color channels, special arrays, portal pairing, speed-object registration) without depending on a scene graph.
3. **Axmol presentation adapter:** attach/detach visual nodes, update transforms, create sprites/textures, and manage scene lifetime through Axmol-native types only.

The original uses Cocos collection ownership and scene APIs inside the same functions as gameplay logic. A Cocos-free port must replace these responsibilities explicitly; renaming Cocos types or wrapping the whole function in an adapter would preserve the dependency rather than remove it.

## Next work

- Build a verified serialized-field schema from the paired string/auxiliary-vector field table, including field names and default handling.
- Recover the exact `createWithKey` mapping and special-ID remaps against `ObjectToolbox`/Geode definitions.
- Split `PlayLayer::addObject` into registration callbacks and presentation callbacks, preserving exact ordering.
- Add fixtures for representative normal objects, settings objects, start positions, coins, portals, speed objects, group-parent data, custom scales, and invalid/missing auxiliary data.
- Only after these contracts are covered should the factory/registration code be connected to Axmol.

## Limitations

No complete field schema, full object-type table, C++ parity port, Axmol runtime wiring, APK, or device test is claimed. The exported C is evidence for reconstruction, not directly buildable game source.
