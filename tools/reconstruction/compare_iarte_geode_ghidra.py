#!/usr/bin/env python3
"""Compare iArtie GD 2.2081, Geode Broma evidence and Android Ghidra inventory.

This creates candidate coverage maps. Names and prototypes are not proof of ABI,
field offsets, or semantic equivalence.
"""
from __future__ import annotations
import argparse, collections, csv, json, pathlib, re

def read_csv(path):
    with pathlib.Path(path).open(newline="", encoding="utf-8-sig") as f:
        return list(csv.DictReader(f))

def norm(s):
    return re.sub(r"[^a-z0-9_]", "", (s or "").replace("~", "").lower())

def norm_addr(s):
    return re.sub(r"^0x", "", (s or "").strip().lower()).lstrip("0") or "0"

def write_csv(path, rows, fields):
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open("w", newline="", encoding="utf-8") as f:
        w=csv.DictWriter(f, fieldnames=fields, extrasaction="ignore")
        w.writeheader()
        w.writerows(rows)

def main():
    p=argparse.ArgumentParser()
    p.add_argument("--iarte-src", required=True, type=pathlib.Path)
    p.add_argument("--ghidra-functions", required=True, type=pathlib.Path)
    p.add_argument("--geode-prototypes", required=True, type=pathlib.Path)
    p.add_argument("--geode-members", required=True, type=pathlib.Path)
    p.add_argument("--out", required=True, type=pathlib.Path)
    a=p.parse_args()
    out=a.out
    out.mkdir(parents=True, exist_ok=True)

    gh=read_csv(a.ghidra_functions)
    bp=read_csv(a.geode_prototypes)
    bm=read_csv(a.geode_members)
    headers=sorted(a.iarte_src.rglob("*.h"))
    sources=sorted(a.iarte_src.rglob("*.cpp"))
    iarte_classes={norm(x.stem):x.stem for x in headers}

    gh_by_class=collections.defaultdict(list)
    gh_by_name=collections.defaultdict(list)
    gh_by_entry=collections.defaultdict(list)
    for r in gh:
        ck=norm(r.get("namespace",""))
        nk=norm(r.get("name",""))
        gh_by_class[ck].append(r)
        gh_by_name[(ck,nk)].append(r)
        gh_by_entry[norm_addr(r.get("entry",""))].append(r)

    broma_by_class=collections.defaultdict(list)
    broma_by_method=collections.defaultdict(list)
    for r in bp:
        ck=norm(r.get("class",""))
        mk=norm(r.get("method",""))
        broma_by_class[ck].append(r)
        broma_by_method[(ck,mk)].append(r)
    members_by_class=collections.Counter(norm(r.get("class","")) for r in bm)

    all_class_keys=set(iarte_classes) | set(broma_by_class)
    all_class_keys |= {k for k in gh_by_class if k and k not in ("global","external")}
    class_names=dict(iarte_classes)
    for r in bp:
        class_names.setdefault(norm(r.get("class","")), r.get("class",""))
    for r in gh:
        k=norm(r.get("namespace",""))
        if k and k not in ("global","external"):
            class_names.setdefault(k,r.get("namespace",""))

    # Parse implementation definitions as additional names, not as ABI proof.
    cpp_methods=collections.defaultdict(set)
    method_re=re.compile(r"\b([A-Za-z_][A-Za-z_0-9]*)\s*::\s*(~?[A-Za-z_][A-Za-z_0-9]*)\s*\(")
    for src in sources:
        ck=norm(src.stem)
        try:
            body=src.read_text(encoding="utf-8",errors="replace")
        except OSError:
            continue
        for m in method_re.finditer(body):
            cpp_methods[ck].add(norm(m.group(2)))

    class_rows=[]
    method_rows=[]
    targeted=[]
    unknown=[]
    for ck in sorted(all_class_keys):
        cls=class_names.get(ck,ck)
        gh_class=gh_by_class.get(ck,[])
        broma=broma_by_class.get(ck,[])
        has_iarte=ck in iarte_classes
        class_rows.append({
            "class":cls,
            "iarte_header":"present" if has_iarte else "not-in-iarte",
            "iarte_cpp":"present" if any(norm(x.stem)==ck for x in sources) else ("missing" if has_iarte else "not-in-iarte"),
            "ghidra_functions":len(gh_class),
            "geode_method_declarations":len(broma),
            "geode_member_declarations":members_by_class[ck],
            "coverage":"ghidra-class-found" if gh_class else ("broma-only" if broma else "iarte-reference-only")
        })

        expected=set(cpp_methods.get(ck,set()))
        expected.update(norm(x.get("method","")) for x in broma)
        found_names=collections.defaultdict(list)
        for r in gh_class:
            found_names[norm(r.get("name",""))].append(r)

        for mk in sorted(x for x in expected if x):
            protos=broma_by_method.get((ck,mk),[])
            candidates=list(found_names.get(mk,[]))
            # Broma matcher stores both its Ghidra entry and ELF VA; use the
            # Ghidra entry to join the inventory (the two addresses differ by image base).
            for proto in protos:
                entry=norm_addr(proto.get("entry",""))
                if entry:
                    for r in gh_by_entry.get(entry,[]):
                        if r not in candidates:
                            candidates.append(r)
            candidates.sort(key=lambda r:norm_addr(r.get("entry","")))
            proto_status=";".join(sorted({x.get("match_status","") for x in protos if x.get("match_status")}))
            proto_entry=";".join(sorted({x.get("elf_va","") for x in protos if x.get("elf_va")}))
            proto_signature=";".join(sorted({x.get("ghidra_signature","") for x in protos if x.get("ghidra_signature")}))
            if proto_status=="type-exact-unique":
                match_confidence="Broma-exact-type-unique"
            elif proto_status:
                match_confidence="Broma-"+proto_status
            elif candidates:
                match_confidence="name-only"
            else:
                match_confidence="no-Ghidra-candidate"

            if not candidates:
                status="missing-ghidra-match"
            elif len(candidates)>1:
                status="ambiguous-ghidra-overload"
            else:
                status="candidate-found"

            for candidate in candidates:
                ds=candidate.get("decompile_status","")
                if ds.lower() not in ("success","decompiled","ok"):
                    targeted.append({
                        "class":cls,"method":candidate.get("name",""),
                        "ghidra_entry":candidate.get("entry",""),
                        "elf_va":"0x"+norm_addr(candidate.get("entry","")),
                        "reason":"function indexed but body not confirmed decompiled",
                        "inventory_decompile_status":ds,
                        "body_bytes":candidate.get("body_bytes",""),
                        "broma_match_status":proto_status,
                        "broma_signature":proto_signature,
                        "evidence":"Candidate only; verify signature, ARM64 address and decompiler output."
                    })
            method_rows.append({
                "class":cls,"method":mk,"iArtie_or_Broma":"yes",
                "ghidra_candidate_count":len(candidates),
                "ghidra_entries":";".join(x.get("entry","") for x in candidates),
                "broma_elf_va":proto_entry,
                "broma_match_status":proto_status,
                "broma_signature":proto_signature,
                "match_confidence":match_confidence,
                "status":status,
                "evidence":"Name/prototype evidence only; not proof of Android ABI or body equivalence."
            })

        expected_names=expected
        for g in gh_class:
            nm=norm(g.get("name",""))
            if nm and nm not in expected_names and not nm.startswith("fun_"):
                unknown.append({
                    "class":cls,"name":g.get("name",""),"entry":g.get("entry",""),
                    "signature":g.get("signature",""),"body_bytes":g.get("body_bytes",""),
                    "decompile_status":g.get("decompile_status",""),
                    "reason":"Ghidra class method absent from iArtie/Broma name inventory"
                })

    priority=["PlayerObject","GJBaseGameLayer","GameObject","PlayLayer","GameManager","EffectGameObject","EffectObject","RingObject","MovingObject"]
    priority_rank={norm(name):i for i,name in enumerate(priority)}
    # Physics/update hot path first. This is deliberately separate from collision
    # optimization: the immediate investigation is the CPU cost of each simulation tick.
    hot_path = {
        (norm("PlayerObject"), norm("updateMove")): 0,
        (norm("PlayerObject"), norm("update")): 1,
        (norm("GJBaseGameLayer"), norm("update")): 2,
        (norm("GJBaseGameLayer"), norm("processMoveActionsStep")): 3,
        (norm("GJBaseGameLayer"), norm("updateTimeWarp")): 4,
        (norm("PlayerObject"), norm("updateInternalActions")): 5,
        (norm("PlayerObject"), norm("updateStateVariables")): 6,
        (norm("PlayerObject"), norm("updatePlayerForce")): 7,
    }
    def target_order(r):
        cls_key, method_key = norm(r["class"]), norm(r["method"])
        hot_rank = hot_path.get((cls_key, method_key), 999)
        try:
            body_size = int(r.get("body_bytes") or 0)
        except (TypeError, ValueError):
            body_size = 0
        # Explicit update-path targets first; then larger gameplay bodies first.
        # Broma match confidence is only a tie-breaker, never the primary ranking.
        return (
            0 if hot_rank < 999 else 1,
            hot_rank,
            priority_rank.get(cls_key, len(priority)),
            -body_size,
            0 if "type-exact-unique" in r["broma_match_status"] else 1,
            r["class"], r["method"]
        )
    targeted.sort(key=target_order)

    manifest={
        "format":"falkana-targeted-ghidra-manifest-v1",
        "source_binary":"libcocos2dcpp.so from the selected Ghidra artifact",
        "address_field":"ghidra_entry from the matching inventory; do not substitute ELF VA",
        "target_count":len(targeted),
        "priority_classes":["PlayerObject","GJBaseGameLayer","GameObject","PlayLayer","GameManager","EffectGameObject","EffectObject","RingObject","MovingObject"],
        "targets":[{k:r.get(k,"") for k in ("class","method","ghidra_entry","elf_va","body_bytes","inventory_decompile_status","broma_match_status","broma_signature")} for r in targeted],
        "warning":"Targets are candidates; validate function identity and signature in Ghidra. No inferred class layout or ABI is applied."
    }
    (out/"targeted_extraction_manifest.json").write_text(json.dumps(manifest,indent=2)+"\n")

    write_csv(out/"class_coverage.csv",class_rows,
        ["class","iarte_header","iarte_cpp","ghidra_functions","geode_method_declarations","geode_member_declarations","coverage"])
    missing=[r for r in method_rows if r["status"]=="missing-ghidra-match"]
    write_csv(out/"missing_ghidra_candidates.csv",missing,
        ["class","method","iArtie_or_Broma","ghidra_candidate_count","ghidra_entries","broma_elf_va","broma_match_status","broma_signature","match_confidence","status","evidence"])
    write_csv(out/"function_coverage.csv",method_rows,
        ["class","method","iArtie_or_Broma","ghidra_candidate_count","ghidra_entries","broma_elf_va","broma_match_status","broma_signature","match_confidence","status","evidence"])
    write_csv(out/"targeted_extraction_candidates.csv",targeted,
        ["class","method","ghidra_entry","elf_va","reason","inventory_decompile_status","body_bytes","broma_match_status","broma_signature","evidence"])
    write_csv(out/"unknown_ghidra_class_methods.csv",unknown,
        ["class","name","entry","signature","body_bytes","decompile_status","reason"])

    summary={
        "iarte_headers":len(headers),"iarte_cpp_sources":len(sources),
        "iarte_classes":len(iarte_classes),"union_classes":len(all_class_keys),
        "ghidra_function_rows":len(gh),"geode_prototype_rows":len(bp),
        "geode_member_rows":len(bm),"classes_with_ghidra_functions":sum(bool(gh_by_class.get(k)) for k in all_class_keys),
        "expected_method_rows":len(method_rows),
        "candidate_found":sum(x["status"]=="candidate-found" for x in method_rows),
        "missing_method_name_matches":len(missing),
        "ambiguous_method_name_matches":sum(x["status"]=="ambiguous-ghidra-overload" for x in method_rows),
        "targeted_redecompile_candidates":len(targeted),
        "unclassified_ghidra_class_methods":len(unknown),
        "safety":"Candidate ranking only. iArtie is a reference; Broma declaration order is not Android object offset order. No inferred field types or ABI changes are applied."
    }
    (out/"coverage_summary.json").write_text(json.dumps(summary,indent=2)+"\n")
    print(json.dumps(summary,indent=2))

if __name__=="__main__":
    main()
