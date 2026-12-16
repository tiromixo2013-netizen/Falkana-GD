#!/usr/bin/env bash
set -euo pipefail

# Build Google's complete ANGLE Android runtime (EGL + GLES + Vulkan renderer)
# and its official AngleLibraries APK for ARM64. This is a source build, not
# the standalone GLSL-to-SPIR-V translator.
ROOT="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
WORKSPACE="${ANGLE_WORKSPACE:-$ROOT/.angle-work}"
OUT_DIR="${ANGLE_ARTIFACT_DIR:-$ROOT/angle-artifacts}"
ANGLE_URL="${ANGLE_URL:-https://chromium.googlesource.com/angle/angle}"
ANGLE_REVISION="${ANGLE_REVISION:-main}"
DEPOT_TOOLS_DIR="${DEPOT_TOOLS_DIR:-$WORKSPACE/depot_tools}"
ANGLE_DIR="$WORKSPACE/angle"

mkdir -p "$WORKSPACE" "$OUT_DIR"

if [[ ! -d "$DEPOT_TOOLS_DIR/.git" ]]; then
  git clone https://chromium.googlesource.com/chromium/tools/depot_tools.git "$DEPOT_TOOLS_DIR"
fi
export PATH="$DEPOT_TOOLS_DIR:$PATH"
# Bootstrap depot_tools before disabling self-update. Without this, newer
# GN/Ninja wrappers fail because python3_bin_reldir.txt has not been created.
"$DEPOT_TOOLS_DIR/ensure_bootstrap"
export DEPOT_TOOLS_UPDATE=0
export DEPOT_TOOLS_WIN_TOOLCHAIN=0

cat > "$WORKSPACE/.gclient" <<EOF
solutions = [
  {
    "name": "angle",
    "url": "$ANGLE_URL",
    "managed": False,
    "custom_deps": {},
    "custom_vars": {},
  },
]
target_os = ["android"]
EOF

# Fetch ANGLE and all DEPS-managed third-party dependencies.
(
  cd "$WORKSPACE"
  gclient sync --no-history --revision "angle@$ANGLE_REVISION"
  gclient runhooks
)

# Apply a sampled, read-only trace at ANGLE's actual Vulkan present call.
# This logs vkQueuePresentKHR's VkResult without changing queue/swapchain behavior.
python3 "$ROOT/scripts/apply-angle-present-trace.py" "$ANGLE_DIR"

# Fail closed if upstream changes its Vulkan API contract. ANGLE's Vulkan
# renderer must both require and request Vulkan 1.1 core functionality.
VULKAN_RENDERER_SOURCE=""
for candidate in \
  "$ANGLE_DIR/src/libANGLE/renderer/vulkan/vk_renderer.cpp" \
  "$ANGLE_DIR/src/libANGLE/renderer/vulkan/RendererVk.cpp"; do
  if [[ -f "$candidate" ]]; then
    VULKAN_RENDERER_SOURCE="$candidate"
    break
  fi
done
if [[ -z "$VULKAN_RENDERER_SOURCE" ]]; then
  echo "ANGLE Vulkan renderer source was not found; cannot verify Vulkan 1.1." >&2
  exit 4
fi
# Upstream keeps the minimum device/instance API requirement in the shared
# Vulkan ICD header, while the preferred core API level lives in the renderer.
VULKAN_ICD_HEADER="$ANGLE_DIR/src/common/vulkan/vulkan_icd.h"
if [[ ! -f "$VULKAN_ICD_HEADER" ]]; then
  echo "ANGLE Vulkan ICD header was not found; cannot verify Vulkan 1.1 minimum." >&2
  exit 5
fi
grep -Fq 'kMinimumVulkanAPIVersion = VK_API_VERSION_1_1' "$VULKAN_ICD_HEADER" || {
  echo "ANGLE Vulkan minimum API is not explicitly Vulkan 1.1 in vulkan_icd.h; refusing build." >&2
  exit 6
}
grep -Fq 'kPreferredVulkanAPIVersion = VK_API_VERSION_1_1' "$VULKAN_RENDERER_SOURCE" || {
  echo "ANGLE Vulkan preferred/core API is not explicitly Vulkan 1.1; refusing build." >&2
  exit 7
}

if ! command -v gn >/dev/null 2>&1 && [[ ! -x "$DEPOT_TOOLS_DIR/gn" && ! -x "$ANGLE_DIR/buildtools/linux64/gn" ]]; then
  echo "GN was not found after gclient runhooks." >&2
  exit 2
fi

cd "$ANGLE_DIR"
mkdir -p out/Android
cat > out/Android/args.gn <<'EOF'
target_os = "android"
target_cpu = "arm64"
android64_ndk_api_level = 26
is_component_build = false
is_debug = false
is_official_build = false
symbol_level = 0
strip_debug_info = true
dcheck_always_on = false
angle_enable_vulkan = true
angle_enable_vulkan_validation_layers = false
angle_enable_gl = false
angle_libs_suffix = "_angle"
build_angle_deqp_tests = false
build_apk_secondary_abi = false
EOF

gn gen out/Android
autoninja -C out/Android -j "${ANGLE_JOBS:-2}" angle_apks

APK="$ANGLE_DIR/out/Android/apks/AngleLibraries.apk"
if [[ ! -s "$APK" ]]; then
  echo "Expected ANGLE APK not found: $APK" >&2
  find "$ANGLE_DIR/out/Android" -maxdepth 4 -iname '*angle*.apk' -print || true
  exit 3
fi

RESOLVED_REVISION="$(git -C "$ANGLE_DIR" rev-parse HEAD)"
PACKAGE_DIR="$OUT_DIR/angle-runtime-arm64"
rm -rf "$PACKAGE_DIR"
mkdir -p "$PACKAGE_DIR"
cp "$APK" "$PACKAGE_DIR/AngleLibraries.apk"
mkdir -p "$PACKAGE_DIR/lib/arm64-v8a"
unzip -jo "$APK" 'lib/arm64-v8a/*.so' -d "$PACKAGE_DIR/lib/arm64-v8a"
(
  cd "$PACKAGE_DIR"
  find lib/arm64-v8a -maxdepth 1 -type f -name '*.so' -print0 | sort -z | xargs -0 -r sha256sum > SHA256SUMS.txt
)
test -s "$PACKAGE_DIR/SHA256SUMS.txt"

cat > "$PACKAGE_DIR/BUILD-MANIFEST.txt" <<EOF
Project: Google ANGLE full Android runtime
Upstream: $ANGLE_URL
Resolved revision: $RESOLVED_REVISION
Target: Android ARM64 (arm64-v8a)
Backend: Vulkan enabled; desktop GL backend disabled
Vulkan API contract: minimum 1.1; preferred/core functionality 1.1
Package: AngleLibraries.apk
Libraries extracted from APK: lib/arm64-v8a/*.so
Checksums: SHA256SUMS.txt
Build target: angle_apks
EOF
cp "$ANGLE_DIR/LICENSE" "$PACKAGE_DIR/ANGLE-LICENSE" 2>/dev/null || true

(
  cd "$OUT_DIR"
  zip -qr angle-runtime-arm64.zip angle-runtime-arm64
)

echo "ANGLE runtime build complete."
echo "Resolved ANGLE revision: $RESOLVED_REVISION"
echo "Verified Vulkan API contract: minimum/preferred 1.1"
echo "APK: $PACKAGE_DIR/AngleLibraries.apk"
echo "Runtime archive: $OUT_DIR/angle-runtime-arm64.zip"
