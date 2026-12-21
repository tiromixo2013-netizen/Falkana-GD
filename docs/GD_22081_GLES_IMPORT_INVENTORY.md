# Geometry Dash 2.2081 ARM64 GLES import inventory

Source: verified Geometry Dash 2.2081 APK, SHA-256
`51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0`.

Extracted from ARM64 `lib/arm64-v8a/libcocos2dcpp.so` by native extraction
workflow run `50921834686`, artifact `gd2081-native-analysis-inputs`.

## Verified relocation totals

- 84 unique undefined GLES function imports.
- All 84 imports have a matching AArch64 dynamic relocation.
- 81 use `R_AARCH64_JUMP_SLOT` (PLT/GOT function-call slots).
- 4 use `R_AARCH64_GLOB_DAT` (direct GOT relocations), for 85 relocation entries total across 84 unique imported names:
  - `glGetShaderInfoLog`: `0x122a068`
  - `glGetProgramInfoLog`: `0x122ab78`
  - `glGetProgramiv`: `0x122ae10`
  - `glGetShaderiv`: `0x122ec00` (this symbol also has a separate `JUMP_SLOT` relocation at `0x1229318`)

This inventory is not a Vulkan implementation. A replacement must preserve exact
GLES signatures, pointer/output semantics, GL state, object-name lifetimes,
error behavior, and ordering. The GLOB_DAT entries cannot be handled by a
PLT-only hook. `glGetShaderiv` is the one duplicate symbol with both relocation kinds. No import is considered migrated until its Vulkan-backed
implementation and runtime call coverage pass.

## Exact symbol-to-relocation map

