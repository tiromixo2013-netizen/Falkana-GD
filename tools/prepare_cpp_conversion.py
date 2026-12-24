#!/usr/bin/env python3
"""Build a deterministic C++ porting queue from existing Ghidra APK artifacts.

This does not rename Ghidra pseudo-C to C++: it inventories real function bodies,
keeps their addresses/signatures/status, and separates unresolved functions.
"""
import argparse, csv, io, json, pathlib, zipfile, collections

PRIORITY = {
    'PlayerObject': ['update','updateMove','updateJump','flipGravity','ringJump','spiderTestJump','hitGround','collidedWithObjectInternal','addToYVelocity','setYVelocity'],
    'GJBaseGameLayer': ['update','checkCollisions','collisionCheckObjects','flipGravity'],
    'GameObject': ['update','getBoundingBox','getObjectRect'],
}

def rank(row):
    ns, name = row['namespace'], row['name']
    for group, names in PRIORITY.items():
        if ns == group:
            for i, key in enumerate(names):
                if name == key or name.startswith(key): return (0, i, ns, name)
    if row['decompile_status'] == 'success' and row['thunk'].lower() != 'true' and int(row['body_bytes'] or 0) >= 128:
        return (1, 0, ns, name)
    if row['decompile_status'] != 'success': return (2, 0, ns, name)
    return (3, 0, ns, name)

def main():
    ap=argparse.ArgumentParser()
    ap.add_argument('artifact', type=pathlib.Path)
    ap.add_argument('--out', type=pathlib.Path, required=True)
    a=ap.parse_args(); a.out.mkdir(parents=True, exist_ok=True)
    z=zipfile.ZipFile(a.artifact)
    summary={}; queue=[]; critical=[]
    for lib in ('libcocos2dcpp','libfmod'):
        base=f'Ghidra-Decompilation/{lib}/'
        raw=z.read(base+'functions.csv').decode('utf-8','replace')
        rows=list(csv.DictReader(io.StringIO(raw)))
        summary[lib]={'function_rows':len(rows),
                      'decompile_status':dict(collections.Counter(r['decompile_status'] for r in rows)),
                      'thunks':sum(r['thunk'].lower()=='true' for r in rows),
                      'non_thunk_success':sum(r['decompile_status']=='success' and r['thunk'].lower()!='true' for r in rows)}
        for r in rows:
            r['library']=lib; queue.append(r)
            if r['namespace'] in PRIORITY and any(r['name']==n or r['name'].startswith(n) for n in PRIORITY[r['namespace']]):
                critical.append(r)
    queue.sort(key=rank)
    fields=['library','entry','namespace','name','signature','body_bytes','thunk','decompile_status','decompiled_file']
    with (a.out/'cpp_port_queue.csv').open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=fields); w.writeheader(); w.writerows(queue)
    with (a.out/'critical_gameplay_functions.csv').open('w',newline='') as f:
        w=csv.DictWriter(f,fieldnames=fields); w.writeheader(); w.writerows(sorted(critical,key=rank))
    report=['# Falkana-GD C++ port preparation','',
      'Generated from the already-existing Ghidra artifact; no APK re-extraction was performed.','',
      'Important: Ghidra output is C-like decompiler pseudocode, not original C++ source. This queue does not falsely relabel it as compilable C++.','',
      '## Inventory']
    for lib,s in summary.items():
        report += [f"### {lib}",f"- Function rows: {s['function_rows']:,}",
          f"- Successful non-thunk bodies: {s['non_thunk_success']:,}",f"- Thunks: {s['thunks']:,}",
          f"- Status: {json.dumps(s['decompile_status'],ensure_ascii=False)}",'']
    report += ['## Critical gameplay functions','| Library | Address | Class | Function | Bytes | Decompiler |','|---|---:|---|---|---:|---|']
    for r in sorted(critical,key=rank):
        report.append(f"| {r['library']} | `0x{r['entry']}` | {r['namespace']} | `{r['name']}` | {int(r['body_bytes'] or 0):,} | {r['decompile_status']} |")
    report += ['', '## Conversion order',
      '1. Successfully decompiled gameplay functions: recover types/field offsets, translate semantics into typed C++, then compile and test.',
      '2. Failed gameplay functions: use exported ARM64 disassembly and call-site evidence; do not invent bodies.',
      '3. External-library thunks and tiny wrappers: keep as ABI bindings/stubs where appropriate; do not port them as gameplay logic.',
      '4. FMOD is a third-party audio runtime; preserve its ABI or replace it with an audio backend rather than porting vendor routines into gameplay C++.','']
    (a.out/'CONVERSION_README.md').write_text('\n'.join(report))
    (a.out/'summary.json').write_text(json.dumps(summary,indent=2))
    print(json.dumps(summary,indent=2)); print('critical gameplay rows:',len(critical))
if __name__=='__main__': main()
