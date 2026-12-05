#!/usr/bin/env python3
"""Stage original Geometry Dash 2.2081 APK assets into Falkana's Content directory.

The APK itself and extracted proprietary assets are intentionally not committed.
Run this locally with the user's own verified APK before building the game package.
"""
from __future__ import annotations

import argparse
import hashlib
import json
import sys
import zipfile
from pathlib import Path, PurePosixPath

EXPECTED_SHA256 = "51a49f68c7b241031ee66c00121d9c2f8feb74ac583f12d4b5006c47b31947b0"
REQUIRED = (
    "assets/levels/1.txt",
    "assets/GJ_GameSheet.plist",
    "assets/GJ_GameSheet.png",
    "assets/GJ_GameSheet02.plist",
    "assets/GJ_GameSheet02.png",
)


def sha256_file(path: Path) -> str:
    digest = hashlib.sha256()
    with path.open("rb") as stream:
        for chunk in iter(lambda: stream.read(1024 * 1024), b""):
            digest.update(chunk)
    return digest.hexdigest()


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--apk", required=True, type=Path, help="Original Geometry_Dash_2.2081.apk")
    parser.add_argument("--destination", type=Path, default=Path("Content"),
                        help="Falkana Content directory (default: ./Content)")
    args = parser.parse_args()

    apk = args.apk.expanduser().resolve()
    destination = args.destination.expanduser().resolve()
    if not apk.is_file():
        parser.error(f"APK not found: {apk}")

    digest = sha256_file(apk)
    if digest != EXPECTED_SHA256:
        print(f"ERROR: APK SHA-256 mismatch: {digest}", file=sys.stderr)
        return 2

    destination.mkdir(parents=True, exist_ok=True)
    extracted = 0
    total_bytes = 0
    manifest_entries = []

    try:
        with zipfile.ZipFile(apk) as archive:
            bad_member = archive.testzip()
            if bad_member:
                raise RuntimeError(f"APK ZIP integrity check failed at {bad_member}")

            names = set(archive.namelist())
            missing = [name for name in REQUIRED if name not in names]
            if missing:
                raise RuntimeError("Required original game assets are missing: " + ", ".join(missing))

            assets = [info for info in archive.infolist()
                      if info.filename.startswith("assets/") and not info.is_dir()]
            if not assets:
                raise RuntimeError("The APK contains no assets/ files")

            for info in assets:
                relative = PurePosixPath(info.filename).relative_to("assets/")
                if relative.is_absolute() or ".." in relative.parts:
                    raise RuntimeError(f"Unsafe asset path in APK: {info.filename}")
                target = (destination / Path(*relative.parts)).resolve()
                if destination != target and destination not in target.parents:
                    raise RuntimeError(f"Asset escaped destination directory: {info.filename}")

                target.parent.mkdir(parents=True, exist_ok=True)
                if target.exists():
                    if not target.is_file() or target.stat().st_size != info.file_size:
                        raise RuntimeError(
                            f"Refusing to overwrite a different existing file: {target}. "
                            "Move that file aside, then rerun."
                        )
                    with archive.open(info) as source:
                        existing_hash = hashlib.sha256(target.read_bytes()).hexdigest()
                        incoming_hash = hashlib.sha256(source.read()).hexdigest()
                    if existing_hash != incoming_hash:
                        raise RuntimeError(
                            f"Refusing to overwrite a different existing file: {target}. "
                            "Move that file aside, then rerun."
                        )
                else:
                    with archive.open(info) as source, target.open("wb") as output:
                        while True:
                            chunk = source.read(1024 * 1024)
                            if not chunk:
                                break
                            output.write(chunk)

                extracted += 1
                total_bytes += info.file_size
                manifest_entries.append({
                    "path": relative.as_posix(),
                    "size": info.file_size,
                })

    except (zipfile.BadZipFile, OSError, RuntimeError) as error:
        print(f"ERROR: {error}", file=sys.stderr)
        return 3

    manifest = {
        "source_apk": apk.name,
        "source_sha256": digest,
        "asset_count": extracted,
        "uncompressed_bytes": total_bytes,
        "assets": manifest_entries,
    }
    manifest_path = destination / ".falkana-original-assets.json"
    manifest_path.write_text(json.dumps(manifest, indent=2) + "\n", encoding="utf-8")

    print(f"Verified original APK: {digest}")
    print(f"Staged {extracted} original asset files ({total_bytes:,} bytes)")
    print(f"Destination: {destination}")
    print(f"Manifest: {manifest_path}")
    print("Original levels and atlases are staged; build the Vulkan ARM64 app next.")
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
