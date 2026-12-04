#!/usr/bin/env python3
"""Verify the original GD 2.2081 Level 1 stream against the Axmol sprite catalog."""
from __future__ import annotations

import base64
import gzip
import plistlib
import re
from collections import Counter
from pathlib import Path

root = Path(__file__).resolve().parents[1]
content = root / "Content"
encoded = (content / "levels" / "1.txt").read_text(encoding="utf-8").strip()
decoded = gzip.decompress(base64.urlsafe_b64decode(encoded + "=" * (-len(encoded) % 4))).decode("utf-8")
sections = decoded.split(";")
if len(sections) < 2:
    raise SystemExit("Level 1 has no object section")

objects = []
for record in sections[1:]:
    if not record:
        continue
    parts = record.split(",")
    if len(parts) % 2:
        raise SystemExit(f"Malformed object record: {record[:100]}")
    props = dict(zip(parts[::2], parts[1::2]))
    if "1" not in props:
        raise SystemExit("Object record has no ID property")
    objects.append(int(props["1"]))

catalog_source = (root / "Core" / "GdObjectSpriteCatalog.cpp").read_text(encoding="utf-8")
catalog = {
    int(object_id): frame
    for object_id, frame in re.findall(r'case\s+(\d+)\s*:\s*return\s+"([^"]+)"', catalog_source)
}
if not catalog:
    raise SystemExit("Sprite catalog contains no entries")

atlas_frames = set()
for name in ("GJ_GameSheet.plist", "GJ_GameSheet02.plist"):
    atlas_path = content / name
    if not atlas_path.is_file():
        raise SystemExit(f"Missing original atlas: {atlas_path}")
    atlas = plistlib.loads(atlas_path.read_bytes())
    atlas_frames.update(atlas.get("frames", {}).keys())

missing = {object_id: frame for object_id, frame in catalog.items() if frame not in atlas_frames}
if missing:
    raise SystemExit(f"Catalog frames missing from original atlases: {missing}")

counts = Counter(objects)
mapped_records = sum(count for object_id, count in counts.items() if object_id in catalog)
unknown = {object_id: count for object_id, count in sorted(counts.items()) if object_id not in catalog}

if len(objects) != 2291:
    raise SystemExit(f"Unexpected Level 1 object count: {len(objects)}")
if mapped_records != 2272:
    raise SystemExit(f"Unexpected catalog coverage: {mapped_records}/{len(objects)}")
if set(unknown) != {22, 23, 27, 29, 30}:
    raise SystemExit(f"Unexpected unmapped object IDs: {unknown}")

print(f"Level 1 object records: {len(objects)}")
print(f"Mapped sprite records: {mapped_records}")
print(f"Unique catalogued IDs: {len(catalog)}")
print(f"Verified atlas frames: {len(catalog)}")
print(f"Non-sprite/trigger IDs retained but not rendered: {unknown}")
