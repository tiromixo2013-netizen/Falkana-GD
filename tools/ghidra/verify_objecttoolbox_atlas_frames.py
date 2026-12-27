#!/usr/bin/env python3
"""Verify recovered ObjectToolbox frame names against bundled plist atlases and loose images."""
from __future__ import annotations

import argparse
import csv
import plistlib
from collections import defaultdict
from pathlib import Path


def collect_assets(root: Path):
    atlas_sources: dict[str, set[str]] = defaultdict(set)
    loose_images: set[str] = set()
    plists = sorted(root.rglob("*.plist"))
    for path in plists:
        try:
            with path.open("rb") as stream:
                payload = plistlib.load(stream)
        except Exception:
            continue
        frames = payload.get("frames", {}) if isinstance(payload, dict) else {}
        if isinstance(frames, dict):
            for name in frames:
                if isinstance(name, str):
                    atlas_sources[name].add(path.name)
    for path in root.rglob("*"):
        if path.is_file() and path.suffix.lower() == ".png":
            loose_images.add(path.name)
    return atlas_sources, loose_images, len(plists)


def main() -> None:
    parser = argparse.ArgumentParser()
    parser.add_argument("--assets-dir", type=Path, required=True)
    parser.add_argument("--input", type=Path, required=True)
    parser.add_argument("--output", type=Path, required=True)
    args = parser.parse_args()

    atlas, loose, plist_count = collect_assets(args.assets_dir)
    with args.input.open(newline="", encoding="utf-8") as source:
        reader = csv.DictReader(source)
        fields = list(reader.fieldnames or [])
        rows = list(reader)
    for field in ("atlas_status", "atlas_plist"):
        if field not in fields:
            fields.append(field)

    verified = loose_only = missing = 0
    for row in rows:
        name = row.get("frame_name", "")
        sources = sorted(atlas.get(name, set()))
        if sources:
            row["atlas_status"] = "verified_exact"
            row["atlas_plist"] = ";".join(sources)
            verified += 1
        elif name and name in loose:
            row["atlas_status"] = "verified_loose_png"
            row["atlas_plist"] = ""
            loose_only += 1
        else:
            row["atlas_status"] = "not_in_bundled_assets"
            row["atlas_plist"] = ""
            missing += 1

    args.output.parent.mkdir(parents=True, exist_ok=True)
    with args.output.open("w", newline="", encoding="utf-8") as target:
        writer = csv.DictWriter(target, fieldnames=fields)
        writer.writeheader()
        writer.writerows(rows)
    print(
        f"Atlas verification: {verified} exact plist frames, {loose_only} loose PNGs, "
        f"{missing} not found; scanned {plist_count} plist files under {args.assets_dir}."
    )


if __name__ == "__main__":
    main()
