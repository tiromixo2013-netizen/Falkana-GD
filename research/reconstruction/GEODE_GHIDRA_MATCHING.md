# Geode 2.2081 ↔ Ghidra cross-reference

Workflow: `.github/workflows/match-geode-ghidra.yml`

The workflow checks out the pinned Geode Broma definitions and Falkana's extracted Ghidra function index, then generates:
- `geode_class_inheritance.csv`: Broma class inheritance declarations.
- `geode_method_ghidra_matches.csv`: method prototypes cross-referenced to Ghidra by class/name, with a name-only fallback clearly marked.
- `geode_member_declarations.csv`: member declaration evidence.
- `MATCH_SUMMARY.txt`: counts and interpretation limits.

A match is not ABI proof. We must still validate overloads, calling convention, exact Android ARM64 address, structure offsets, and implementation against the APK's ELF/disassembly.

The 2.2081 Broma set primarily provides declarations and non-Android platform addresses. Its Android padding annotations are layout hints only; never treat them as function addresses. The implementation bodies continue to come from the original library's disassembly.

## First automated cross-reference result

Workflow run: https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51821745754

Pinned Geode revision: `3cb8b7f7e1a699f6862bf1b2a4f7c0dfd66188aa`

- 608 Broma classes parsed.
- 8,940 method declarations parsed.
- 6,354 member declarations captured as reference evidence.
- 1,596 exact class-and-method name matches against the Ghidra inventory.
- 1,482 additional name-only matches where the owner could not be resolved from the Ghidra signature.
- 5,862 declarations remain unmatched.
- 1,168 declarations have multiple Ghidra candidates and require overload/ABI disambiguation.
- 1,342 declarations belong to the selected core gameplay classes.

Core declaration counts:
- `GJBaseGameLayer`: 440
- `GameManager`: 200
- `PlayerObject`: 229
- `GameObject`: 257
- `PlayLayer`: 131
- `EffectGameObject`: 31
- `EndLevelLayer`: 31
- `CheckpointGameObject`: 13
- `LevelSettingsObject`: 7
- `PlayerCheckpoint`: 3

Artifact: [geode-ghidra-cross-reference-2.2081](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51821745754/artifacts/17862291895)

These counts describe parsed declarations and name-level matches, not completed C++ implementations. The next stage is to resolve overloads using parameter types/counts, validate field layout and inheritance against ARM64 evidence, then generate Falkana-owned declarations for the core classes.


## Overload-disambiguation pass

Workflow run: https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51822617013

The matcher now splits nested C++ parameter lists safely and compares Broma parameter count with the Ghidra prototype arity. It emits:
- `parameter_count` for every Broma declaration.
- `arity_match_count` and `arity_match_entries` for candidate Ghidra functions.
- `core_gameplay_focus.csv` for key movement/update/collision methods.

Latest CI result:
- 2,863 declarations have at least one same-arity Ghidra candidate.
- The overall name-match counts remain 1,596 class+name and 1,482 name-only.
- 1,168 declarations still have multiple candidates before arity filtering.
- 0 Broma declarations carry Android numeric method addresses.

Artifact: [geode-ghidra-cross-reference-2.2081](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51822617013/artifacts/17863525272)

Same arity is only an overload filter. It does not establish exact parameter types, Android ABI, field offsets, or implementation equivalence. The next pass must compare normalized parameter types and inspect the ARM64 bodies before emitting any class declaration as ABI-validated.


## Focused gameplay function evidence

The successful focused-report workflow is [run 51822673570](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51822673570), artifact [17862634392](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51822673570/artifacts/17862634392).

Selected same-arity candidates from the report:
- `PlayerObject::updateMove(float)` → Ghidra entry `0x0072B290`; subtract the known Ghidra image bias `0x100000` to obtain ELF VA `0x0062B290`.
- `PlayerObject::updateJump(float)` → `0x00734C40` (ELF VA `0x00634C40`).
- `PlayerObject::doReversePlayer(bool)` → `0x0072A2C4` (ELF VA `0x0062A2C4`).
- `PlayerObject::getCurrentXVelocity()` → `0x00722B1C` (ELF VA `0x00622B1C`).
- `PlayerObject::collidedWithObject` has two Broma overloads (2 and 4 explicit parameters), each narrowed to one same-arity candidate: `0x00738880` and `0x007387C4`.
- `GJBaseGameLayer::checkCollisions` → `0x00994970` (ELF VA `0x00894970`).
- `GJBaseGameLayer::playerTouchedObject` → `0x009877E0` (ELF VA `0x008877E0`).
- `PlayLayer::incrementJumps` → `0x006D0AA4` (ELF VA `0x005D0AA4`).

Important: some same-name matches fall back to name-only when Ghidra does not expose a recoverable owner. The workflow now labels `match_kind` in the focused output; only class+name matches are candidates for class-specific declarations, and even those still require type/layout validation. The next implementation slice is to validate the PlayerObject and collision prototypes against raw ARM64 disassembly, then generate narrow Falkana-owned headers and compile them against the Axmol compatibility facade.


