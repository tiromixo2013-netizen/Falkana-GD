# GameToolbox::hsvFromString recovery (2026-12-27)

## Binary evidence

Source: Android64 `libcocos2dcpp.so`, Ghidra export artifact `17979087071`, workflow run `52116620114`.

- `GameToolbox::hsvFromString`: entry `0x006835dc`, body size 596 bytes.
- splitter helper `FUN_00683398`: entry `0x00683398`, body size 540 bytes.
- HSV call sites in `GameObject::objectFromVector`: `0x00755754` and `0x0075581c`.
- Both call sites pass the same delimiter pointer: `0x0107A380` (formed by `adrp x1, 0x107a000; add x1, x1, #0x380`).

## Parser behavior observed

For non-empty input, the routine splits using the supplied delimiter and only replaces the output when at least five string entries exist (the decompiler checks byte span greater than `0x27`).

It parses tokens 0, 1, and 2 with `atof`, then tokens 3 and 4 with `atoi`; the latter are converted to booleans using nonzero tests. Empty input or fewer than five tokens leaves the output at the global default aggregate. Preserve C `atof`/`atoi` semantics rather than substituting stream parsing.

The splitter at `0x00683398` uses the delimiter passed by the caller with string find/substr operations. It does not hard-code comma.

## Return ABI and HSV storage

Ghidra prints a `void` prototype, but the ARM64 call sites prove a 16-byte aggregate is returned in two integer result registers:

- `x0`: low 32 bits = float token 0; high 32 bits = float token 1.
- `x1`: low 32 bits = float token 2; byte at bit 32 = boolean token 3; byte at bit 40 = boolean token 4.

The caller stores these words at color-object offsets `+0x10` and `+0x18`, and sets the enabled byte at `+0x20` only if the aggregate differs from the global default aggregate.

The engine-neutral C++ representation should be three floats and two booleans. Keep packed ARM64 registers only as ABI documentation, not as the public API.

## Exact constants and default aggregate (workflow run 52126991867)

The follow-up Ghidra export artifact `17983582356` confirms:

- The NUL-terminated delimiter at `0x0107A380` is exactly the one-byte string `a`.
- The `hsvFromString` empty-return aggregate at `0x01341820` and the caller comparison aggregate beginning at `0x01342070` both reside in the ELF `.bss` block. The latter address is confirmed by the caller's direct references to `DAT_01342070`, `DAT_01342074`, `DAT_01342078`, and `DAT_0134207c`; an earlier export attempt used the nearby but incorrect start address `0x01342068`. They are not file-backed initialized bytes; ELF load semantics zero-initialize `.bss`, so both load-time 16-byte defaults are all zero.
- Factory float constants remain `DAT_00756200 = 90.0f` and `DAT_00756208 = 0.0f`; these are separate from the HSV aggregate defaults.

## Engine-neutral implementation

Implemented `parseHSVFromString` in `include/falkana/gameplay/hsv_from_string.hpp` and `src/gameplay/hsv_from_string.cpp`, wired into `falkana_gameplay`, with regression tests for the exact `a` delimiter, five-token threshold, `atof`/`atoi` prefix behavior, interior empty tokens, trailing-empty suppression, empty input, and the zero default. The result type is a 16-byte structure (three floats followed by two booleans), matching the recovered aggregate layout while retaining non-Cocos types.

The dedicated parser workflow `52129131123` completed successfully after correcting a test fixture that accidentally included the delimiter inside a test word. This is parser-level parity coverage only, not proof that all color setup or object construction is complete. The missing-field fallback string at `0x010288a0` was exported in workflow `52129288470`; its first byte is NUL, so the fallback is the empty string and returns the all-zero aggregate.
## Additional splitter edge cases confirmed from the helper body

Inspection of `FUN_00683398` confirms that the delimiter is searched with `std::string::find`, and each segment is extracted with `substr`.

- Empty segments between delimiters are appended when their start position is still before the input length (for example, consecutive delimiters).
- A final empty segment after a trailing delimiter is not appended: when the next start position equals the string length, the helper's condition suppresses it.
- The helper uses the caller-provided delimiter string and its full `strlen`, not a single hard-coded character.
- The HSV parser's threshold is based on vector storage size: five entries occupy 40 bytes, and the check is strictly greater than `0x27`.

These edge cases must be covered in parser tests once the actual delimiter bytes are confirmed.


## GameObject color setup integration (follow-up)

The engine-neutral `GameObjectColorSetupPlan` now consumes the recovered HSV parser for the two independent branches observed in `GameObject::objectFromVector`:

- Property 41 gates base HSV; property 43 supplies its serialized string; target is the base color object at `this + 0x438`.
- Property 42 gates detail HSV; property 44 supplies its serialized string; target is the detail color object at `this + 0x440`.
- Both branches are independent of the legacy color selector property 19. The planner was adjusted so the HSV gates still run when the selector is zero, invalid, or maps to zero.
- If a serialized HSV field is present, the exact parser is applied; an all-zero aggregate remains inactive, matching the original compare-before-enable behavior.
- If the gate is enabled and the color target exists but the serialized HSV field is absent, the original binary constructs a string from the C-string at `0x010288a0`. The exported string is empty (first byte NUL), so the parser returns the all-zero aggregate and the caller leaves `m_usesHSV` false. Falkana now models this exact default path as a resolved empty-string fallback.

The color-setup tests now cover both independent HSV paths, zero/default inactivity, and the resolved empty-string missing-field fallback. Standalone build, Clang-Tidy, and CTest all completed successfully in workflow `52130026079`; Android ARM64 core build and ELF verification succeeded in workflow `52130026157`. The combined Axmol shared-library build is running separately.


## Geode SDK cross-check for the color target

The pinned Geode 2.2081 Broma definition at `geode-sdk/bindings` commit `3cb8b7f7e1a699f6862bf1b2a4f7c0dfd66188aa` declares `GJSpriteColor` with:

- `int m_colorID`
- `int m_defaultColorID`
- `float m_opacity`
- `float m_baseOpacity`
- `cocos2d::ccHSVValue m_hsv`
- `bool m_usesHSV`
- `bool m_usesCustomBlend`
- `cocos2d::ccColor3B m_customColor`

The Android64 `GameObject::objectFromVector` call sites recovered from the original binary target the main and detail color objects independently (main at `this + 0x438`, detail at `this + 0x440`). Each path writes the 16-byte returned HSV aggregate into the `m_hsv` storage and sets `m_usesHSV` only when the aggregate differs from the zero-initialized comparison value. The Falkana planner therefore keeps an engine-neutral 16-byte HSV value and separate target selection; it does not import Geode's Cocos type into the runtime.

The pinned Broma file is available at:
https://github.com/geode-sdk/bindings/blob/3cb8b7f7e1a699f6862bf1b2a4f7c0dfd66188aa/bindings/2.2081/GeometryDash.bro


## Missing HSV field fallback confirmed by Ghidra export 17983629430

The exporter read the C-string at `0x010288a0`; the exported line is empty because its first byte is NUL. In the original `GameObject::objectFromVector`, when property 43 or 44 is absent, `FUN_00e153b8` constructs the string from that address before calling `GameToolbox::hsvFromString`. Therefore the missing-field path is not an unknown non-empty default: it is the empty string, which skips splitting and returns the zero-initialized 16-byte aggregate. The caller's comparison against its `.bss` zero aggregate then leaves `m_usesHSV` disabled.

The planner now resolves absent HSV fields through `parseHSVFromString(std::string_view{})`, and the regression test asserts the default-fallback target explicitly.
