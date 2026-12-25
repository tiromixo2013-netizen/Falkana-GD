#!/usr/bin/env python3
"""Join Ghidra priority queues with Geode 2.2081 declarations and ARM64 layout evidence."""
import argparse,csv,json,pathlib,collections
def read(path):
    with path.open(newline="",encoding="utf-8-sig") as f:return list(csv.DictReader(f))
def main():
    p=argparse.ArgumentParser()
    p.add_argument("--queue",type=pathlib.Path,required=True)
    p.add_argument("--prototypes",type=pathlib.Path,required=True)
    p.add_argument("--members",type=pathlib.Path,required=True)
    p.add_argument("--access",type=pathlib.Path,required=True)
    p.add_argument("--out",type=pathlib.Path,required=True)
    a=p.parse_args()
    queue=read(a.queue); prototypes=read(a.prototypes); members=read(a.members); access=read(a.access)
    proto={(x.get("class",""),x.get("method","")):x for x in prototypes}
    decl=collections.defaultdict(list)
    for x in members: decl[x.get("class","")].append(x)
    offsets=collections.defaultdict(list)
    for x in access: offsets[x.get("class","")].append(x)
    out=[]
    for f in queue:
        cls,name=f.get("namespace",""),f.get("name","")
        pinfo=proto.get((cls,name),{})
        out.append({
          "library":f.get("library",""),"entry":f.get("entry",""),"class":cls,"method":name,
          "ghidra_signature":f.get("signature",""),"decompile_status":f.get("decompile_status",""),
          "body_bytes":f.get("body_bytes",""),"geode_match_status":pinfo.get("match_status","no-declaration-match"),
          "geode_return":pinfo.get("broma_return",""),"geode_parameters":pinfo.get("broma_params",""),
          "geode_elf_va":pinfo.get("elf_va",""),"callable_typedef_supported":pinfo.get("callable_typedef_supported",""),
          "geode_declared_member_count":len(decl[cls]),"arm64_observed_offset_width_count":len(offsets[cls]),
          "arm64_decompiler_offset_matches":sum(x.get("decompiler_offset_match","").lower()=="true" for x in offsets[cls]),
          "conversion_gate":"typed-port-required" if pinfo.get("match_status")=="type-exact-unique" else "manual-abi-resolution"
        })
    fields=list(out[0]) if out else ["library","entry","class","method","conversion_gate"]
    with a.out.open("w",newline="",encoding="utf-8") as f:
        w=csv.DictWriter(f,fieldnames=fields);w.writeheader();w.writerows(out)
    counts=collections.Counter(x["conversion_gate"] for x in out)
    summary={"queued_gameplay_functions":len(out),"conversion_gate_counts":dict(counts),
      "geode_member_declarations":len(members),"arm64_member_access_rows":len(access),
      "policy":"Declarations and offsets are evidence only; this manifest does not generate fake function bodies or infer field offsets from Broma order."}
    a.out.with_name("geode_recovery_manifest_summary.json").write_text(json.dumps(summary,indent=2))
    print("Geode/ARM64 evidence join complete; shell invocation uses single-line continuations")\n    print(json.dumps(summary,indent=2))
if __name__=="__main__":main()
