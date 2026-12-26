# Bulk C-source recovery triage — 2026-12-26

## Input
Existing Actions artifact `older-ghidra-decomp` (run 51678545484, artifact 17808611257). No APK re-extraction and no new Ghidra pass was needed.

## Verified inventory
- Exported C files inspected: 32,677.
- Function inventory rows: 32,830.
- `libcocos2dcpp.so`: 26,581 rows; 26,428 successful C exports; 153 failed.
- `libfmod.so`: 6,249 rows and exports; 0 failed.
- Decompiled function bodies loaded: 32,677.
- Call-name edges extracted: 159,624.
- Priority gameplay rows in the recovery queue: 1,217.

## Important distinction
This is a bulk source inventory and dependency-triage pass, not a semantic C-to-C++ conversion. Ghidra output contains unresolved ABI types, raw object offsets, address-named symbols, imports, and decompiler artifacts. Blindly changing 32,677 extensions to .cpp would create misleading, non-buildable output and would not restore Geometry Dash logic.

## Output files
The local triage pass produced:
- `function_recovery_queue.csv`
- `critical_gameplay_queue.csv`
- `function_call_edges.csv`
- `summary.json`

## Next conversion gate
Convert in large, dependency-closed batches after applying verified Geode/Broma declarations and Android ARM64 layout evidence. Each promoted batch must pass Clang syntax/type checks and focused behavioral tests. Keep unresolved functions in the queue rather than fabricating declarations.
