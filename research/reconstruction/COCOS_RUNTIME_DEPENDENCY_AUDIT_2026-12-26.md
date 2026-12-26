# Cocos2d-x dependency audit — 2026-12-26

Branch: `toolchain/reverse-engineering-lab`

## Scope and method

This is a source-level audit of the current Falkana branch, not a claim that every repository file has been exhaustively scanned. It inspects the current Axmol adapter, gameplay-core C++ sources and headers, Android integration, and the standalone physics profiler. Original Ghidra pseudo-C, symbol indexes, and reverse-engineering evidence are intentionally classified separately because they describe the original Geometry Dash binary.

## Findings

### 1. Falkana gameplay core

- The audited `src/gameplay/*.cpp` units are engine-neutral: no Cocos namespace, Cocos header, or CC* runtime type was found in the inspected implementation bodies.
- The core uses standard C++ state and callback interfaces; it does not need Cocos objects to compile.
- `src/gameplay/collision_pipeline.cpp` contains a comment mentioning `CCRect`; the implementation itself uses Falkana-owned geometry types.
- `include/falkana/gameplay/game_object_slope.hpp` mentions `CCRect` in a historical port comment only; no Cocos type is exposed by its API.
- These comments can be renamed to neutral geometry terminology in a documentation cleanup, but they are not runtime dependencies.

### 2. Axmol integration

- `include/falkana/axmol/adapter.hpp` and `android-integration/src/axmol/adapter.cpp` use Axmol-native `ax::*` types.
- The adapter header has a comment explicitly stating that Cocos compatibility headers and `cocos2d::CC*` names must not be exposed. This is a prohibition/documentation comment, not a dependency.
- The JNI bridge is separate from the gameplay core.
- No Cocos compatibility facade is present in the current adapter surface; the previously removed compatibility headers and source must stay removed.

### 3. Legacy physics profiler — intentional exception

`physics-profiler/src/main.cpp` still contains Cocos ABI types, including:

- `cocos2d::CCArray`
- `cocos2d::CCPoint`
- `cocos2d::CCRect`
- `cocos2d::ccColor3B`
- `cocos2d::ccHSVValue`

It also includes Geode modify headers and hooks original Geometry Dash classes. This is a separate Geode instrumentation mod for the original GD process, not a Falkana Axmol runtime module and not part of the `falkana_gameplay` CMake target. Its Cocos types mirror the original game's hook ABI. Replacing them with `ax::*` would be an ABI/API mismatch and would break the profiler's purpose. Keep this tool isolated; do not link it into Falkana's Axmol runtime.

## Classification

| Area | Cocos dependency | Action |
|---|---|---|
| `src/gameplay` core | None found in inspected implementation bodies | Keep engine-neutral |
| Gameplay headers | No Cocos API found in inspected headers; two historical mentions only | Keep API neutral; optional comment cleanup |
| Axmol adapter | Axmol-native API | Keep; no Cocos facade |
| Android JNI bridge | No Cocos reference found | Keep separate |
| `physics-profiler` | Yes, Geode/original-GD hook ABI | Isolate as legacy measurement tool; do not convert to Axmol |
| Ghidra pseudo-C and original symbol/index evidence | Cocos names are expected | Preserve unchanged as binary evidence |

## Important boundary

“Cocos-free Falkana runtime” means no Cocos headers, symbols, types, aliases, or linked Cocos runtime in the shipped Falkana gameplay/Android runtime. It does **not** mean rewriting the original game's Ghidra evidence or changing a separate Geode profiler that hooks the original Cocos-based game.

## Remaining verification

1. Run a repository-wide token scan in CI over all build inputs and fail the Falkana runtime targets on Cocos includes, namespaces, CC* types, or Cocos link libraries. Exclude `research/` evidence and the isolated `physics-profiler/` target from that runtime gate.
2. Verify the full CMake source/header closure, not only the inspected sample.
3. Verify the final Android shared library's dynamic dependencies and undefined symbols contain no Cocos runtime dependency.
4. Keep the Axmol adapter as the only engine-facing layer; gameplay core must remain engine-neutral.

## Audit limitation

This report records the files and ranges actually inspected during this pass. It does not claim a repository-wide clean scan until the CI gate above runs over every runtime build input.
