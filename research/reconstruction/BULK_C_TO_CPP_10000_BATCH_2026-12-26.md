# Bulk C-to-C++ packaging batch — 2026-12-26

## Verified result
- Input: existing `older-ghidra-decomp` archive from Actions run `51678545484`.
- Available source inventory: 32,677 Ghidra `.c` exports.
- Completed in this batch: exactly 10,000 `.cpp` translation units.
- Scope: first 10,000 address-sorted exports from `libcocos2dcpp`.
- Package contains 10,000 `.cpp` files, `ghidra_compat.hpp`, `conversion_manifest.csv`, `conversion_summary.json`, and this report.

## What this conversion means
Each source body was preserved after a compatibility prelude and emitted with a `.cpp` suffix. Fixed-width Ghidra aliases were supplied where width is explicit. Unknown-width and odd-width placeholders, bad-instruction warnings, unresolved external hints, and address-named symbols are counted in the manifest.

**This is mechanical C++ translation-unit packaging, not semantic C++ reconstruction and not a buildable game library.** It does not recover exact class layouts, vtables, signedness, overloads, mangled names, or engine declarations. Do not link this batch into Falkana production yet.

## Static marker audit
- `undefined` occurrences: 31,368
- odd-width `undefined[3|5|6|7]` occurrences: 178
- odd-width integer placeholders: 32
- bad-instruction warning occurrences: 836
- unknown calling-convention warning occurrences: 656
- Ghidra address-named symbols: 40,806
- unresolved external hints: 869

## Next gate
Use the manifest to resolve unknown and odd-width types against ARM64/ELF evidence and Geode/Broma declarations. Then promote dependency-closed gameplay subsets through Clang syntax/type checks and behavior regression tests. The original Ghidra C archive remains untouched.