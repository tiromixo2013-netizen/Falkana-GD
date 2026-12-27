# Geometry Dash 2.2081 object-record parser recovery (2026-12-27)

## Evidence

Source: `libcocos2dcpp.so` Ghidra export, workflow run `52024778005`, artifact `17942635017`.

Recovered routines:
- `PlayLayer::prepareCreateObjectsFromSetup` — `0x006D5B9C`
- `PlayLayer::processCreateObjectsFromSetup` — `0x006DD06C`
- `GameObject::objectFromVector` — `0x00754DB0`
- `LevelEditorLayer::addObjectFromVector` — `0x007709C0`

All four have successful Ghidra C output in the artifact. This report separates directly observed parser behavior from fields whose semantic names still need corroboration.

## Serialized object record grammar

`processCreateObjectsFromSetup` scans each object record for byte `0x2C` (comma) and alternates tokens as:

`field-id,value,field-id,value,...`

For every pair:
1. Convert the key token using `atoi` semantics.
2. Accept keys in the inclusive range 1..600.
3. Store the associated value string at that numeric slot in a 601-slot string vector.
4. Mark the same slot present in a parallel 601-slot pointer/presence vector.
5. If a key repeats, the later value overwrites the earlier slot.
6. If the final token is reached while the scanner expects a key but no comma follows it, the original toggle-based tokenizer reuses that same remaining token as the value for the parsed key. For example, the one-token string `1` produces field 1 with value `1`; this odd edge behavior is now preserved.
7. Out-of-range and non-numeric keys do not populate a slot.

The factory signature confirms the parallel inputs:
`GameObject::objectFromVector(std::vector<std::string>&, std::vector<void*>&, GJBaseGameLayer*, bool)`.

The parser does not treat commas as arbitrary text separators: they delimit alternating numeric field IDs and values. Empty values can be represented by adjacent delimiters, and presence must therefore be tracked separately from the string contents.

## Field IDs directly corroborated in the factory

The indexed string-vector offsets in `GameObject::objectFromVector` map to field IDs by dividing the byte offset by eight. The following are supported by the actual reads and subsequent object operations:

| Serialized field ID | Vector byte offset | Observed use |
|---:|---:|---|
| 1 | `0x008` | Object key/ID; remapped for special IDs before `GameObject::createWithKey` |
| 2 | `0x010` | X coordinate input |
| 3 | `0x018` | Y coordinate input |
| 4 | `0x020` | Boolean flip input |
| 5 | `0x028` | Boolean flip input |
| 6 | `0x030` | Rotation input |
| 20 | `0x0A0` | Geode property 20: `GameObject::m_editorLayer` (short) |
| 24 | `0x0C0` | Geode property 24: `GameObject::m_zLayer`; passed to `setCustomZLayer` |
| 25 | `0x0C8` | Geode property 25: `GameObject::m_zOrder`; copied to GameObject offset `0x458` |
| 33 | `0x108` | Input sent through a virtual setter; semantic name still unconfirmed |
| 57 | `0x1C8` | Geode property 57: group list; passed to `loadGroupsFromString` |
| 61 | `0x1E8` | Geode property 61: `GameObject::m_editorLayer2` (short) |
| 103 | `0x338` | Geode property 103: `GameObject::m_isHighDetail`; factory writes it to byte offset `0x4DB` |
| 128 | `0x400` | Geode property 128: `GameObject::m_scaleX` |
| 129 | `0x408` | Geode property 129: `GameObject::m_scaleY` |
| 155 | `0x4D8` | Geode property 155: `GameObject::m_mainColorKeyIndex` |
| 156 | `0x4E0` | Geode property 156: `GameObject::m_detailColorKeyIndex`

Do not infer field names for the remaining numeric keys solely from their raw offsets. The Geode 2.2081 Broma declarations provide the matching type/member vocabulary, while Android ARM64 reads/writes and constructor evidence must establish the exact layout mapping.

## Object factory and object-type handling

