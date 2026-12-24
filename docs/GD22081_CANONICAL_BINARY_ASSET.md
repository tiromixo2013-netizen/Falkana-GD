# Canonical Original GD Binary Asset

The original Android game library has now been uploaded to the separate private asset repository:

- Repository: `tiromixo2013-netizen/Falkana-GD-Assets`
- Branch: `main`
- File: `libcocos2dcpp.so`
- Upload commit: `2bfa1dc01be1e8ee9ad1b79318ea724e1cb3e25481b618aa23603b676fbd989b`
- Commit title: `lib.cocos2dcpp.so — Gd library`

The repository metadata reports that it is private and that the authenticated account has read/write access.

## Binary verification

Fetched the asset through the GitHub contents API using base64 and decoded the ELF header and program-note data in memory:

- File size: 19,077,352 bytes
- ELF class: ELF64
- Endianness: little-endian
- ELF type: ET_DYN (shared object)
- Machine: AArch64 (183)
- Entry point: `0x4db000`
- Program headers: 7
- GNU build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`

The GNU build ID matches the previously recovered local evidence library at `/mnt/data/falkana-recovery/libcocos2dcpp.so`, whose SHA-256 is `0926fc6ea6802128f057008b7840708c46765acb8df57d1968c966e41d72089d`.

Matching build IDs establish the same linker build identity, but are not a cryptographic proof that every byte is identical. The GitHub asset should be treated as the canonical repository-hosted source for future recovery; the local evidence copy remains the working analysis input until a full-file digest comparison is completed.

## Use in Falkana

- Use this library for offline symbol, relocation, RTTI, vtable, and machine-code recovery.
- Do not link the original `libcocos2dcpp.so` into the new Falkana runtime.
- Do not add a runtime dependency on original Cocos2d or GLES.
- Preserve the separation: original RobTop gameplay ABI is recovered and adapted; Axmol/Vulkan is the replacement runtime.
- Keep proprietary game binaries in the separate asset repository, not duplicated into Falkana source history.

This file is source-provenance and verification metadata only; it does not assert that gameplay has been ported or that a playable library has been built.
