#!/usr/bin/env python3
"""Generate a C++17 constexpr ObjectToolbox factory-key/frame inventory."""
from __future__ import annotations
import argparse
import csv
from pathlib import Path


def cpp(value: str) -> str:
    return '"' + value.replace("\\", "\\\\").replace('"', '\\"') + '"'


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    with args.input.open(newline="", encoding="utf-8-sig") as stream:
        rows = list(csv.DictReader(stream))

    by_key = {}
    for row in rows:
        key = int(row["factory_key"])
        record = (
            row["frame_name"],
            row.get("atlas_plist", ""),
            row.get("atlas_status", "") in {"verified_exact", "verified_loose_png"},
        )
        if key in by_key and by_key[key] != record:
            raise SystemExit(f"conflicting frame mapping for factory key {key}")
        by_key[key] = record

    ordered = sorted(by_key.items())
    lines = [
        "#pragma once", "",
        "// Generated from Ghidra ObjectToolbox::init string-flow recovery and",
        "// exact bundled-atlas verification. Do not hand-edit this inventory.",
        "#include <array>", "#include <cstddef>", "#include <string_view>", "",
        "namespace falkana::axmol_adapter::generated {", "",
        "struct ObjectToolboxFrameRecord {",
        "    int factoryKey;",
        "    std::string_view frameName;",
        "    std::string_view atlasPlists;",
        "    bool bundledAssetVerified;",
        "};", "",
        f"inline constexpr std::array<ObjectToolboxFrameRecord, {len(ordered)}> kObjectToolboxFrames{{{{",
    ]
    for key, (name, plists, verified) in ordered:
        lines.append(
            f"    {{{key}, {cpp(name)}, {cpp(plists)}, {'true' if verified else 'false'}}},"
        )
    lines.extend([
        "}};", "",
        "// Returns nullptr for an unknown key. Missing bundled assets remain in the",
        "// inventory with bundledAssetVerified=false; callers must not guess a path.",
        "[[nodiscard]] inline constexpr const ObjectToolboxFrameRecord*",
        "findObjectToolboxFrame(int key) noexcept {",
        "    std::size_t first = 0;",
        "    std::size_t last = kObjectToolboxFrames.size();",
        "    while (first < last) {",
        "        const std::size_t middle = first + (last - first) / 2;",
        "        const auto candidate = kObjectToolboxFrames[middle].factoryKey;",
        "        if (candidate < key) first = middle + 1;",
        "        else last = middle;",
        "    }",
        "    if (first == kObjectToolboxFrames.size() ||",
        "        kObjectToolboxFrames[first].factoryKey != key) return nullptr;",
        "    return &kObjectToolboxFrames[first];",
        "}", "",
        "} // namespace falkana::axmol_adapter::generated", "",
    ])
    args.output.parent.mkdir(parents=True, exist_ok=True)
    args.output.write_text("\n".join(lines), encoding="utf-8")
    verified_count = sum(1 for _, (_, _, verified) in ordered if verified)
    print(
        f"Generated {len(ordered)} unique factory keys; "
        f"{verified_count} bundled assets verified; "
        f"{len(ordered) - verified_count} unresolved."
    )


if __name__ == "__main__":
    main()