- The object ID is read from field 1 and passed through explicit remapping branches before `createWithKey`.
- The resulting object's runtime object ID/type is stored at GameObject offset `0x3F4`; the same offset is read by numerous GameObject predicates and by `PlayLayer::addObject`.
- Factory behavior is conditional on the presence/value of field 103 and the `param_4` mode flag. This condition changes a factory-initialized boolean/state byte; it must not be mistaken for a blanket “missing field means reject object” rule.
- The factory consumes the parallel presence vector to distinguish missing fields from fields whose string value is empty.
- It reads group and group-parent strings and calls `loadGroupsFromString` and `GJBaseGameLayer::loadGroupParentsFromString`.
- The parser/factory also reads many further fields for transforms, color, HSV, groups, custom scale, object flags and type-specific settings. Their names are intentionally left unmapped until the declaration/layout cross-check is complete.

## Incremental object creation behavior

- Pending records are held in PlayLayer's vector at `this + 0x37A8`; current index is at `this + 0x37CC`.
- Per-call work count is calculated from total records and a divisor based on `floor(total / 1000) + 10`, capped by a binary constant loaded from `0x006DDB0C`. The constant's numeric value remains to be extracted; do not replace this with a guessed batch cap.
- The loop creates each object through `objectFromVector`, then handles StartPos, particle object type `0x811`, object type `0x16` gating, color-channel IDs, and PlayLayer registration.
- Color-channel key indices are written to GameObject offsets `0x518` and `0x51C`. The Geode 2.2081 declaration order maps these exact offsets to `m_mainColorKeyIndex` and `m_detailColorKeyIndex` (properties 155 and 156), not to the separate `m_activeMainColorID` / `m_activeDetailColorID` fields. The corresponding PlayLayer allocator counter is at `this + 0x3A38`.
- The 601-slot parsing scratch vectors are temporary per-record structures; the durable gameplay state is the created GameObject and PlayLayer registration state.


## Factory-key remapping recovered from GameObject::objectFromVector

Before calling `GameObject::createWithKey`, the Android64 body remaps these serialized object IDs:

| Serialized ID | Factory key |
|---:|---:|
| `0x068` | `0x393` |
| `0x0DD` | `899` |
| `0x2A3` | `0x6C6` |
| `0x2A4` | `0x6C7` |
| `0x2A5` | `0x6C8` |
| `0x2CD`, `0x2CE` | `899` |
| `0x3F0` | `0x50C` |
| `0x7AC..0x7DB` | `0x7AC` |

All other IDs pass through unchanged. This mapping is now implemented as the engine-neutral `mapSerializedObjectIdToFactoryKey` function and covered by boundary tests for the remapped range.

## Engine-separation decision

The parser now lives in Falkana's engine-neutral gameplay namespace. It uses only standard C++ containers and strings; it includes no Cocos or Axmol headers and owns no scene objects.

The next factory stage should consume `ObjectRecordFields` and produce typed engine-neutral data. It must not call Cocos APIs or embed Cocos ref-counting. PlayLayer bookkeeping remains a gameplay service; Axmol is only responsible for presentation/scene attachment.

## Implemented in Falkana

- `include/falkana/gameplay/object_record_parser.hpp`
- `src/gameplay/object_record_parser.cpp`
- `tests/gameplay/object_record_parser_tests.cpp`
- `include/falkana/gameplay/game_object_record.hpp`
- `src/gameplay/game_object_record.cpp`
- `tests/gameplay/game_object_record_tests.cpp`
- CMake targets and CTest registration for both parser and typed projection
- `.github/workflows/validate-object-record-parser.yml`
- `.github/workflows/validate-game-object-record.yml`

The parser tests cover valid IDs, IDs 1..600 bounds, empty values, duplicate overwrite, invalid/out-of-range keys, atoi-style numeric prefixes, the original final-token edge case and empty records. A second engine-neutral projection now decodes the Geode-confirmed common fields (object ID, position, flips, rotation, editor layers, Z layer/order, group-parent state, groups, high-detail flag, scales, and main/detail color-key indices) into optional typed values without inventing defaults. The typed projection and factory-key remap tests also pass local strict C++17 compilation and execution.

A local strict C++17 compile using `-Wall -Wextra -Wpedantic -Werror` passed after correcting a formatting warning. GitHub Actions validation was also triggered; its final result must be checked separately.

## Not yet claimed

