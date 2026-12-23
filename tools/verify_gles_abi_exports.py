#!/usr/bin/env python3
import argparse
import subprocess
import sys

REQUIRED = {
    "glGenBuffers", "glDeleteBuffers", "glBindBuffer", "glBufferData",
    "glBufferSubData", "glCompressedTexImage2D", "glGenTextures", "glDeleteTextures", "glActiveTexture",
    "glBindTexture", "glTexParameteri", "glTexImage2D", "glPixelStorei", "glGenerateMipmap", "glVertexAttribPointer",
    "glEnableVertexAttribArray", "glDisableVertexAttribArray", "glGetError",
    "glGetIntegerv", "glGetString", "glCreateShader", "glDeleteShader",
    "glShaderSource", "glCompileShader", "glGetShaderiv", "glGetShaderInfoLog",
    "glGetShaderSource", "glCreateProgram", "glDeleteProgram", "glAttachShader",
    "glDetachShader", "glBindAttribLocation", "glLinkProgram", "glUseProgram",
    "glGetProgramiv", "glGetProgramInfoLog", "glGetUniformLocation",
    "falkanaGetGlesProcAddress", "falkanaBindGlesImportsForLibrary",
    "glViewport", "glScissor", "glEnable", "glDisable", "glIsEnabled", "glClearColor", "glClearDepthf", "glClearStencil", "glClear", "glDepthFunc", "glDepthMask", "glStencilFunc", "glStencilMask", "glStencilOp",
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
