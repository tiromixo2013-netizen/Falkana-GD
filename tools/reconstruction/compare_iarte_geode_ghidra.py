#!/usr/bin/env python3
"""Compare GD 2.2081 iArtie reconstruction, Geode Broma and Ghidra inventories.

This is a coverage/evidence tool only. It never copies reconstructed bodies,
guesses Android addresses, or treats iArtie field types as verified ABI facts.
"""
from __future__ import annotations
import argparse, collections, csv, json, pathlib, re

def read_csv(path):
    with pathlib.Path(path).open(newline="", encoding="utf-8-sig") as f:
        return list(csv.DictReader(f))

def key(s):
    return re.sub(r"[^a-z0-9_]", "", (s or "").replace("~", "").lower())

def write_csv(path, rows, fields):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as f:
        w=csv.DictWriter(f, fieldnames=fields, extrasaction="ignore")
        w.writeheader(); w.writerows(rows)

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--iarte-src", required=True, type=pathlib.Path)
    p.add_argument("--ghidra-functions", required=True, type=pathlib.Path)
    p.add_argument("--geode-prototypes", required=True, type=pathlib.Path)
    p.add_argument("--geode-members", required=True, type=pathlib.Path)
    p.add_argument("--out", required=True, type=pathlib.Path)
    a=p.parse_args(); out=a.out; out.mkdir(parents=True, exist_ok=True)

    gh=read_csv(a.ghidra_functions)
    bp=read_csv(a.geode_prototypes)
    bm=read_csv(a.geode_members)
    headers=sorted(a.iarte_src.rglob("*.h"))
    sources=sorted(a.iarte_src.rglob("*.cpp"))
    iarte_classes={key(x.stem):x.stem for x in headers}

    gh_by_class=collections.defaultdict(list)
    gh_by_name=collections.defaultdict(list)
    for r in gh:
        cls=r.get("namespace",""); name=r.get("name","")
        gh_by_class[key(cls)].append(r); gh_by_name[key(name)].append(r)

    broma_by_class=collections.defaultdict(list)
    for r in bp: broma_by_class[key(r.get("class",""))].append(r)
    members_by_class=collections.Counter(key(r.get("class","")) for r in bm)
    all_class_keys=set(iarte_classes) | set(broma_by_class) | {k for k in gh_by_class if k and k not in ("global","external")}
    class_names=dict(iarte_classes)
    for r in bp: class_names.setdefault(key(r.get("class","")), r.get("class",""))
    for r in gh:
        k=key(r.get("namespace",""))
        if k and k not in ("global","external"): class_names.setdefault(k, r.get("namespace",""))

    # Source definitions are evidence of names only; signatures are not ABI proof.
    cpp_methods=collections.defaultdict(set)
    method_re=re.compile(r"\b([A-Za-z_][A-Za-z_0-9]*)\s*::\s*(~?[A-Za-z_][A-Za-z_0-9]*)\s*\(")
    for f in sources:
        cls=key(f.stem)
        try: body=f.read_text(encoding="utf-8", errors="replace")
        except OSError: continue
        for m in method_re.finditer(body): cpp_methods[cls].add(key(m.group(2)))

    class_rows=[]
    for cls_key in sorted(all_class_keys):
        cls_name=class_names.get(cls_key, cls_key)
        g=gh_by_class.get(cls_key, [])
        b=broma_by_class.get(cls_key, [])
        class_rows.append({
            "class":cls_name,"iarte_header":"present" if cls_key in iarte_classes else "not-in-iarte",
            "iarte_cpp":"present" if any(key(x.stem)==cls_key for x in sources) else ("missing" if cls_key in iarte_classes else "not-in-iarte"),
            "ghidra_functions":len(g),"geode_method_declarations":len(b),
            "geode_member_declarations":members_by_class[cls_key],
            "coverage":"ghidra-class-found" if g else ("broma-only" if b else "iarte-reference-only")
        })

    method_rows=[]; targeted=[]; unknown=[]
    for cls_key in sorted(all_class_keys):
        cls_name=class_names.get(cls_key, cls_key)
        expected=set(cpp_methods.get(cls_key,set()))
        expected.update(key(x.get("method","")) for x in broma_by_class.get(cls_key,[]))
        found=gh_by_class.get(cls_key,[])
        found_names=collections.defaultdict(list)
        for r in found: found_names[key(r.get("name",""))].append(r)
        for meth in sorted(x for x in expected if x):
            candidates=found_names.get(meth,[])
            status="matched"
            if not candidates: status="missing-ghidra-match"
            elif len(candidates)>1: status="ambiguous-ghidra-overload"
            for c in candidates:
                ds=c.get("decompile_status","")
                if ds not in ("success","decompiled"):
                    targeted.append({"class":cls_name,"method":c.get("name",""),"ghidra_entry":c.get("entry",""),
                      "reason":"matched-name-but-no-decompiled-body","decompile_status":ds,
                      "evidence":"iArtie/Broma name match; verify signature and ARM64 before accepting"})
            method_rows.append({"class":cls_name,"method":meth,"iArtie_or_Broma":"yes",
              "ghidra_candidate_count":len(candidates),"ghidra_entries":";".join(x.get("entry","") for x in candidates),
              "status":status,"evidence":"name-level only; verify overload, signature, address and ABI"})
        expected_names=expected
        for g in found:
            nm=key(g.get("name",""))
            if nm and nm not in expected_names and not nm.startswith("fun_"):
                unknown.append({"class":cls_name,"name":g.get("name",""),"entry":g.get("entry",""),
                  "signature":g.get("signature",""),"body_bytes":g.get("body_bytes",""),
                  "decompile_status":g.get("decompile_status",""),
                  "reason":"Ghidra class method absent from iArtie/Broma name inventory"})

    write_csv(out/"class_coverage.csv",class_rows,
      ["class","iarte_header","iarte_cpp","ghidra_functions","geode_method_declarations","geode_member_declarations","coverage"])
    write_csv(out/"function_coverage.csv",method_rows,
      ["class","method","iArtie_or_Broma","ghidra_candidate_count","ghidra_entries","status","evidence"])
    write_csv(out/"targeted_extraction_candidates.csv",targeted,
      ["class","method","ghidra_entry","reason","decompile_status","evidence"])
    write_csv(out/"unknown_ghidra_class_methods.csv",unknown,
      ["class","name","entry","signature","body_bytes","decompile_status","reason"])

    summary={
      "iarte_headers":len(headers),"iarte_cpp_sources":len(sources),
      "iarte_classes":len(iarte_classes),"union_classes":len(all_class_keys),"ghidra_function_rows":len(gh),
      "geode_prototype_rows":len(bp),"geode_member_rows":len(bm),
      "classes_with_ghidra_functions":sum(bool(gh_by_class.get(k)) for k in iarte_classes),
      "expected_method_rows":len(method_rows),
      "matched_method_rows":sum(x["status"]=="matched" for x in method_rows),
      "missing_method_name_matches":sum(x["status"]=="missing-ghidra-match" for x in method_rows),
      "ambiguous_method_name_matches":sum(x["status"]=="ambiguous-ghidra-overload" for x in method_rows),
      "targeted_redecompile_candidates":len(targeted),
      "unclassified_ghidra_class_methods":len(unknown),
      "safety":"Names are candidate evidence only. Do not assign field types, Android addresses, or ABI from iArtie alone. Broma declaration order is not object offset order."
    }
    (out/"coverage_summary.json").write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps(summary,indent=2))

if __name__=="__main__": main()