## Exact Android ARM64 prototype recovery

The generator `tools/reconstruction/generate_verified_android_api.py` now reads the Android-linked Broma declarations (including `depends(...)` annotations) and compares normalized parameter types against Ghidra's ARM64 function prototypes. It only accepts a unique exact class/name/parameter-type match. It deliberately does not infer return types from Ghidra's often-undefined decompiler type, and it excludes unsupported aggregate-by-value signatures from callable typedef generation.

Successful CI run: [51823763499](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51823763499), artifact [17862029864](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51823763499/artifacts/17862029864).

- Android-linked core declarations inspected: 1,318.
- Unique exact parameter-type matches: 956.
- Callable scalar/class-pointer prototype aliases emitted: 769.
- Generated header passed a C++17 syntax-only compile.
- Example: `PlayerObject::updateMove(PlayerObject*, float)` → ELF VA `0x0062B290`.
- Example: `GJBaseGameLayer::checkCollisions(GJBaseGameLayer*, PlayerObject*, float, bool)` → ELF VA `0x00894970`.
- Example: `GJBaseGameLayer::playerTouchedObject(GJBaseGameLayer*, PlayerObject*, GameObject*)` → ELF VA `0x008877E0`.

The workflow is being extended to commit the generated prototype header and its evidence CSV into Falkana's source tree. These are ABI prototype references only: they do not supply method bodies, object layouts, or a working GD runtime. Exact offsets and layouts remain a separate reconstruction task.


### Generated source files published

The publishing workflow completed successfully in [run 51823861122](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51823861122). It committed the generated files to the branch in commit `c8b8bc4`:

- `include/falkana/recovered/android64_verified_api.hpp` — 769 callable prototype aliases with original-library ELF VA metadata.
- `research/reconstruction/generated/android64_prototype_evidence.csv` — full evidence rows for the 1,318 Android-linked core declarations inspected.

The generated header passed the C++17 syntax-only compile in CI. Artifact: [geode-ghidra-cross-reference-2.2081](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51823861122/artifacts/17863910640).

These aliases are not yet used to call the original library and are not a replacement implementation. Next, validate object member offsets/layouts from Android constructors, destructors, vtables, and raw ARM64 accesses, then implement the selected method bodies against Axmol.


## Android ARM64 member-offset evidence pass

The workflow now parses the preserved original Ghidra C output and records explicit casted loads/stores relative to typed `this` and pointer parameters. It does not invent field names and labels untyped byte-index expressions separately.

Successful run: [51824062567](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51824062567), artifact [17863052253](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51824062567/artifacts/17863052253). The generated evidence was committed in `ebfcfaf`.

- 31 decompiled function blocks contained recognized pointers to selected gameplay classes.
- 524 distinct class/offset/access-width evidence rows were collected.
- `PlayerObject`: 124 offset/width observations.
- `GameObject`: 43.
- `GJBaseGameLayer`: 202.
- `PlayLayer`: 140.
- The evidence records read/write counts, type candidates, and the functions that access each offset.

Examples in the PlayerObject evidence include double-width accesses at `+0x978` and `+0xAC8`, and pointer-width accesses at `+0xA50` and `+0xC18`. These are access observations, not named members or a complete object layout. Raw ARM64 instruction validation and constructor/destructor cross-checking are still required before creating packed C++ class definitions.

Committed outputs:
- `research/reconstruction/generated/android64_member_access_evidence.csv`
- `research/reconstruction/generated/ANDROID64_MEMBER_ACCESS_SUMMARY.txt`

Next pass: correlate the most frequently accessed offsets with constructors/destructors and vtable-backed methods, then validate byte offsets from the ARM64 load/store instructions. Only after that should we emit field declarations and compile the class-layout headers.


## Full-library class layout evidence

Instead of rerunning Ghidra, the next workflow reused the preserved full APK-analysis artifact `falkana-gd-apk-analysis-51678545484` and scanned the complete `libcocos2dcpp.so` decompilation.

Successful workflow: [51824330018](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51824330018), artifact [17863219590](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51824330018/artifacts/17863219590), evidence commit `1eb5aa5`.

- Function inventory rows: 26,581.
- Decompiled source files analyzed for target-class pointers: 1,357.
- Functions with captured target-class member accesses: 984.
- Missing decompiled files: 0.
- Distinct class/offset/access-width observations: 2,728.
- Constructor/destructor function entries found: 27.

Selected per-class observations:
- `PlayerObject`: 349 distinct offset/width observations; destructor entries at Ghidra `0x007326D4` and `0x007328E4` (ELF VAs `0x006326D4` and `0x006328E4`).
- `GameObject`: 438 observations; destructor entries at Ghidra `0x00741CD8` and `0x00741E0C`.
- `GJBaseGameLayer`: 844 observations; destructor entries at Ghidra `0x0096FAE8`, `0x00970B1C`, `0x00970B24`, and `0x00970B48`.
- `PlayLayer`: 221 observations; destructor entries at Ghidra `0x006D36A0`, `0x006D3918`, `0x006D3920`, and `0x006D3944`.

