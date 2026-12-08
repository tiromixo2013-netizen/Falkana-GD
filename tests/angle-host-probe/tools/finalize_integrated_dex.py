#!/usr/bin/env python3
import argparse
import hashlib
import pathlib
import re
import zipfile

def digest(data):
    return hashlib.sha256(data).hexdigest()

def dex_names(names):
    return sorted(
        [n for n in names if re.fullmatch(r"classes(\d*)\.dex", n)],
        key=lambda n: int(re.fullmatch(r"classes(\d*)\.dex", n).group(1) or "1")
    )

def main():
    p = argparse.ArgumentParser()
    p.add_argument("--base-apk", required=True)
    p.add_argument("--host-apk", required=True)
    p.add_argument("--output", required=True)
    a = p.parse_args()
    base = pathlib.Path(a.base_apk)
    host = pathlib.Path(a.host_apk)
    output = pathlib.Path(a.output)

    with zipfile.ZipFile(host, "r") as hz:
        host_names = dex_names(hz.namelist())
        if not host_names:
            raise SystemExit("Host APK has no DEX files")
        host_dex = [(name, hz.read(name)) for name in host_names]
    host_combined = b"".join(data for _, data in host_dex)
    required = [
        b"Lorg/falkana/angleprobe/FalkanaAngleBridge;",
        b"Lorg/falkana/angleprobe/FalkanaAngleSurfaceView;"
    ]
    if any(item not in host_combined for item in required):
        raise SystemExit("Host APK DEX is missing the ANGLE bridge classes")

    with zipfile.ZipFile(base, "r") as src:
        source_names = src.namelist()
        existing_dex = dex_names(source_names)
        existing_hashes = {digest(src.read(name)) for name in existing_dex}
        next_number = max([int(re.fullmatch(r"classes(\d*)\.dex", n).group(1) or "1")
                           for n in existing_dex] or [1]) + 1
        added = []
        with zipfile.ZipFile(output, "w") as dst:
            for info in src.infolist():
                name = info.filename
                upper = name.upper()
                if upper.startswith("META-INF/") and (
                    upper.endswith(".SF") or upper.endswith(".RSA") or
                    upper.endswith(".DSA") or upper.endswith(".EC") or
                    upper == "META-INF/MANIFEST.MF"
                ):
                    continue
                dst.writestr(info, src.read(name))
            for host_name, data in host_dex:
                h = digest(data)
                if h in existing_hashes:
                    continue
                new_name = f"classes{next_number}.dex"
                dst.writestr(new_name, data, compress_type=zipfile.ZIP_STORED)
                existing_hashes.add(h)
                added.append(new_name)
                next_number += 1

    with zipfile.ZipFile(output, "r") as final_apk:
        final_dex = b"".join(final_apk.read(name) for name in dex_names(final_apk.namelist()))
    if any(item not in final_dex for item in required):
        raise SystemExit("Final retail APK does not contain both ANGLE bridge classes")
    print("RETAIL_ANGLE_BRIDGE_DEX=PASS")
    print("RETAIL_ANGLE_BRIDGE_DEX_ADDED=" + (",".join(added) if added else "ALREADY_PRESENT"))
    print("RETAIL_FINAL_APK_DEX_COUNT=" + str(len(dex_names(zipfile.ZipFile(output).namelist()))))

if __name__ == "__main__":
    main()