- A complete semantic map for all 600 possible serialized fields.
- The exact numeric value of the batch cap constant.
- A complete C++ `GameObject::objectFromVector` port.
- Full `PlayLayer::addObject` gameplay registration parity.
- Runtime launch or device validation of the reconstructed game.


## Expanded Geode-confirmed GameObject property projection

A second pass over the Android64 `GameObject::objectFromVector` body mapped further serialized IDs using the vector slot offset (`slot = byte_offset / 8`) and the 2.2081 Geode `GameObject` declarations. These mappings are included only where both the factory read/write and the named Geode property agree:

| Field ID | Geode member | Factory behavior |
|---:|---|---|
| 64 | `m_isDontFade` | Boolean copied to object state |
| 67 | `m_isDontEnter` | Boolean copied to object state |
| 108 | `m_linkedGroup` | Integer copied to object state |
| 121 | `m_isNoTouch` | Boolean copied to object state |
| 134 | `m_isPassable` | Boolean copied to object state |
| 135 | `m_isHide` | Boolean copied to object state |
| 136 | `m_isNonStickX` | Boolean copied to object state |
| 137 | `m_isIceBlock` | Boolean copied to object state |
| 193 | `m_isGripSlope` | Boolean copied to object state |
| 279 | `m_hasAreaParent` | Boolean copied to object state |
| 289 | `m_isNonStickY` | Boolean copied to object state |
| 343 | `m_enterChannel` | Integer narrowed by original short member storage |
| 356 | `m_isScaleStick` | Boolean copied to object state |
| 372 | `m_hasNoAudioScale` | Boolean copied to object state |
| 446 | `m_objectMaterial` | Integer narrowed by original short member storage |
| 495 | `m_isExtraSticky` | Boolean copied to object state |
| 496 | `m_isDontBoostY` | Boolean copied to object state |
| 497 | `m_customColorType` | Integer narrowed by original short member storage |
| 507 | `m_hasNoParticles` | Boolean copied to object state |
| 509 | `m_isDontBoostX` | Boolean copied to object state |

The typed projection retains these as optional values and does not apply constructor defaults. Narrowing/range validation remains a factory-stage responsibility; this projection is descriptive data only. Field 33 is still intentionally unnamed because the decompiled body routes it through a virtual setter and the exact serialized semantic is not yet proven. Fields 32 and 511 are also excluded from this pass rather than guessed.

The engine-neutral projection and regression test now include these additional properties. This is still not the complete 600-key object factory and does not yet implement sprite creation, object-specific subclasses, glow/color sprites, particle setup, or PlayLayer registration.


## PlayLayer::addObject logical registration recovery

The existing Ghidra export for `PlayLayer::addObject` at Android64 address `0x006CC428` was reviewed. Its stable gameplay bookkeeping was separated from scene/presentation work:

1. Reject a null object.
2. For class type `0x19`, determine slope direction; otherwise update oriented-object state.
3. Refresh object state and update the layer's maximum gameplay X from the object's world-space position.
4. Register the object in the base lookup unless it is a settings object and the original class-type-`0x14` gate excludes it. Object ID `0x80F` is an explicit exception to that class-type gate. The excluded path marks the object's internal index as `-1`.
5. Append to the layer's all-object collection and register group membership.
6. Object ID `0x64F` is also registered as an object counter.
7. Class types `0x1E` and `0x1F` are appended to the start-position collection.
8. Resolve the active main color; resolve the secondary color only when the object reports a secondary color.
9. Apply the special-object-array gate represented by the original object flags and virtual predicate.
10. Clear the run-mode object flag when the layer's corresponding mode is active.
11. Process generated presentation helpers (portal backs/fronts, guide art and related scene nodes) outside the logical registry.
12. A speed object is added to the speed-object collection only when its speed-registration flag is set; its speed modifier is updated first.

Implemented engine-neutral coordinator:
- `include/falkana/gameplay/play_layer_object_registration.hpp`
- `src/gameplay/play_layer_object_registration.cpp`
- `tests/gameplay/play_layer_object_registration_tests.cpp`

The coordinator stores opaque numeric handles in standard C++ vectors, not `CCArray`, Cocos objects, or Axmol nodes. Callback seams preserve the observed ordering for operations whose full object semantics or presentation implementation still need reconstruction. The portal/guide-art branch is intentionally delegated; it is not falsely represented as completed game logic. The source and test are wired into the main gameplay CMake target.

