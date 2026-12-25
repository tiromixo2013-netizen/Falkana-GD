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
