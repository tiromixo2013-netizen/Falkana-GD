# Geometry Dash 2.2081 embedded shader inventory

Input examined locally: user-supplied `libcocos2dcpp.so`.

- ELF: 64-bit AArch64, stripped
- Build ID: `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- Heuristic printable-string matches: 19
- Unique candidate fragments after exact de-duplication: 19
- Sum of candidate fragment lengths: 23,726 bytes
- Stage guesses: 7 vertex, 12 fragment
- Explicit `#version` directives found: 0
- Active `#extension` directives found: 0

The scanner classifies by GLSL tokens and built-ins. These are embedded source candidates, not proof that all 19 are submitted by the game at runtime. The large fragment candidate contains a commented-out `GL_OES_standard_derivatives` extension marker; it is not an active directive.

## Candidate offsets

Offsets are byte offsets in the supplied ELF file. Lengths are printable candidate-fragment lengths, not guaranteed original `glShaderSource` string lengths.

| # | File offset | Length | Guess |
|---:|---:|---:|---|
| 1 | 0xEA0FD0 | 583 | Fragment |
| 2 | 0xEA1280 | 991 | Fragment |
| 3 | 0xF06D70 | 14,216 | Fragment |
| 4 | 0xF0A500 | 549 | Vertex |
| 5 | 0xF1A4D0 | 780 | Vertex |
| 6 | 0xF1A7E0 | 921 | Fragment |
| 7 | 0xF1AB80 | 1,069 | Fragment |
| 8 | 0xF1AFB0 | 316 | Vertex |
| 9 | 0xF1B0F0 | 316 | Fragment |
| 10 | 0xF1B230 | 685 | Fragment |
| 11 | 0xF1B4E0 | 514 | Vertex |
| 12 | 0xF1B6E8 | 321 | Fragment |
| 13 | 0xF1B830 | 457 | Fragment |
| 14 | 0xF1BA00 | 387 | Vertex |
| 15 | 0xF1BB88 | 349 | Fragment |
| 16 | 0xF1BCE8 | 378 | Vertex |
| 17 | 0xF1BE68 | 241 | Fragment |
| 18 | 0xF1BF60 | 445 | Vertex |
| 19 | 0xF1C120 | 208 | Fragment |

## Observed dialect clues

The candidates use legacy GLES-style constructs including `attribute`, `varying`, `gl_FragColor`, `texture2D`, and conditional `GL_ES` precision declarations. The absence of an explicit version directive means the source alone does not establish the exact context version. The evidence is consistent with a GLSL ES 1.00-era source style, but the runtime context and preprocessor definitions must be captured before choosing compiler options.

## Required next evidence

1. Capture the exact pointer/length-delimited strings passed to `glShaderSource`, including multiple-string concatenation and explicit lengths.
2. Record shader type, compile status and info log, then program attach/link status and logs.
3. Compare runtime-captured strings against these offsets/candidates.
4. Only then select and test a GLSL ES-to-SPIR-V compiler against the exact sources and required extensions.

Do not treat the Axmol HLSL shader compiler as a GLSL ES translator. Do not add fake successful compile/link behavior. Do not remove the original `libGLESv2.so` dependency until every imported call path has a verified Vulkan-native implementation and the original game library loads and renders correctly.

This inventory does not claim that the original Geometry Dash library has been loaded by Falkana or that Vulkan gameplay has been verified on a device.
