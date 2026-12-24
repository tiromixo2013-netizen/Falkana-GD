# Reverse-engineering toolchain

This branch adds a reproducible GitHub Actions environment for static analysis and Android/Vulkan development.

## Installed tools

- Ghidra (latest official public release, headless analysis)
- Capstone, LIEF, pyelftools
- Android SDK platform 35 and NDK r27d (27.2.12479018)
- CMake, Ninja, Clang/LLVM, binutils
- Vulkan headers/tools, glslang and SPIR-V Tools

## Run

Open **Actions → Reverse Engineering Toolchain → Run workflow**.

- Leave `binary_url` empty to validate/install the toolchain only.
- To analyze the original ELF/shared library, supply an HTTPS download URL and its exact SHA-256.
- Enable `decompile_all` to export a C-like decompilation for every function. This can take hours and may produce a large artifact.
- Results are uploaded as a 30-day Actions artifact. The workflow does not upload binaries or secrets to the repository.

The workflow does not assume that extracted ELF section fragments (for example `.text`, `.dynsym`, or `.rodata`) are a complete ELF file. Supply the original complete ELF for a trustworthy whole-program Ghidra import.

## Output

- `functions.csv`: entry address, symbol/function name, namespace, signature, body size, thunk status, decompilation status.
- `decompiled/*.c`: optional Ghidra C-like output, **not recovered original C++ source**.
- `STATUS.txt`: toolchain-only run status when no binary is supplied.

All generated output is analysis evidence. It must be reviewed, normalized into maintainable C++, and covered by tests before integration into Axmol.
