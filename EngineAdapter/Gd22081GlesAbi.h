#pragma once

// Exact GLES 2 ABI declarations from the Android NDK/Khronos headers.
// This header only verifies the binary-facing function signatures. It does
// not call GLES, export the shim symbols, or implement Vulkan translation.

#include "Gd22081GlesImportManifest.h"
#include <GLES2/gl2.h>
#include <type_traits>

namespace falkana::gd22081::abi {

inline constexpr unsigned kImportedGlesSymbolCount = 84;
static_assert(kImportedGlesSymbolCount == kGd22081GlesImports.size(), "GLES import manifest/ABI count mismatch");
static_assert(std::is_same_v<decltype(&::glActiveTexture), PFNGLACTIVETEXTUREPROC>, "GLES ABI mismatch: glActiveTexture");
static_assert(std::is_same_v<decltype(&::glAttachShader), PFNGLATTACHSHADERPROC>, "GLES ABI mismatch: glAttachShader");
static_assert(std::is_same_v<decltype(&::glBindAttribLocation), PFNGLBINDATTRIBLOCATIONPROC>, "GLES ABI mismatch: glBindAttribLocation");
static_assert(std::is_same_v<decltype(&::glBindBuffer), PFNGLBINDBUFFERPROC>, "GLES ABI mismatch: glBindBuffer");
static_assert(std::is_same_v<decltype(&::glBindFramebuffer), PFNGLBINDFRAMEBUFFERPROC>, "GLES ABI mismatch: glBindFramebuffer");
static_assert(std::is_same_v<decltype(&::glBindRenderbuffer), PFNGLBINDRENDERBUFFERPROC>, "GLES ABI mismatch: glBindRenderbuffer");
static_assert(std::is_same_v<decltype(&::glBindTexture), PFNGLBINDTEXTUREPROC>, "GLES ABI mismatch: glBindTexture");
static_assert(std::is_same_v<decltype(&::glBlendEquation), PFNGLBLENDEQUATIONPROC>, "GLES ABI mismatch: glBlendEquation");
static_assert(std::is_same_v<decltype(&::glBlendFunc), PFNGLBLENDFUNCPROC>, "GLES ABI mismatch: glBlendFunc");
static_assert(std::is_same_v<decltype(&::glBufferData), PFNGLBUFFERDATAPROC>, "GLES ABI mismatch: glBufferData");
static_assert(std::is_same_v<decltype(&::glBufferSubData), PFNGLBUFFERSUBDATAPROC>, "GLES ABI mismatch: glBufferSubData");
static_assert(std::is_same_v<decltype(&::glCheckFramebufferStatus), PFNGLCHECKFRAMEBUFFERSTATUSPROC>, "GLES ABI mismatch: glCheckFramebufferStatus");
static_assert(std::is_same_v<decltype(&::glClear), PFNGLCLEARPROC>, "GLES ABI mismatch: glClear");
static_assert(std::is_same_v<decltype(&::glClearColor), PFNGLCLEARCOLORPROC>, "GLES ABI mismatch: glClearColor");
static_assert(std::is_same_v<decltype(&::glClearDepthf), PFNGLCLEARDEPTHFPROC>, "GLES ABI mismatch: glClearDepthf");
static_assert(std::is_same_v<decltype(&::glClearStencil), PFNGLCLEARSTENCILPROC>, "GLES ABI mismatch: glClearStencil");
static_assert(std::is_same_v<decltype(&::glCompileShader), PFNGLCOMPILESHADERPROC>, "GLES ABI mismatch: glCompileShader");
static_assert(std::is_same_v<decltype(&::glCompressedTexImage2D), PFNGLCOMPRESSEDTEXIMAGE2DPROC>, "GLES ABI mismatch: glCompressedTexImage2D");
static_assert(std::is_same_v<decltype(&::glCreateProgram), PFNGLCREATEPROGRAMPROC>, "GLES ABI mismatch: glCreateProgram");
static_assert(std::is_same_v<decltype(&::glCreateShader), PFNGLCREATESHADERPROC>, "GLES ABI mismatch: glCreateShader");
static_assert(std::is_same_v<decltype(&::glDeleteBuffers), PFNGLDELETEBUFFERSPROC>, "GLES ABI mismatch: glDeleteBuffers");
static_assert(std::is_same_v<decltype(&::glDeleteFramebuffers), PFNGLDELETEFRAMEBUFFERSPROC>, "GLES ABI mismatch: glDeleteFramebuffers");
static_assert(std::is_same_v<decltype(&::glDeleteProgram), PFNGLDELETEPROGRAMPROC>, "GLES ABI mismatch: glDeleteProgram");
static_assert(std::is_same_v<decltype(&::glDeleteRenderbuffers), PFNGLDELETERENDERBUFFERSPROC>, "GLES ABI mismatch: glDeleteRenderbuffers");
static_assert(std::is_same_v<decltype(&::glDeleteShader), PFNGLDELETESHADERPROC>, "GLES ABI mismatch: glDeleteShader");
static_assert(std::is_same_v<decltype(&::glDeleteTextures), PFNGLDELETETEXTURESPROC>, "GLES ABI mismatch: glDeleteTextures");
static_assert(std::is_same_v<decltype(&::glDepthFunc), PFNGLDEPTHFUNCPROC>, "GLES ABI mismatch: glDepthFunc");
static_assert(std::is_same_v<decltype(&::glDepthMask), PFNGLDEPTHMASKPROC>, "GLES ABI mismatch: glDepthMask");
static_assert(std::is_same_v<decltype(&::glDisable), PFNGLDISABLEPROC>, "GLES ABI mismatch: glDisable");
static_assert(std::is_same_v<decltype(&::glDisableVertexAttribArray), PFNGLDISABLEVERTEXATTRIBARRAYPROC>, "GLES ABI mismatch: glDisableVertexAttribArray");
static_assert(std::is_same_v<decltype(&::glDrawArrays), PFNGLDRAWARRAYSPROC>, "GLES ABI mismatch: glDrawArrays");
static_assert(std::is_same_v<decltype(&::glDrawElements), PFNGLDRAWELEMENTSPROC>, "GLES ABI mismatch: glDrawElements");
static_assert(std::is_same_v<decltype(&::glEnable), PFNGLENABLEPROC>, "GLES ABI mismatch: glEnable");
static_assert(std::is_same_v<decltype(&::glEnableVertexAttribArray), PFNGLENABLEVERTEXATTRIBARRAYPROC>, "GLES ABI mismatch: glEnableVertexAttribArray");
static_assert(std::is_same_v<decltype(&::glFramebufferRenderbuffer), PFNGLFRAMEBUFFERRENDERBUFFERPROC>, "GLES ABI mismatch: glFramebufferRenderbuffer");
static_assert(std::is_same_v<decltype(&::glFramebufferTexture2D), PFNGLFRAMEBUFFERTEXTURE2DPROC>, "GLES ABI mismatch: glFramebufferTexture2D");
static_assert(std::is_same_v<decltype(&::glGenBuffers), PFNGLGENBUFFERSPROC>, "GLES ABI mismatch: glGenBuffers");
static_assert(std::is_same_v<decltype(&::glGenFramebuffers), PFNGLGENFRAMEBUFFERSPROC>, "GLES ABI mismatch: glGenFramebuffers");
static_assert(std::is_same_v<decltype(&::glGenRenderbuffers), PFNGLGENRENDERBUFFERSPROC>, "GLES ABI mismatch: glGenRenderbuffers");
static_assert(std::is_same_v<decltype(&::glGenTextures), PFNGLGENTEXTURESPROC>, "GLES ABI mismatch: glGenTextures");
static_assert(std::is_same_v<decltype(&::glGenerateMipmap), PFNGLGENERATEMIPMAPPROC>, "GLES ABI mismatch: glGenerateMipmap");
static_assert(std::is_same_v<decltype(&::glGetBooleanv), PFNGLGETBOOLEANVPROC>, "GLES ABI mismatch: glGetBooleanv");
static_assert(std::is_same_v<decltype(&::glGetError), PFNGLGETERRORPROC>, "GLES ABI mismatch: glGetError");
static_assert(std::is_same_v<decltype(&::glGetFloatv), PFNGLGETFLOATVPROC>, "GLES ABI mismatch: glGetFloatv");
static_assert(std::is_same_v<decltype(&::glGetIntegerv), PFNGLGETINTEGERVPROC>, "GLES ABI mismatch: glGetIntegerv");
static_assert(std::is_same_v<decltype(&::glGetProgramInfoLog), PFNGLGETPROGRAMINFOLOGPROC>, "GLES ABI mismatch: glGetProgramInfoLog");
static_assert(std::is_same_v<decltype(&::glGetProgramiv), PFNGLGETPROGRAMIVPROC>, "GLES ABI mismatch: glGetProgramiv");
static_assert(std::is_same_v<decltype(&::glGetShaderInfoLog), PFNGLGETSHADERINFOLOGPROC>, "GLES ABI mismatch: glGetShaderInfoLog");
static_assert(std::is_same_v<decltype(&::glGetShaderSource), PFNGLGETSHADERSOURCEPROC>, "GLES ABI mismatch: glGetShaderSource");
static_assert(std::is_same_v<decltype(&::glGetShaderiv), PFNGLGETSHADERIVPROC>, "GLES ABI mismatch: glGetShaderiv");
static_assert(std::is_same_v<decltype(&::glGetString), PFNGLGETSTRINGPROC>, "GLES ABI mismatch: glGetString");
static_assert(std::is_same_v<decltype(&::glGetUniformLocation), PFNGLGETUNIFORMLOCATIONPROC>, "GLES ABI mismatch: glGetUniformLocation");
static_assert(std::is_same_v<decltype(&::glIsEnabled), PFNGLISENABLEDPROC>, "GLES ABI mismatch: glIsEnabled");
static_assert(std::is_same_v<decltype(&::glLineWidth), PFNGLLINEWIDTHPROC>, "GLES ABI mismatch: glLineWidth");
static_assert(std::is_same_v<decltype(&::glLinkProgram), PFNGLLINKPROGRAMPROC>, "GLES ABI mismatch: glLinkProgram");
static_assert(std::is_same_v<decltype(&::glPixelStorei), PFNGLPIXELSTOREIPROC>, "GLES ABI mismatch: glPixelStorei");
static_assert(std::is_same_v<decltype(&::glReadPixels), PFNGLREADPIXELSPROC>, "GLES ABI mismatch: glReadPixels");
static_assert(std::is_same_v<decltype(&::glRenderbufferStorage), PFNGLRENDERBUFFERSTORAGEPROC>, "GLES ABI mismatch: glRenderbufferStorage");
static_assert(std::is_same_v<decltype(&::glScissor), PFNGLSCISSORPROC>, "GLES ABI mismatch: glScissor");
static_assert(std::is_same_v<decltype(&::glShaderSource), PFNGLSHADERSOURCEPROC>, "GLES ABI mismatch: glShaderSource");
static_assert(std::is_same_v<decltype(&::glStencilFunc), PFNGLSTENCILFUNCPROC>, "GLES ABI mismatch: glStencilFunc");
static_assert(std::is_same_v<decltype(&::glStencilMask), PFNGLSTENCILMASKPROC>, "GLES ABI mismatch: glStencilMask");
static_assert(std::is_same_v<decltype(&::glStencilOp), PFNGLSTENCILOPPROC>, "GLES ABI mismatch: glStencilOp");
static_assert(std::is_same_v<decltype(&::glTexImage2D), PFNGLTEXIMAGE2DPROC>, "GLES ABI mismatch: glTexImage2D");
static_assert(std::is_same_v<decltype(&::glTexParameteri), PFNGLTEXPARAMETERIPROC>, "GLES ABI mismatch: glTexParameteri");
static_assert(std::is_same_v<decltype(&::glUniform1f), PFNGLUNIFORM1FPROC>, "GLES ABI mismatch: glUniform1f");
static_assert(std::is_same_v<decltype(&::glUniform1i), PFNGLUNIFORM1IPROC>, "GLES ABI mismatch: glUniform1i");
static_assert(std::is_same_v<decltype(&::glUniform2f), PFNGLUNIFORM2FPROC>, "GLES ABI mismatch: glUniform2f");
static_assert(std::is_same_v<decltype(&::glUniform2fv), PFNGLUNIFORM2FVPROC>, "GLES ABI mismatch: glUniform2fv");
static_assert(std::is_same_v<decltype(&::glUniform2i), PFNGLUNIFORM2IPROC>, "GLES ABI mismatch: glUniform2i");
static_assert(std::is_same_v<decltype(&::glUniform2iv), PFNGLUNIFORM2IVPROC>, "GLES ABI mismatch: glUniform2iv");
static_assert(std::is_same_v<decltype(&::glUniform3f), PFNGLUNIFORM3FPROC>, "GLES ABI mismatch: glUniform3f");
static_assert(std::is_same_v<decltype(&::glUniform3fv), PFNGLUNIFORM3FVPROC>, "GLES ABI mismatch: glUniform3fv");
static_assert(std::is_same_v<decltype(&::glUniform3i), PFNGLUNIFORM3IPROC>, "GLES ABI mismatch: glUniform3i");
static_assert(std::is_same_v<decltype(&::glUniform3iv), PFNGLUNIFORM3IVPROC>, "GLES ABI mismatch: glUniform3iv");
static_assert(std::is_same_v<decltype(&::glUniform4f), PFNGLUNIFORM4FPROC>, "GLES ABI mismatch: glUniform4f");
static_assert(std::is_same_v<decltype(&::glUniform4fv), PFNGLUNIFORM4FVPROC>, "GLES ABI mismatch: glUniform4fv");
static_assert(std::is_same_v<decltype(&::glUniform4i), PFNGLUNIFORM4IPROC>, "GLES ABI mismatch: glUniform4i");
static_assert(std::is_same_v<decltype(&::glUniform4iv), PFNGLUNIFORM4IVPROC>, "GLES ABI mismatch: glUniform4iv");
static_assert(std::is_same_v<decltype(&::glUniformMatrix3fv), PFNGLUNIFORMMATRIX3FVPROC>, "GLES ABI mismatch: glUniformMatrix3fv");
static_assert(std::is_same_v<decltype(&::glUniformMatrix4fv), PFNGLUNIFORMMATRIX4FVPROC>, "GLES ABI mismatch: glUniformMatrix4fv");
static_assert(std::is_same_v<decltype(&::glUseProgram), PFNGLUSEPROGRAMPROC>, "GLES ABI mismatch: glUseProgram");
static_assert(std::is_same_v<decltype(&::glVertexAttribPointer), PFNGLVERTEXATTRIBPOINTERPROC>, "GLES ABI mismatch: glVertexAttribPointer");
static_assert(std::is_same_v<decltype(&::glViewport), PFNGLVIEWPORTPROC>, "GLES ABI mismatch: glViewport");

} // namespace falkana::gd22081::abi
