#!/usr/bin/env python3
import argparse
import subprocess
import sys

REQUIRED = {
    "glActiveTexture",
    "glAttachShader",
    "glBindAttribLocation",
    "glBindBuffer",
    "glBindFramebuffer",
    "glBindRenderbuffer",
    "glBindTexture",
    "glBlendEquation",
    "glBlendFunc",
    "glBufferData",
    "glBufferSubData",
    "glCheckFramebufferStatus",
    "glClear",
    "glClearColor",
    "glClearDepthf",
    "glClearStencil",
    "glCompileShader",
    "glCompressedTexImage2D",
    "glCreateProgram",
    "glCreateShader",
    "glDeleteBuffers",
    "glDeleteFramebuffers",
    "glDeleteProgram",
    "glDeleteRenderbuffers",
    "glDeleteShader",
    "glDeleteTextures",
    "glDepthFunc",
    "glDepthMask",
    "glDisable",
    "glDisableVertexAttribArray",
    "glDrawArrays",
    "glDrawElements",
    "glEnable",
    "glEnableVertexAttribArray",
    "glFramebufferRenderbuffer",
    "glFramebufferTexture2D",
    "glGenBuffers",
    "glGenFramebuffers",
    "glGenRenderbuffers",
    "glGenTextures",
    "glGenerateMipmap",
    "glGetBooleanv",
    "glGetError",
    "glGetFloatv",
    "glGetIntegerv",
    "glGetProgramInfoLog",
    "glGetProgramiv",
    "glGetShaderInfoLog",
    "glGetShaderSource",
    "glGetShaderiv",
    "glGetString",
    "glGetUniformLocation",
    "glIsEnabled",
    "glLineWidth",
    "glLinkProgram",
    "glPixelStorei",
    "glReadPixels",
    "glRenderbufferStorage",
    "glScissor",
    "glShaderSource",
    "glStencilFunc",
    "glStencilMask",
    "glStencilOp",
    "glTexImage2D",
    "glTexParameteri",
    "glUniform1f",
    "glUniform1i",
    "glUniform2f",
    "glUniform2fv",
    "glUniform2i",
    "glUniform2iv",
    "glUniform3f",
    "glUniform3fv",
    "glUniform3i",
    "glUniform3iv",
    "glUniform4f",
    "glUniform4fv",
    "glUniform4i",
    "glUniform4iv",
    "glUniformMatrix3fv",
    "glUniformMatrix4fv",
    "glUseProgram",
    "glVertexAttribPointer",
    "glViewport",
    "falkanaGetGlesProcAddress",
    "falkanaBindGlesImportsForLibrary",
}

def main():
    parser = argparse.ArgumentParser()
    parser.add_argument("--elf", required=True)
    args = parser.parse_args()
    output = subprocess.check_output(["readelf", "-Ws", args.elf], text=True)
    exported = set()
    for line in output.splitlines():
        fields = line.split()
        if (len(fields) >= 8 and fields[3] == "FUNC" and fields[4] == "GLOBAL"
                and fields[5] in ("DEFAULT", "PROTECTED")):
            exported.add(fields[7].split("@", 1)[0])
    missing = sorted(REQUIRED - exported)
    if missing:
        print("Missing exported GLES ABI symbols: " + ", ".join(missing), file=sys.stderr)
        return 1
    print(f"Verified {len(REQUIRED)-2} exported GLES ABI thunks and the proc-address resolver.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
