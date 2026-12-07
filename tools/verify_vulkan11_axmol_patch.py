#!/usr/bin/env python3
"""Fail the Android configure if the pinned Axmol Vulkan safety patch drifted."""
from __future__ import annotations

import argparse
import pathlib
import sys


REQUIRED = (
    "Falkana requires Vulkan 1.1 or newer",
    "supportedExtDynState.extendedDynamicState",
    "Extended Dynamic State 2/3 disabled; using baked InputAssemblyState",
)
FORBIDDEN = (
    "extDynState2.extendedDynamicState2 = VK_TRUE",
    "extDynState3.extendedDynamicState3",
    "deviceExtensions.push_back(VK_KHR_DYNAMIC_RENDERING_EXTENSION_NAME)",
    "deviceExtensions.push_back(VK_KHR_SYNCHRONIZATION_2_EXTENSION_NAME)",
)


def main() -> int:
    parser = argparse.ArgumentParser()
    parser.add_argument("--axmol-root", required=True, type=pathlib.Path)
    args = parser.parse_args()
    source = args.axmol_root / "axmol/rhi/vulkan/GraphicsDeviceVK.cpp"
    if not source.is_file():
        print(f"ERROR: Axmol Vulkan source missing: {source}", file=sys.stderr)
        return 2

    text = source.read_text(encoding="utf-8")
    errors = [f"required safety marker missing: {item}" for item in REQUIRED if item not in text]
    errors += [f"forbidden unconditional feature marker found: {item}"
               for item in FORBIDDEN if item in text]
    if errors:
        print("Falkana Vulkan 1.1 safety audit FAILED:", file=sys.stderr)
        for error in errors:
            print(f" - {error}", file=sys.stderr)
        return 1

    print("Falkana Vulkan 1.1 safety audit passed:")
    print(" - physical-device API 1.1 guard present")
    print(" - optional Extended Dynamic State is capability-gated")
    print(" - Extended Dynamic State 2/3 is disabled in the baseline")
    print(" - no audited unconditional Vulkan 1.2+ feature enablement found")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
