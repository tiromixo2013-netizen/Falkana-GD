#!/usr/bin/env bash
set -euo pipefail

TRANSLATOR="${1:?usage: angle-translator-smoke.sh /path/to/angle_shader_translator}"
TMP="$(mktemp -d)"
trap 'rm -rf "$TMP"' EXIT

cat > "$TMP/legacy.vert" <<'VERT'
#ifdef GL_ES
precision highp float;
#endif
attribute vec4 a_position;
attribute vec2 a_texCoord;
varying vec2 v_texCoord;
uniform mat4 u_MVPMatrix;
void main() {
    gl_Position = u_MVPMatrix * a_position;
    v_texCoord = a_texCoord;
}
VERT

cat > "$TMP/legacy.frag" <<'FRAG'
#ifdef GL_ES
precision mediump float;
#endif
varying vec2 v_texCoord;
uniform sampler2D u_texture;
void main() {
    gl_FragColor = texture2D(u_texture, v_texCoord);
}
FRAG

# Exercise ANGLE's GLES2 parser and Vulkan SPIR-V output mode.
"$TRANSLATOR" -s=e2 -b=v -o "$TMP/legacy.vert" > "$TMP/vertex.spvasm"
"$TRANSLATOR" -s=e2 -b=v -o "$TMP/legacy.frag" > "$TMP/fragment.spvasm"
grep -q "OpEntryPoint" "$TMP/vertex.spvasm"
grep -q "OpEntryPoint" "$TMP/fragment.spvasm"
