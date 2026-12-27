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

## Remaining extraction gate

The exact delimiter bytes at `0x0107A380` and the 16-byte default aggregate referenced by the caller still need exporting before regression fixtures are written. The follow-up exporter reads the verified delimiter address; workflow run `52117975712` is in progress.

No parser implementation or parity claim is made until those bytes are confirmed.


## Additional splitter edge cases confirmed from the helper body

Inspection of `FUN_00683398` confirms that the delimiter is searched with `std::string::find`, and each segment is extracted with `substr`.

- Empty segments between delimiters are appended when their start position is still before the input length (for example, consecutive delimiters).
- A final empty segment after a trailing delimiter is not appended: when the next start position equals the string length, the helper's condition suppresses it.
- The helper uses the caller-provided delimiter string and its full `strlen`, not a single hard-coded character.
- The HSV parser's threshold is based on vector storage size: five entries occupy 40 bytes, and the check is strictly greater than `0x27`.

These edge cases must be covered in parser tests once the actual delimiter bytes are confirmed.
