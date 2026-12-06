# Geometry Dash 2.2081 shader source capture

Use the audit tool before selecting or integrating a GLSL ES-to-SPIR-V compiler.
It helps locate shader source candidates in the original ARM64 shared library
and extracted asset directories:

```sh
python3 tools/audit_gles_shader_sources.py libcocos2dcpp.so --output shader-candidates.json
python3 tools/audit_gles_shader_sources.py extracted-assets/ --output asset-shader-candidates.json
```

The JSON report records candidate byte offsets, guessed shader stage, explicit
`#version`, precision qualifiers, and extension directives. A version-less
shader using legacy `attribute`, `varying`, or `gl_FragColor` syntax is
flagged as likely GLSL ES 1.00, not conclusively identified.

## Limits and next evidence

This is a printable-string heuristic. It cannot recover compressed/encrypted
sources, dynamically assembled strings, or source generated at runtime. It can
also report false positives. A complete source inventory requires capturing
the exact arguments passed to every runtime `glShaderSource` call, including
source count, per-string lengths, and concatenation order.

Do not infer the runtime shader dialect from Axmol's HLSL shader compiler.
The existing `axslcc` tool compiles Falkana's HLSL shaders; its presence does
not establish GLSL ES translation support for Geometry Dash. Select a
translator only after the actual source versions and extensions are known.

This audit does not implement shader compilation, linking, SPIR-V generation,
or Vulkan pipelines. Unsupported original shader/program calls must not be
silently accepted or forwarded to the GLES driver.
