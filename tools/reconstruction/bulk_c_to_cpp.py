#!/usr/bin/env python3
"""Package existing Ghidra C exports as mechanically wrapped C++ TUs.

This is not semantic reconstruction. Original decompiler bodies are retained.
"""
import argparse, csv, hashlib, json, pathlib, re, zipfile, collections

HEADER = """#pragma once
#include <cstddef>
#include <cstdint>
using undefined1 = std::uint8_t;
using undefined2 = std::uint16_t;
using undefined4 = std::uint32_t;
using undefined8 = std::uint64_t;
// Temporary carrier only: Ghidra did not recover this type's width.
using undefined = std::uintptr_t;
using uint = std::uint32_t;
using byte = std::uint8_t;
using word = std::uint16_t;
using dword = std::uint32_t;
using qword = std::uint64_t;
using ulonglong = std::uint64_t;
using longlong = std::int64_t;
using code = void;
#ifndef __fastcall
#define __fastcall
#endif
#ifndef __thiscall
#define __thiscall
#endif
#ifndef __cdecl
#define __cdecl
#endif
#ifndef __stdcall
#define __stdcall
#endif
"""

MARKERS = {
 "undefined_untyped": re.compile(r"\\bundefined\\b"),
 "undefined_odd_width": re.compile(r"\\bundefined[3567]\\b"),
 "odd_width_integer": re.compile(r"\\b(?:u?int)[3567]\\b"),
 "bad_instruction": re.compile(r"WARNING: Bad instruction|bad instruction data", re.I),
 "unknown_calling_convention": re.compile(r"Unknown calling convention", re.I),
 "ghidra_address_symbol": re.compile(r"\\b(?:FUN|LAB|DAT|PTR|SUB)_[0-9a-fA-F]+\\b"),
}

def main():
 p=argparse.ArgumentParser()
 p.add_argument("archive",type=pathlib.Path)
 p.add_argument("--out",type=pathlib.Path,required=True)
 p.add_argument("--limit",type=int,default=0)
 a=p.parse_args()
 a.out.mkdir(parents=True,exist_ok=True)
 rows=[]; totals=collections.Counter(); libs=collections.Counter()
 with zipfile.ZipFile(a.archive) as z:
  all_sources=sorted(n for n in z.namelist() if n.endswith(".c") and "/decompiled/" in n)
  sources=all_sources[:a.limit] if a.limit else all_sources
  (a.out/"ghidra_compat.hpp").write_text(HEADER)
  for src in sources:
   raw=z.read(src); body=raw.decode("utf-8","replace")
   rel=pathlib.PurePosixPath(src).with_suffix(".cpp")
   dst=a.out/pathlib.Path(*rel.parts); dst.parent.mkdir(parents=True,exist_ok=True)
   dst.write_text('// Mechanical Ghidra C wrapper; body preserved below.\\n#include "ghidra_compat.hpp"\\n'+body)
   counts={k:len(rx.findall(body)) for k,rx in MARKERS.items()}
   totals.update({k:v for k,v in counts.items()})
   lib=rel.parts[1] if len(rel.parts)>1 else "unknown"; libs[lib]+=1
   rows.append({"source":src,"cpp":str(rel),"library":lib,"source_bytes":len(raw),
                "sha256_source":hashlib.sha256(raw).hexdigest(),**counts,
                "status":"mechanical_wrapper_not_semantically_reconstructed"})
 with (a.out/"conversion_manifest.csv").open("w",newline="") as f:
  w=csv.DictWriter(f,fieldnames=list(rows[0]) if rows else ["source","cpp"]);w.writeheader();w.writerows(rows)
 summary={"source_c_files_available":len(all_sources),"converted_cpp_translation_units":len(rows),
          "libraries":dict(libs),"marker_occurrences":dict(totals),
          "conversion_kind":"mechanical wrapper only; no semantic type or ABI recovery"}
 (a.out/"conversion_summary.json").write_text(json.dumps(summary,indent=2))
 (a.out/"CONVERSION_REPORT.md").write_text(
  "# Bulk C-to-C++ packaging\\n\\n"
  f"- Available C exports: {len(all_sources)}\\n- Wrapped C++ translation units: {len(rows)}\\n\\n"
  "**Not semantic C++ reconstruction.** Bodies are preserved; unknown types, object layouts, vtables, "
  "symbol mangling, and external declarations remain unresolved. Do not link this output into production "
  "until type recovery, Clang checks, and behavior tests pass.\\n")
 print(json.dumps(summary,indent=2))

if __name__=="__main__": main()