| GLES symbol | AArch64 relocation | GOT offset |
|---|---|---:|
| `glDrawArrays` | `R_AARCH64_JUMP_SLOT` | `0x1228698` |
| `glBindBuffer` | `R_AARCH64_JUMP_SLOT` | `0x12286c8` |
| `glFramebufferTexture2D` | `R_AARCH64_JUMP_SLOT` | `0x12286e0` |
| `glGetBooleanv` | `R_AARCH64_JUMP_SLOT` | `0x1228740` |
| `glEnableVertexAttribArray` | `R_AARCH64_JUMP_SLOT` | `0x1228760` |
| `glBlendEquation` | `R_AARCH64_JUMP_SLOT` | `0x1228768` |
| `glDeleteFramebuffers` | `R_AARCH64_JUMP_SLOT` | `0x1228778` |
| `glClear` | `R_AARCH64_JUMP_SLOT` | `0x1228788` |
| `glDisable` | `R_AARCH64_JUMP_SLOT` | `0x1228790` |
| `glViewport` | `R_AARCH64_JUMP_SLOT` | `0x1228798` |
| `glGetShaderInfoLog` | `R_AARCH64_GLOB_DAT` | `0x122a068` |
| `glTexImage2D` | `R_AARCH64_JUMP_SLOT` | `0x1228840` |
| `glFramebufferRenderbuffer` | `R_AARCH64_JUMP_SLOT` | `0x1228880` |
| `glDeleteProgram` | `R_AARCH64_JUMP_SLOT` | `0x12288b0` |
| `glBindRenderbuffer` | `R_AARCH64_JUMP_SLOT` | `0x12288d8` |
| `glReadPixels` | `R_AARCH64_JUMP_SLOT` | `0x12288e0` |
| `glGenBuffers` | `R_AARCH64_JUMP_SLOT` | `0x1228910` |
| `glGetUniformLocation` | `R_AARCH64_JUMP_SLOT` | `0x1228928` |
| `glBindFramebuffer` | `R_AARCH64_JUMP_SLOT` | `0x1228940` |
| `glPixelStorei` | `R_AARCH64_JUMP_SLOT` | `0x1228968` |
| `glGetError` | `R_AARCH64_JUMP_SLOT` | `0x12289b8` |
| `glCheckFramebufferStatus` | `R_AARCH64_JUMP_SLOT` | `0x12289c0` |
| `glActiveTexture` | `R_AARCH64_JUMP_SLOT` | `0x12289e8` |
| `glUniform4f` | `R_AARCH64_JUMP_SLOT` | `0x1228a08` |
| `glGetProgramInfoLog` | `R_AARCH64_GLOB_DAT` | `0x122ab78` |
| `glDepthMask` | `R_AARCH64_JUMP_SLOT` | `0x1228a48` |
| `glGetString` | `R_AARCH64_JUMP_SLOT` | `0x1228a68` |
| `glGetProgramiv` | `R_AARCH64_GLOB_DAT` | `0x122ae10` |
| `glUniform3i` | `R_AARCH64_JUMP_SLOT` | `0x1228a70` |
| `glDepthFunc` | `R_AARCH64_JUMP_SLOT` | `0x1228a88` |
| `glGenerateMipmap` | `R_AARCH64_JUMP_SLOT` | `0x1228af0` |
| `glUniform4iv` | `R_AARCH64_JUMP_SLOT` | `0x1228b78` |
| `glBlendFunc` | `R_AARCH64_JUMP_SLOT` | `0x1228b80` |
| `glUniform4i` | `R_AARCH64_JUMP_SLOT` | `0x1228b90` |
| `glCompileShader` | `R_AARCH64_JUMP_SLOT` | `0x1228bc0` |
| `glClearDepthf` | `R_AARCH64_JUMP_SLOT` | `0x1228be0` |
| `glScissor` | `R_AARCH64_JUMP_SLOT` | `0x1228c10` |
| `glCreateShader` | `R_AARCH64_JUMP_SLOT` | `0x1228c40` |
| `glEnable` | `R_AARCH64_JUMP_SLOT` | `0x1228c50` |
| `glStencilMask` | `R_AARCH64_JUMP_SLOT` | `0x1228c70` |
| `glGetIntegerv` | `R_AARCH64_JUMP_SLOT` | `0x1228c78` |
| `glDrawElements` | `R_AARCH64_JUMP_SLOT` | `0x1228cb8` |
| `glStencilFunc` | `R_AARCH64_JUMP_SLOT` | `0x1228ce8` |
| `glDeleteShader` | `R_AARCH64_JUMP_SLOT` | `0x1228d20` |
| `glGenRenderbuffers` | `R_AARCH64_JUMP_SLOT` | `0x1228db8` |
| `glUniform2i` | `R_AARCH64_JUMP_SLOT` | `0x1228dd0` |
| `glStencilOp` | `R_AARCH64_JUMP_SLOT` | `0x1228e08` |
| `glBindTexture` | `R_AARCH64_JUMP_SLOT` | `0x1228e28` |
| `glUniform2iv` | `R_AARCH64_JUMP_SLOT` | `0x1228e30` |
| `glUniform1f` | `R_AARCH64_JUMP_SLOT` | `0x1228e38` |
| `glBufferData` | `R_AARCH64_JUMP_SLOT` | `0x1228e50` |
| `glBufferSubData` | `R_AARCH64_JUMP_SLOT` | `0x1228e58` |
| `glUniform2fv` | `R_AARCH64_JUMP_SLOT` | `0x1228e60` |
| `glUseProgram` | `R_AARCH64_JUMP_SLOT` | `0x1228ec8` |
| `glDeleteTextures` | `R_AARCH64_JUMP_SLOT` | `0x1228f18` |
| `glTexParameteri` | `R_AARCH64_JUMP_SLOT` | `0x1228f38` |
| `glUniform3f` | `R_AARCH64_JUMP_SLOT` | `0x1228f50` |
| `glUniform3iv` | `R_AARCH64_JUMP_SLOT` | `0x1228f68` |
| `glGetShaderSource` | `R_AARCH64_JUMP_SLOT` | `0x1228f78` |
| `glGenTextures` | `R_AARCH64_JUMP_SLOT` | `0x1228f80` |
| `glIsEnabled` | `R_AARCH64_JUMP_SLOT` | `0x1228f90` |
| `glUniform3fv` | `R_AARCH64_JUMP_SLOT` | `0x1228fe8` |
| `glUniform4fv` | `R_AARCH64_JUMP_SLOT` | `0x1229010` |
| `glUniformMatrix4fv` | `R_AARCH64_JUMP_SLOT` | `0x1229040` |
| `glUniform1i` | `R_AARCH64_JUMP_SLOT` | `0x1229048` |
| `glClearColor` | `R_AARCH64_JUMP_SLOT` | `0x1229050` |
| `glUniformMatrix3fv` | `R_AARCH64_JUMP_SLOT` | `0x1229060` |
| `glDeleteRenderbuffers` | `R_AARCH64_JUMP_SLOT` | `0x12290b8` |
| `glRenderbufferStorage` | `R_AARCH64_JUMP_SLOT` | `0x12290e8` |
| `glAttachShader` | `R_AARCH64_JUMP_SLOT` | `0x1229190` |
| `glGetFloatv` | `R_AARCH64_JUMP_SLOT` | `0x1229198` |
| `glCreateProgram` | `R_AARCH64_JUMP_SLOT` | `0x12291a8` |
| `glVertexAttribPointer` | `R_AARCH64_JUMP_SLOT` | `0x12291c0` |
| `glDeleteBuffers` | `R_AARCH64_JUMP_SLOT` | `0x1229238` |
| `glLineWidth` | `R_AARCH64_JUMP_SLOT` | `0x1229240` |
| `glDisableVertexAttribArray` | `R_AARCH64_JUMP_SLOT` | `0x1229270` |
| `glBindAttribLocation` | `R_AARCH64_JUMP_SLOT` | `0x12292d0` |
| `glCompressedTexImage2D` | `R_AARCH64_JUMP_SLOT` | `0x12292e0` |
| `glClearStencil` | `R_AARCH64_JUMP_SLOT` | `0x12292e8` |
| `glUniform2f` | `R_AARCH64_JUMP_SLOT` | `0x12292f0` |
| `glGetShaderiv` | `R_AARCH64_JUMP_SLOT` | `0x1229318` |
| `glGetShaderiv` | `R_AARCH64_GLOB_DAT` | `0x122ec00` |
| `glLinkProgram` | `R_AARCH64_JUMP_SLOT` | `0x1229328` |
| `glShaderSource` | `R_AARCH64_JUMP_SLOT` | `0x1229338` |
| `glGenFramebuffers` | `R_AARCH64_JUMP_SLOT` | `0x1229368` |