Validation status at report update:
- Expanded typed GameObject property workflow: passed (run `52028689200`).
- Full gameplay C++ Clang-Tidy/build/CTest workflow: still running (run `52028690089`).
- Do not treat the new PlayLayer registration test as CI-verified until that full run completes.

This registration coordinator is a first logical split of `PlayLayer::addObject`, not full parity. Remaining work includes recovering exact predicates feeding the callback inputs, all special object branches, object-specific factories, and Axmol presentation attachment.


## Original high-detail factory mode gate

A review of the tail of `GameObject::objectFromVector` confirms the exact `param_4` behavior: when serialized property 103 (`m_isHighDetail`) is present and nonzero, the factory returns null if `param_4` is true. If the property is absent or zero, this gate does not reject the object. If the property is true and `param_4` is false, object creation continues and the high-detail member is set.

Falkana now exposes this verified decision as `shouldCreateGameObjectRecord(fields, param4)`. The flag remains named `param4` because its higher-level semantic name has not been proven; no invented label such as “performance mode” is attached to it. Tests cover high-detail on/off against both values of the flag.


Precision note: the `PlayLayer::addObject` body calls a virtual object query at vtable offset `0x708` and compares its first float component against the layer's maximum-X field. Until that virtual method is conclusively named, Falkana calls the input `maximumXCandidate` rather than asserting it is the object's world-space position. This avoids baking an unverified interpretation into the engine-neutral API.


## Additional direct factory-field mappings

A fresh cross-check of the full Android64 `GameObject::objectFromVector` body against the Geode 2.2081 member declarations confirms three more direct property reads:

| Field ID | Geode member | Evidence in factory |
|---:|---|---|
| 96 | `m_hasNoGlow` | Field slot `0x300 / 8`; boolean copied to the object's no-glow flag |
| 116 | `m_hasNoEffects` | Field slot `0x3A0 / 8`; boolean copied to the object's no-effects flag |
| 511 | `m_hasExtendedCollision` | Field slot `0xFF8 / 8`; integer parsed and narrowed to the object's boolean/short storage |

These three properties have been added to the engine-neutral optional projection and regression tests. The projection continues to preserve absence separately from explicit zero.

Caution: the body also reads slots 19, 26, 32, 33, 41–48, 107, 120, 126, 131–132, 139, 142, 153–154, 157, 163, 167, 169, 171, 198, and 200. Those are deliberately not assigned descriptive member names in this pass because their exact mapping or transformation is not fully established by the available direct factory reads. Properties handled later by the virtual `customObjectSetup` call are not assumed to be direct factory assignments.


## GameObject color / HSV inputs

The factory body directly reads serialized fields 21–22 and 41–44. Geode 2.2081 declares `GameObject::m_baseColor` and `m_detailColor` as `GJSpriteColor*`; the `GJSpriteColor` definition identifies `m_colorID`, `m_hsv`, and `m_usesHSV`. The Android64 factory:
- Reads property 21 and property 22 as integer color IDs, clamps them to the supported upper bound 1100, and writes the IDs into the corresponding `GJSpriteColor::m_colorID` values when the normal color path is used.
- Uses property 41 as the base-HSV gate and property 43 as the base HSV string.
- Uses property 42 as the detail-HSV gate and property 44 as the detail HSV string.
- Parses the HSV strings with the game's `GameToolbox::hsvFromString` helper; non-default parsed values are applied to the relevant color object.

The typed projection now preserves:
- `baseColorId` / `detailColorId` (serialized color IDs, not pointers)
- `baseUsesHSV` / `detailUsesHSV`
- `baseHSV` / `detailHSV` (raw serialized strings, including explicit empty values)

The projection deliberately does not perform the color-ID override table used when property 19 is nonzero; the selector's semantic name and exact target-side color routing still need to be reconstructed. The factory stage must apply the original selector precedence, ID clamping, HSV parsing, and `GJSpriteColor` state construction. No Cocos color objects are introduced into Falkana's engine-neutral model.


## PlayLayer::addObject branch-order correction

