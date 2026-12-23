#!/usr/bin/env python3
"""Convert PNG/JPEG assets to ASTC 6x6 PVR v3 variants for Axmol."""
from __future__ import annotations
import argparse, json, math, os, struct, subprocess, tempfile
from pathlib import Path

ASTC_MAGIC = bytes((0x13, 0xAB, 0xA1, 0x5C))
PVR3_MAGIC = 0x03525650
PVR_ASTC_6X6 = 31
PVR_SRGB = 1
PVR_CHANNEL_TYPE_UNSIGNED_BYTE_NORM = 0
SUPPORTED = {".png", ".jpg", ".jpeg"}


def parse_astc(data: bytes, expected_block: tuple[int, int] = (6, 6)) -> tuple[int, int, bytes]:
    if len(data) < 16 or data[:4] != ASTC_MAGIC:
        raise ValueError("invalid ASTC file magic or truncated header")
    bx, by, bz = data[4], data[5], data[6]
    width = int.from_bytes(data[7:10], "little")
    height = int.from_bytes(data[10:13], "little")
    depth = int.from_bytes(data[13:16], "little")
    if (bx, by, bz) != (*expected_block, 1):
        raise ValueError(f"unexpected ASTC footprint {bx}x{by}x{bz}")
    if width <= 0 or height <= 0 or depth != 1:
        raise ValueError("only non-empty 2D ASTC textures are supported")
    expected = math.ceil(width / bx) * math.ceil(height / by) * 16
    payload = data[16:]
    if len(payload) != expected:
        raise ValueError(f"ASTC payload size mismatch: {len(payload)} != {expected}")
    return width, height, payload


def wrap_astc_as_pvr(astc_data: bytes, expected_block: tuple[int, int] = (6, 6)) -> bytes:
    width, height, payload = parse_astc(astc_data, expected_block)
    header = struct.pack("<IIQIIIIIIIII", PVR3_MAGIC, 0, PVR_ASTC_6X6,
                         PVR_SRGB, PVR_CHANNEL_TYPE_UNSIGNED_BYTE_NORM,
                         height, width, 1, 1, 1, 1, 0)
    if len(header) != 52:
        raise AssertionError("PVR v3 header must be exactly 52 bytes")
    return header + payload


def should_include_astc(source_bytes: int, astc_bytes: int, only_if_smaller: bool) -> bool:
    return not only_if_smaller or astc_bytes < source_bytes


def convert_one(source: Path, encoder: str, quality: str, force: bool,
                only_if_smaller: bool = False) -> dict:
    output = source.with_suffix(".astc.pvr")
    source_bytes = source.stat().st_size
    if output.exists() and not force:
        output_bytes = output.stat().st_size
        if not should_include_astc(source_bytes, output_bytes, only_if_smaller):
            output.unlink()
            return {"source": str(source), "output": str(output), "status": "kept_original",
                    "source_bytes": source_bytes, "output_bytes": 0,
                    "candidate_bytes": output_bytes}
        return {"source": str(source), "output": str(output), "status": "exists",
                "source_bytes": source_bytes, "output_bytes": output_bytes}
    with tempfile.TemporaryDirectory(prefix="falkana-astc-") as temp_dir:
        astc_path = Path(temp_dir) / "texture.astc"
        subprocess.run([encoder, "-cs", str(source), str(astc_path), "6x6", quality],
                       check=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)
        pvr_data = wrap_astc_as_pvr(astc_path.read_bytes())
    temp_output = output.with_name(output.name + ".tmp")
    try:
        temp_output.write_bytes(pvr_data)
        os.replace(temp_output, output)
    finally:
        if temp_output.exists():
            temp_output.unlink()
    output_bytes = output.stat().st_size
    if not should_include_astc(source_bytes, output_bytes, only_if_smaller):
        output.unlink()
        return {"source": str(source), "output": str(output), "status": "kept_original",
                "source_bytes": source_bytes, "output_bytes": 0,
                "candidate_bytes": output_bytes}
    return {"source": str(source), "output": str(output), "status": "converted",
            "source_bytes": source_bytes, "output_bytes": output_bytes,
            "saved_bytes": source_bytes-output_bytes,
            "saved_percent": round((source_bytes-output_bytes)*100.0/source_bytes, 2) if source_bytes else 0.0}


def main() -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--input-dir", type=Path, required=True)
    parser.add_argument("--encoder", required=True)
    parser.add_argument("--block", default="6x6")
    parser.add_argument("--quality", default="-fastest")
    parser.add_argument("--force", action="store_true")
    parser.add_argument("--only-if-smaller", action="store_true",
                        help="keep the PNG/JPEG fallback and omit ASTC when ASTC would be larger")
    parser.add_argument("--report", type=Path)
    args = parser.parse_args()
    if args.block.lower() != "6x6":
        parser.error("Falkana currently accepts ASTC 6x6 only")
    root, encoder = args.input_dir.expanduser().resolve(), Path(args.encoder).expanduser().resolve()
    if not root.is_dir():
        parser.error(f"input directory does not exist: {root}")
    if not encoder.is_file() or not os.access(encoder, os.X_OK):
        parser.error(f"ASTC encoder is not executable: {encoder}")
    sources = sorted(p for p in root.rglob("*") if p.is_file() and not p.is_symlink()
                     and p.suffix.lower() in SUPPORTED and not p.name.endswith(".astc.pvr"))
    if not sources:
        parser.error(f"no PNG/JPEG images found under {root}")
    results = []
    for source in sources:
        result = convert_one(source, str(encoder), args.quality, args.force, args.only_if_smaller)
        results.append(result)
        print(f"{result['status']}: {source} -> {result['output']} "
              f"({result['source_bytes']} -> {result['output_bytes']} bytes)")
    included = [x for x in results if x["status"] in ("converted", "exists")]
    src_total = sum(x["source_bytes"] for x in results)
    included_source_total = sum(x["source_bytes"] for x in included)
    astc_total = sum(x["output_bytes"] for x in included)
    saved_bytes = included_source_total - astc_total
    report = {"format": "ASTC 6x6 LDR sRGB / PVR v3", "encoder": "Arm ASTC Encoder 5.4.0",
              "quality": args.quality, "only_if_smaller": args.only_if_smaller,
              "images_seen": len(results), "images_converted": sum(x["status"] == "converted" for x in results),
              "images_astc_included": len(included),
              "images_kept_original": sum(x["status"] == "kept_original" for x in results),
              "source_bytes": src_total, "astc_source_bytes": included_source_total,
              "astc_pvr_bytes": astc_total, "packaged_texture_bytes_before_zip": src_total + astc_total,
              "saved_bytes_on_astc_eligible_assets": saved_bytes,
              "saved_percent_on_astc_eligible_assets": round(saved_bytes*100.0/included_source_total, 2) if included_source_total else 0.0,
              "files": results}
    if args.report:
        args.report.parent.mkdir(parents=True, exist_ok=True)
        args.report.write_text(json.dumps(report, indent=2)+"\n", encoding="utf-8")
    print(json.dumps({k:v for k,v in report.items() if k != "files"}, indent=2))
    return 0


if __name__ == "__main__":
    raise SystemExit(main())
