# Geode SDK bindings import for Falkana-GD

## Why this source is used

The official `geode-sdk/bindings` repository contains Broma definitions for Geometry Dash classes, methods, members, inheritance, virtual-function order, and platform-specific addresses. Its `bindings/2.2081` directory is the matching game-version reference for this reconstruction.

This is a reverse-engineering reference only. Falkana-GD must not depend on the Geode loader at runtime.

## Pinned source

- Repository: https://github.com/geode-sdk/bindings
- Commit: `3cb8b7f7e1a699f6862bf1b2a4f7c0dfd66188aa`
- Game version: `2.2081`
- Main file: `bindings/2.2081/GeometryDash.bro`
- Supporting files: `Cocos2d.bro`, `FMOD.bro`, `Kazmath.bro`, `Extras.bro`, `Entry.bro`, and `inline/`
- Ghidra helper: `scripts/ghidra/SyncBromaScript.java`

## Automated import

Workflow: `.github/workflows/import-geode-bindings.yml`

It checks out the pinned upstream revision, collects the complete 2.2081 binding directory and Ghidra sync script, builds a manifest and class index, and uploads `geode-bindings-2.2081` as a GitHub Actions artifact.

## How we will apply it

1. Match Geode class and method declarations against our Ghidra function inventory.
2. Import only Android addresses and signatures that match the exact 2.2081 ARM64 binary.
3. Compare member offsets and padding against RTTI, constructors, destructors, and disassembly.
4. Use Broma declarations to correct C++ types, inheritance, virtual order, and method prototypes.
5. Keep implementation bodies sourced from our own binary disassembly; declarations alone are not implementations.
6. Generate Falkana-owned headers from validated definitions, not by linking Geode at runtime.

## Compatibility warning

The bindings repository may also contain definitions for other platforms. Do not copy Windows/macOS addresses into the Android ARM64 map. Every address and layout must be checked against the APK library and its ELF address mapping before it is treated as verified.
