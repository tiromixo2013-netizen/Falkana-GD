# iArtie / Geode / Android Ghidra targeted recovery

## Purpose

Compare the GD 2.2081 iArtie decompilation reference, Geode 2.2081 Broma declarations,
and the Android ARM64 Ghidra function inventory. The comparison is evidence triage only:
it does not copy iArtie function bodies into Falkana, infer Android member offsets, or
change ABI types automatically.

## Run

1. Open **Actions → iArtie Geode Ghidra Coverage**.
2. Select branch `toolchain/reverse-engineering-lab`.
3. Set `ghidra_run_id` to an existing APK/Ghidra run that uploaded
   `falkana-gd-apk-analysis-<run-id>`. Run `51861797836` is a usable inventory
   artifact; its full Ghidra pass indexed functions but did not decompile every body.
4. Set `max_targets` to 300 for the first batch, then increase only after reviewing
   runtime and output size.
5. Run the workflow.

The workflow downloads the existing artifact and reuses its
`ELF-Analysis/libcocos2dcpp.so` and `Ghidra-Decompilation/libcocos2dcpp/functions.csv`.
It does not download or extract the original APK again.

## Outputs

- `class_coverage.csv`: class coverage across iArtie, Broma and Ghidra namespaces.
- `function_coverage.csv`: method-name candidates with Broma match confidence and signatures.
- `missing_ghidra_candidates.csv`: reference declarations without an inventory candidate.
- `unknown_ghidra_class_methods.csv`: named Ghidra class methods absent from the reference name inventory.
- `targeted_extraction_candidates.csv` and `targeted_extraction_manifest.json`: prioritized Ghidra addresses.
- `targeted/targeted_export_summary.csv`: status of the bounded C/assembly/xref batch.
- `targeted/*.c`, `*.asm.txt`, `*.xrefs.txt`: targeted outputs for each candidate.

## Address and ABI rules

- The batch exporter uses `ghidra_entry` from the exact Ghidra inventory, not the
  ELF-relative VA. The load image base makes these values different.
- A Broma `type-exact-unique` result is stronger than a name-only match, but is
  still a candidate that must be checked against the Android binary.
- iArtie class/member declarations and Broma declaration order are not Android
  object offsets. Do not use them as field-layout proof.
- No member types, offsets, inheritance layout, or callable ABI are applied by this
  workflow. Those require a separate reviewed import step.
- A missing name candidate does not prove a function is absent: it may be unnamed,
  inlined, represented by a thunk, or named differently.

## Existing inventory baseline

The Ghidra artifact from run `51861797836` contains 26,610 function inventory rows.
All rows have `decompile_status=not_requested`: this is an inventory, not a full
C decompilation. The artifact includes the ARM64 `libcocos2dcpp.so`, so it is
sufficient input for the separate targeted pass.
