#!/usr/bin/env python3
"""Generate an ARM64 GLES forwarding DSO from the exact retail Cocos ELF imports."""
import argparse, pathlib, re, subprocess, sys

p=argparse.ArgumentParser()
p.add_argument("--readelf", required=True)
p.add_argument("--elf", required=True)
p.add_argument("--out-dir", required=True)
a=p.parse_args()
out=pathlib.Path(a.out_dir); out.mkdir(parents=True, exist_ok=True)
r=subprocess.run([a.readelf,"--dyn-syms","--wide",a.elf],check=True,text=True,capture_output=True)
symbols=set()
for line in r.stdout.splitlines():
    fields=line.split()
    if len(fields)>=8 and "UND" in fields and fields[-1].split("@",1)[0].startswith("gl"):
        name=fields[-1].split("@",1)[0]
        if re.fullmatch(r"gl[A-Za-z0-9_]+",name): symbols.add(name)
symbols=sorted(symbols)
if len(symbols)!=84:
    raise SystemExit(f"Expected exactly 84 undefined GLES imports from audited retail Cocos ELF; found {len(symbols)}: {symbols}")
(out/"gles_proxy_symbols.txt").write_text("\n".join(symbols)+"\n")
asm=["// Generated from the audited retail libcocos2dcpp.so; ARM64 only.",".text",".p2align 2",".extern angle_proxy_targets"]
for i,name in enumerate(symbols):
    asm += [f".global {name}",f".type {name},%function",f"{name}:",
            "  adrp x16, angle_proxy_targets",
            "  add x16, x16, :lo12:angle_proxy_targets",
            f"  ldr x16, [x16, #{i*8}]",
            "  cbz x16, 1f",
            "  br x16",
            "1: brk #0",
            f".size {name}, .-{name}"]
asm += ['.section .note.GNU-stack,"",%progbits']
(out/"gles_proxy_stubs.S").write_text("\n".join(asm)+"\n")
cpp=['// Generated from the audited retail libcocos2dcpp.so imports.',
     '#include <dlfcn.h>','#include <cstdio>','#include <cstring>',
     f'extern "C" {{ void* angle_proxy_targets[{len(symbols)}] = {{}}; }}',
     'namespace {',
     'const char* kNames[] = {'] + [f'  "{s}",' for s in symbols] + [
     '};','}',
     'extern "C" __attribute__((visibility("default"))) int angle_proxy_initialize(void* glesHandle, void* getProcAddress) {',
     '  using GetProc = void* (*)(const char*);',
     '  auto getProc = reinterpret_cast<GetProc>(getProcAddress);',
     '  int resolved = 0;',
     f'  for (unsigned i = 0; i < {len(symbols)}; ++i) {{',
     '    void* fn = glesHandle ? dlsym(glesHandle, kNames[i]) : nullptr;',
     '    if (!fn && getProc) fn = getProc(kNames[i]);',
     '    angle_proxy_targets[i] = fn;',
     '    if (fn) ++resolved;',
     '  }',
     f'  return resolved == {len(symbols)} ? resolved : -resolved - 1;',
     '}',
     'extern "C" __attribute__((visibility("default"))) int angle_proxy_symbol_count() { return '+str(len(symbols))+'; }',
     'extern "C" __attribute__((visibility("default"))) void* angle_proxy_get_gl_get_string_target() {',
     '  for (unsigned i = 0; i < sizeof(kNames)/sizeof(kNames[0]); ++i)',
     '    if (std::strcmp(kNames[i], "glGetString") == 0) return angle_proxy_targets[i];',
     '  return nullptr;',
     '}',
     'extern "C" __attribute__((visibility("default"))) void* angle_proxy_get_target_by_name(const char* name) {',
     '  if (!name) return nullptr;',
     '  for (unsigned i = 0; i < sizeof(kNames)/sizeof(kNames[0]); ++i)',
     '    if (std::strcmp(kNames[i], name) == 0) return angle_proxy_targets[i];',
     '  return nullptr;',
     '}',
     'extern "C" __attribute__((visibility("default"))) const char* angle_proxy_symbol_name(unsigned i) {',
     '  return i < sizeof(kNames)/sizeof(kNames[0]) ? kNames[i] : nullptr;',
     '}']
(out/"gles_proxy.cpp").write_text("\n".join(cpp)+"\n")
print(f"Generated ARM64 proxy for {len(symbols)} retail GLES imports.")
