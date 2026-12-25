#!/usr/bin/env python3
"""Deterministic triage of existing Ghidra exports; never labels pseudo-C as C++."""
import argparse,csv,io,json,pathlib,re,zipfile,collections
PRIORITY={
"PlayerObject":["updateMove","updateJump","update","flipGravity","ringJump","spiderTestJump","hitGround","collidedWithObjectInternal","addToYVelocity","setYVelocity"],
"GJBaseGameLayer":["checkCollisions","collisionCheckObjects","update","flipGravity"],
"GameObject":["getBoundingBox","getObjectRect","update"],
"PlayLayer":["update","resetLevel","levelComplete"],
"GameManager":["update","reloadAll"]}
CALL=re.compile(r"\b([A-Za-z_]\w*)\s*\(")
def main():
 p=argparse.ArgumentParser()
 p.add_argument("artifact",type=pathlib.Path);p.add_argument("--out",type=pathlib.Path,required=True);p.add_argument("--source-root",type=pathlib.Path)
 a=p.parse_args();a.out.mkdir(parents=True,exist_ok=True)
 z=zipfile.ZipFile(a.artifact);names=set(z.namelist());by_basename=collections.defaultdict(list)
 for member in names: by_basename[pathlib.PurePosixPath(member).name].append(member)
 rows=[];stats={};bodies={}
 for lib in ("libcocos2dcpp","libfmod"):
  base=f"Ghidra-Decompilation/{lib}/"
  try: rs=list(csv.DictReader(io.StringIO(z.read(base+"functions.csv").decode("utf-8","replace"))))
  except KeyError: continue
  stats[lib]={"functions":len(rs),"statuses":dict(collections.Counter(x.get("decompile_status","") for x in rs)),"thunks":sum(x.get("thunk","").lower()=="true" for x in rs)}
  for r in rs:
   r["library"]=lib
   for k in ("namespace","name","entry","body_bytes","thunk","decompile_status","decompiled_file"):r[k]=r.get(k) or ""
   rel=r["decompiled_file"]
   if rel:
    candidates=[base+rel,rel]
    candidates.extend(by_basename.get(pathlib.PurePosixPath(rel).name,[]))
    for candidate in candidates:
     if candidate in names:
      try:bodies[(lib,r["entry"])]=z.read(candidate).decode("utf-8","replace")
      except Exception:pass
      break
   rows.append(r)
 incoming=collections.Counter();edges=[]
 for r in rows:
  body=bodies.get((r["library"],r["entry"]),"")
  for callee in sorted(set(CALL.findall(body))):
   edges.append([r["library"],r["entry"],r["namespace"],r["name"],callee]);incoming[callee]+=1
 def body_size(r):
  try:return int((r.get("body_bytes") or "0").strip(),0)
  except ValueError:return 0
 def rank(r):
  for ci,(cls,methods) in enumerate(PRIORITY.items()):
   if r["namespace"]==cls:
    for mi,m in enumerate(methods):
     if r["name"]==m or r["name"].startswith(m):return (0,ci,mi)
  if r["decompile_status"]=="success" and r["thunk"].lower()!="true" and body_size(r)>=128:return (1,-incoming[r["name"]])
  if r["decompile_status"]!="success":return (2,0)
  return (3,0)
 rows.sort(key=rank);critical=[r for r in rows if r["namespace"] in PRIORITY]
 fields=["library","entry","namespace","name","signature","body_bytes","thunk","decompile_status","decompiled_file"]
 for filename,data in (("function_recovery_queue.csv",rows),("critical_gameplay_queue.csv",critical)):
  with (a.out/filename).open("w",newline="") as f:
   w=csv.DictWriter(f,fieldnames=fields,extrasaction="ignore");w.writeheader();w.writerows(data)
 with (a.out/"function_call_edges.csv").open("w",newline="") as f:
  w=csv.writer(f);w.writerow(["library","caller_address","class","caller","callee"]);w.writerows(edges)
 cpp=list(a.source_root.rglob("*.cpp")) if a.source_root and a.source_root.exists() else []
 summary={"libraries":stats,"call_edges":len(edges),"decompiled_bodies_loaded":len(bodies),"critical_gameplay_rows":len(critical),"existing_cpp_files":len(cpp)}
 (a.out/"summary.json").write_text(json.dumps(summary,indent=2))
 report=["# Falkana batch recovery triage","","Existing Ghidra artifact only; no APK re-extraction or full Ghidra run.",
 "Decompiler pseudo-C is not guaranteed compilable C++; no blind extension rename or semantic conversion.","","## Inventory"]
 for lib,s in stats.items():report += [f"### {lib}",f"- Function rows: {s['functions']}",f"- Thunks: {s['thunks']}",f"- Statuses: {json.dumps(s['statuses'],sort_keys=True)}",""]
 report += [f"- Decompiled bodies loaded: {len(bodies)}",f"- Call edges extracted from available decompiler bodies: {len(edges)}",f"- Existing C++ source files: {len(cpp)}","",
 "## Recovery policy","1. Prioritize gameplay methods and their dependencies.","2. Recover exact types and ABI from Ghidra, ARM64, and Geode evidence.",
 "3. Run Clang on typed C++ ports, not raw pseudo-C.","4. Keep engine/audio imports as adapters where possible.","5. Promote only after compile and regression tests."]
 (a.out/"BATCH_RECOVERY_REPORT.md").write_text("\n".join(report))
 print(json.dumps(summary,indent=2))
if __name__=="__main__":main()