Committed outputs:
- `research/reconstruction/generated/android64_full_library_member_access.csv`
- `research/reconstruction/generated/android64_class_lifecycle_functions.csv`
- `research/reconstruction/generated/ANDROID64_FULL_LIBRARY_LAYOUT_SUMMARY.txt`

These remain decompiler-derived observations. Some expressions are untyped byte-index accesses, and the destructor set does not imply that every class has a standalone constructor symbol (some constructors are inline or represented through init routines). Before emitting concrete member declarations, validate offsets against raw ARM64 load/store instructions and cross-check inheritance/base subobjects.


## Raw ARM64 lifecycle cross-check

The lifecycle-only disassembler now checks the full Ghidra-derived constructor/destructor list against the original `libcocos2dcpp.so` bytes using Capstone and ELF segment mapping.

Successful run: [51824596473](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51824596473), artifact [17862559144](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51824596473/artifacts/17862559144), commit `a4bc0d6`.

- 27 lifecycle functions supplied; all 27 disassembled successfully.
- 2,428 AArch64 instructions decoded.
- 466 distinct this-relative class/offset/width observations.
- 266 raw observations also matched the decompiler-derived offset/width evidence.
- Zero mapping or disassembly errors.

The `PlayerObject` destructor at ELF VA `0x006326D4` contains direct raw accesses at offsets including `+0x680`, `+0xA10`, `+0xA90`, `+0xB78`, `+0xBB8`, `+0xBE0`, `+0xBEC`, `+0xBF0`, `+0xBF8`, and `+0xC28`. The raw instruction evidence confirms the observed widths and locations; it does not yet identify the C++ member names or prove the complete class size.

The generated `android64_raw_lifecycle_member_access.csv` now separates raw-instruction observations from decompiler-only guesses. This is the first raw ARM64 validation subset; the remaining high-frequency offsets still need validation in ordinary gameplay methods and constructor/init paths before final class-layout headers are emitted.

## Raw AArch64 gameplay-method member-access validation

The lifecycle-only scanner has been extended to the full Ghidra function inventory. It selects successfully decompiled functions whose signature exposes a pointer to one of the tracked game classes, then disassembles the corresponding ARM64 function bytes from the original Android ELF and tracks direct `this` aliases through register moves and constant pointer adjustments.

Successful run:
- Workflow run: [51825337828](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51825337828)
- Artifact: [falkana-android64-full-class-layout-evidence](https://github.com/tiromixo2013-netizen/Falkana-GD/actions/runs/51825337828/artifacts/17864006127)
- Evidence commit: `57563f4`

Measured results:
- 1,357 target-class functions selected and successfully disassembled.
- 214,986 ARM64 instructions decoded.
- 2,291 distinct direct `this-relative class/offset/access-width observations.
- 1,315 raw observations have a matching class/offset/width in the independent decompiler evidence.
- Zero mapping or disassembly errors.

High-value class observation counts:
- `GJBaseGameLayer`: 825 distinct offset/width observations.
- `GameObject`: 305.
- `PlayerObject`: 312.
- `PlayLayer`: 174.
- `GameManager`: 209.

Examples of repeated direct accesses include `PlayerObject` byte-sized state offsets `0x997`, `0x99B`, `0xB40`, and `0x9E4`, and pointer/double-width observations such as `0x978`, `0xAC8`, and `0xC20`. For `GJBaseGameLayer`, recurring offsets include `0x1030`, `0x1070`, `0x9A8`, and `0xDF8`. These remain offset/type-width evidence, not field names.

Generated files now committed:
- `research/reconstruction/generated/android64_raw_gameplay_member_access.csv`
- `research/reconstruction/generated/android64_raw_gameplay_functions.csv`
- `research/reconstruction/generated/ANDROID64_RAW_GAMEPLAY_ACCESS_SUMMARY.txt`

The scanner is intentionally conservative: it attributes direct accesses through the tracked `this pointer and its simple aliases. It does not infer fields reached through other object pointers or virtual helper calls. A raw width of 8 bytes alone does not distinguish a pointer from a double, and base-class/subobject offsets must be separated before generating final C++ class definitions. The next step is to cross-reference these observations with Broma member declarations, constructor initialization, vtable/subobject stores, and access patterns before emitting typed layout headers.

### Geode 2.2081 member-declaration index

The pinned Geode Broma source was also indexed for the five high-value classes above. The generated inventory contains 1,185 declared member entries:
- `PlayerObject`: 294
- `GameObject`: 215
- `GJBaseGameLayer`: 413
- `PlayLayer`: 99
- `GameManager`: 164

File: `research/reconstruction/generated/geode_2_2081_member_declarations.csv`.

This CSV preserves Broma's declared type, member name, platform-condition marker, and source line. It deliberately does not assign byte offsets: Broma declaration order and platform guards are not, by themselves, proof of Android64 layout. The next correlation pass must match these declarations against raw ARM64 accesses and constructor/init stores, while accounting for inheritance and base subobjects.
