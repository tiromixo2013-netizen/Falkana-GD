#!/usr/bin/env bash
set -euo pipefail

# Inspect the original Geometry Dash Android ARM64 shared library without
# modifying it. Usage:
#   ./tools/inspect_gd_binary.sh /path/to/libcocos2dcpp.so
#   ./tools/inspect_gd_binary.sh /path/to/GeometryDash.apk
#
# Requires Android NDK LLVM tools (preferred) or compatible host binutils.

INPUT="${1:-}"
if [[ -z "$INPUT" || ! -f "$INPUT" ]]; then
  echo "Usage: $0 <libcocos2dcpp.so | GeometryDash.apk>" >&2
  exit 2
fi

TMP=""
SO="$INPUT"
if [[ "$INPUT" == *.apk ]]; then
  TMP="$(mktemp -d)"
  trap 'rm -rf "$TMP"' EXIT
  unzip -p "$INPUT" lib/arm64-v8a/libcocos2dcpp.so > "$TMP/libcocos2dcpp.so"
  SO="$TMP/libcocos2dcpp.so"
fi

READELF="${LLVM_READELF:-}"
NM="${LLVM_NM:-}"
OBJDUMP="${LLVM_OBJDUMP:-}"
for candidate in llvm-readelf readelf; do
  if [[ -z "$READELF" ]] && command -v "$candidate" >/dev/null 2>&1; then READELF="$candidate"; fi
done
for candidate in llvm-nm nm; do
  if [[ -z "$NM" ]] && command -v "$candidate" >/dev/null 2>&1; then NM="$candidate"; fi
done
for candidate in llvm-objdump objdump; do
  if [[ -z "$OBJDUMP" ]] && command -v "$candidate" >/dev/null 2>&1; then OBJDUMP="$candidate"; fi
done
[[ -n "$READELF" && -n "$NM" ]] || { echo "Install Android NDK LLVM tools or binutils." >&2; exit 3; }

echo "===== FILE ====="
file "$SO" 2>/dev/null || true
echo "===== ELF HEADER ====="
"$READELF" -h "$SO"
echo "===== DYNAMIC SECTION (SONAME / NEEDED / RPATH) ====="
"$READELF" -d "$SO" | grep -E 'SONAME|NEEDED|RPATH|RUNPATH' || true
echo "===== UNDEFINED DYNAMIC SYMBOLS ====="
"$NM" -D --undefined-only --demangle "$SO" 2>/dev/null || "$NM" -D -u "$SO"
echo "===== EXPORTED DYNAMIC SYMBOLS ====="
"$NM" -D --defined-only --demangle "$SO" 2>/dev/null || "$NM" -D "$SO"
echo "===== JNI / COCOS / GLES IMPORT SUMMARY ====="
"$READELF" --dyn-syms --wide "$SO" | grep -E ' UND |JNI_OnLoad|Java_|RegisterNatives|cocos2d|_ZN|gl[A-Z]|egl[A-Z]|AAsset|ANativeWindow' || true
echo "===== GLES / EGL REFERENCES ====="
"$NM" -D --undefined-only "$SO" 2>/dev/null | grep -E ' (gl[A-Z]|egl[A-Z])' || true
echo "===== NEEDED LIBRARIES ====="
"$READELF" -d "$SO" | sed -n 's/.*Shared library: \[\(.*\)\].*/\1/p'
echo "===== END ====="
