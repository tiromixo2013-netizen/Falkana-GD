# Original Geometry Dash 2.2081 ARM64 lib verification

Audit input: user-supplied `libcocos2dcpp.so` (read-only; not modified).
Audit date: 2026-12-07.

## Identity

- File: `libcocos2dcpp.so`
- Size: 19,077,352 bytes
- ELF: 64-bit, little-endian, AArch64, shared object, stripped
- Build ID (SHA-1): `ca621323d54c1d94f5f13a2778ce9c8baa31b9a8`
- SHA-256: `0926fc6ea6802128f057008b7840708c46765acb8df57d1968c966e41d72089d`
- SONAME: `libcocos2dcpp.so`

The Build ID exactly matches the previously recorded original Geometry Dash Android 2.2081 ARM64 library identity. The SHA-256 above fingerprints this supplied copy.

## Direct ELF dependencies

The ELF DT_NEEDED entries are:

- `libfmod.so`
- `libGLESv2.so`
- `liblog.so`
- `libz.so`
- `libdl.so`
- `libstdc++.so`
- `libm.so`
- `libc.so`

This ELF has no direct `libEGL.so` DT_NEEDED entry and no undefined `egl*` symbols. This is only a statement about this one ELF, not the complete app: EGL may be owned/called by Java, another native library, or a platform component.

## GLES ABI imports

The dynamic symbol table contains 421 undefined symbols in total. 84 unique undefined symbols begin with `gl` and are imported through the GLES library dependency. They include shader/program management, buffers, textures, framebuffer/renderbuffer operations, state, uniforms, draw calls, viewport/scissor, pixel readback, and compressed texture upload.

Exact unique GLES imports:

```
glActiveTexture
glAttachShader
glBindAttribLocation
glBindBuffer
glBindFramebuffer
glBindRenderbuffer
glBindTexture
glBlendEquation
glBlendFunc
glBufferData
glBufferSubData
glCheckFramebufferStatus
glClear
glClearColor
glClearDepthf
glClearStencil
glCompileShader
glCompressedTexImage2D
glCreateProgram
glCreateShader
glDeleteBuffers
glDeleteFramebuffers
glDeleteProgram
glDeleteRenderbuffers
glDeleteShader
glDeleteTextures
glDepthFunc
glDepthMask
glDisable
glDisableVertexAttribArray
glDrawArrays
glDrawElements
glEnable
glEnableVertexAttribArray
glFramebufferRenderbuffer
glFramebufferTexture2D
glGenBuffers
glGenFramebuffers
glGenRenderbuffers
glGenTextures
glGenerateMipmap
glGetBooleanv
glGetError
glGetFloatv
glGetIntegerv
glGetProgramInfoLog
glGetProgramiv
glGetShaderInfoLog
glGetShaderSource
glGetShaderiv
glGetString
glGetUniformLocation
glIsEnabled
glLineWidth
glLinkProgram
glPixelStorei
glReadPixels
glRenderbufferStorage
glScissor
glShaderSource
glStencilFunc
glStencilMask
glStencilOp
glTexImage2D
glTexParameteri
glUniform1f
glUniform1i
glUniform2f
glUniform2fv
glUniform2i
glUniform2iv
glUniform3f
glUniform3fv
glUniform3i
glUniform3iv
glUniform4f
glUniform4fv
glUniform4i
glUniform4iv
glUniformMatrix3fv
glUniformMatrix4fv
glUseProgram
glVertexAttribPointer
glViewport
```

## What this proves — and what it does not

Proved:
- This is the expected original ARM64 Cocos/Geometry Dash shared library by Build ID.
- Its direct dynamic dependency includes `libGLESv2.so`.
- The linker must resolve the 84 GLES ABI imports for this library.
- No direct EGL dependency/import exists in this particular ELF.

Not proved:
- Which imported GLES calls execute on every frame (ELF imports alone do not reveal runtime frequency).
- The full app's EGL owner, Activity lifecycle, native library load order, or linker namespace behavior.
- That ANGLE is currently loaded or used by retail Geometry Dash.
- That redirecting only this library's GLES imports is sufficient: every other app library and EGL context creation path must use the same ANGLE runtime/context.

## Safe integration conclusion

Keep this file byte-for-byte unchanged. The viable integration must make the app's EGL context/surface and this library's GLES dispatch belong to the same ANGLE runtime, while preserving the game's existing Cocos/gameplay implementation. Do not hex-edit this ELF, replace its SONAME, or blindly preload a second GLES implementation.

## Remaining exact input for a complete loader implementation

This file is sufficient for the first ABI audit, but not the whole Android host/loader audit. Still required:
- the APK/XAPK or at least AndroidManifest.xml, Java/Kotlin Activity/entry point, and all native libraries from the same exact package;
- the actual app package ID and target SDK/launch configuration if not already extracted from the package.

Until the full dependency and lifecycle graph is inspected and a real GD frame is presented by ANGLE/Vulkan, the loader remains unimplemented and ANGLE integration must not be marked complete.