The engine-neutral registration coordinator now preserves the original mutually exclusive collection branch: object ID `0x64F` is registered as an object counter; only the `else` branch checks class types `0x1E` and `0x1F` for the start-position collection. The previous coordinator used two independent checks, which could theoretically place an object in both collections. A regression case now covers the start-position branch separately.


The projection also preserves property 19 as `legacyColorSelector` without assigning it a speculative public member name. The factory uses this raw value as an alternate eight-entry color-ID lookup selector; its exact lookup constants are being exported from the Android64 image before the override path is implemented.


## Engine-neutral color assignment planner

Added `GameObjectColorSetupPlan` in:
- `include/falkana/gameplay/game_object_color_setup.hpp`
- `src/gameplay/game_object_color_setup.cpp`
- `tests/gameplay/game_object_color_setup_tests.cpp`

The planner preserves the recovered branch semantics without constructing `GJSpriteColor`, `CCSprite`, or Axmol objects:
- When property 19 is absent/zero, properties 21 and 22 independently set base/detail color IDs when their target exists. IDs at or below zero are skipped; IDs at/above 1101 clamp to 1101.
- When property 19 is nonzero and in 1..8, its lookup-table value overrides the regular properties. The detail target is preferred; the base target is fallback. A zero lookup entry performs no assignment; a negative nonzero entry is written as zero.
- A nonzero selector outside 1..8 performs no assignment and does not fall back to properties 21/22.

The eight lookup values are supplied as an argument and are not guessed. The new C++ source and tests are wired into the main gameplay target and CTest. Once the Ghidra export of `DAT_00fc3680` completes, the exact binary table can be passed into this planner and verified against the original.


A final branch-by-branch check caught one omitted remap in the first C++ table: serialized ID `0x2E7` also maps to factory key `899` in the original Android64 body. The mapping and regression test now include `0x2E7`; the original serialized ID remains separately available in the decoded record for post-factory special handling.


## Exact GameObject factory constants exported from Android64

A fresh Ghidra export (workflow run `52031529833`, artifact `17945225905`) recovered the eight 32-bit values at `0x00FC3680`, in selector order 1..8:

| Selector | Lookup value |
|---:|---:|
| 1 | 1005 |
| 2 | 1006 |
| 3 | 1 |
| 4 | 2 |
| 5 | 1007 |
| 6 | 3 |
| 7 | 4 |
| 8 | 1003 |

The values are now recorded as `kGameObjectLegacyColorSelectorLookup` in the engine-neutral factory color setup header, and the regression test uses the extracted table rather than synthetic values. The same export recovered `DAT_00756200 = 90.0f` and `DAT_00756208 = 0.0f`. In `GameObject::objectFromVector`, the first constant is the fallback for the second serialized position component when that field is absent; the second is added to a present second-component value. These constants are exposed as `kGameObjectFactoryDefaultY` and `kGameObjectFactoryYOffset`; the typed record projection still preserves field absence and does not silently apply factory defaults.

The first export exposed a formatting defect: the two new CSV files contained literal backslash-n sequences. The Ghidra exporter has been corrected to write real line endings. The underlying values above were also independently verified from the exported assembly and decompiled factory body, not inferred from the malformed CSV layout.


## Factory placement defaults and NaN handling

The Android64 `GameObject::objectFromVector` body at `0x00754DB0` confirms the placement branch:

- Serialized field 2 supplies X; when absent, X starts at 0.
- Serialized field 3 supplies Y plus `DAT_00756208`; when absent, Y uses `DAT_00756200`.
- The recovered constants are `DAT_00756200 = 90.0f` and `DAT_00756208 = 0.0f`.
- NaN X or Y values are normalized to 0 before the virtual position setter is called.
- Serialized fields 4 and 5 are parsed as booleans for the two flip flags; absent fields produce false.
- Serialized field 6 supplies rotation; absent rotation begins at 0. The later free-rotation quantization and special-object branches remain separate factory behavior and are not folded into this placement resolver.

Implemented as engine-neutral data in `game_object_factory_transform.hpp/.cpp` with tests for absent defaults, explicit negative/zero coordinates, flips, rotation, and NaN sanitization. No Cocos/Axmol type or scene object is constructed by this module.
