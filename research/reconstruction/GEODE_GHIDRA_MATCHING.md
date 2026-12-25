# Geode 2.2081 ↔ Ghidra cross-reference

Workflow: `.github/workflows/match-geode-ghidra.yml`

The workflow checks out the pinned Geode Broma definitions and Falkana's extracted Ghidra function index, then generates:
- `geode_class_inheritance.csv`: Broma class inheritance declarations.
- `geode_method_ghidra_matches.csv`: method prototypes cross-referenced to Ghidra by class/name, with a name-only fallback clearly marked.
- `geode_member_declarations.csv`: member declaration evidence.
- `MATCH_SUMMARY.txt`: counts and interpretation limits.

A match is not ABI proof. We must still validate overloads, calling convention, exact Android ARM64 address, structure offsets, and implementation against the APK's ELF/disassembly.

The 2.2081 Broma set primarily provides declarations and non-Android platform addresses. Its Android padding annotations are layout hints only; never treat them as function addresses. The implementation bodies continue to come from the original library's disassembly.