## Migration requirements

1. Generate declarations/thunks from NDK GLES ABI headers; do not hand-roll
   parameter widths, pointer constness, calling convention, or return types.
2. Keep per-symbol implementation status and call counters. Unsupported calls
   must fail visibly, never silently no-op.
3. Map GL object namespaces and lifetimes to Vulkan resources. GLuint values
   are not Vulkan handles and must never be reinterpreted.
4. Preserve shader compile/link logs, uniform locations/updates, buffer offsets,
   texture formats, framebuffer completeness, blend/depth/stencil state,
   viewport/scissor, pixel-store alignment, readback and synchronization.
5. Redirect both PLT and GLOB_DAT relocations, or use a verified ELF loader that
   resolves all 84 symbols to the Vulkan shim before original init-array code
   can call them.
6. Keep the original GLES dependency until a packaged test proves no unresolved
   GLES dependency remains and the original gameplay path executes correctly.
7. Compare intercepted inputs, outputs and side effects against a GLES reference
   run before enabling the Vulkan replacement.

## Current status

- Exact import/relocation inventory: complete.
- Vulkan-backed GLES compatibility implementation: not implemented.
- PLT/GOT redirection: not implemented.
- Original binary load with redirected GLES imports: not implemented.
- Android gameplay parity: not verified.
