#!/usr/bin/env python3
import argparse
import re
import subprocess
import sys
from pathlib import Path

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
    parser.add_argument("--manifest", default="EngineAdapter/Gd22081GlesImportManifest.h")
    parser.add_argument("--bridge", default="EngineAdapter/Gd22081GlesAbiBridge.cpp")
    args = parser.parse_args()

    manifest_text = Path(args.manifest).read_text(encoding="utf-8")
    bridge_text = Path(args.bridge).read_text(encoding="utf-8")
    manifest_symbols = set(re.findall(r'\\{"(gl\\w+)"', manifest_text))
    proc_block = bridge_text.split("void* falkanaGetGlesProcAddress", 1)
    if len(proc_block) != 2:
        print("Missing falkanaGetGlesProcAddress implementation", file=sys.stderr)
        return 1
    proc_block = proc_block[1].split("#undef FALKANA_GLES_PROC", 1)[0]
    mapped_symbols = set(re.findall(r"FALKANA_GLES_PROC\\((gl\\w+)\\)", proc_block))
    missing_mappings = sorted(manifest_symbols - mapped_symbols)
    if len(manifest_symbols) != 84 or missing_mappings:
        print("GLES manifest/proc-address coverage mismatch: " +
              (", ".join(missing_mappings) if missing_mappings else
               f"manifest contains {len(manifest_symbols)} unique symbols, expected 84"),
              file=sys.stderr)
        return 1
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
    print(f"Verified all {len(manifest_symbols)} imported GLES ABI exports and proc-address mappings.")
    return 0

if __name__ == "__main__":
    raise SystemExit(main())
