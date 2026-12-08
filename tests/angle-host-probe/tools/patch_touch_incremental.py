#!/usr/bin/env python3
import argparse, hashlib, pathlib, re, zipfile
def dex_names(names):
 return sorted([n for n in names if re.fullmatch(r"classes(\\d*)\\.dex",n)],key=lambda n:int(re.fullmatch(r"classes(\\d*)\\.dex",n).group(1) or "1"))
def main():
 p=argparse.ArgumentParser();p.add_argument("--base-apk",required=True);p.add_argument("--host-apk",required=True);p.add_argument("--output",required=True);a=p.parse_args()
 with zipfile.ZipFile(a.host_apk) as h:
  hd=dex_names(h.namelist()); host_dex=[(n,h.read(n)) for n in hd]
  bridge=next((d for n,d in host_dex if b"Lorg/falkana/angleprobe/FalkanaAngleBridge;" in d and b"Lorg/falkana/angleprobe/FalkanaAngleSurfaceView;" in d),None)
  if bridge is None: raise SystemExit("Updated host DEX missing bridge/surface classes")
  native=h.read("lib/arm64-v8a/libangle_host_probe.so")
 with zipfile.ZipFile(a.base_apk) as src:
  names=src.namelist(); dex=dex_names(names)
  target=next((n for n in dex if b"Lorg/falkana/angleprobe/FalkanaAngleBridge;" in src.read(n)),None)
  if target is None: raise SystemExit("Base APK has no existing bridge DEX to patch")
  entries={n:src.read(n) for n in names}
  if "lib/arm64-v8a/libangle_host_probe.so" not in entries: raise SystemExit("Base APK missing native runtime")
  entries[target]=bridge
  entries["lib/arm64-v8a/libangle_host_probe.so"]=native
 with zipfile.ZipFile(a.output,"w") as out:
  for n,data in entries.items(): out.writestr(n,data,compress_type=zipfile.ZIP_STORED if n.endswith(".dex") else zipfile.ZIP_DEFLATED)
 with zipfile.ZipFile(a.output) as check:
  d=b"".join(check.read(n) for n in dex_names(check.namelist()))
  assert b"Lorg/falkana/angleprobe/FalkanaAngleBridge;" in d and b"Lorg/falkana/angleprobe/FalkanaAngleSurfaceView;" in d
  assert check.read("lib/arm64-v8a/libcocos2dcpp.so")==entries["lib/arm64-v8a/libcocos2dcpp.so"]
  for n in ("libEGL_angle.so","libGLESv2_angle.so","libGLESv2.so"):
   assert "lib/arm64-v8a/"+n in check.namelist()
 print("INCREMENTAL_PATCH=PASS")
 print("PATCHED_DEX="+target)
 print("PATCHED_NATIVE=libangle_host_probe.so")
 print("ORIGINAL_COCOS_UNCHANGED=PASS")
 print("APK_SHA256="+hashlib.sha256(pathlib.Path(a.output).read_bytes()).hexdigest())
if __name__=="__main__": main()
