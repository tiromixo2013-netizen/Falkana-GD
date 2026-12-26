// Ghidra post-script: split original GD shared-library functions into engine/game/third-party buckets.
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.address.Address;
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.*;

public class ExportEngineGameBoundary extends ghidra.app.script.GhidraScript {
    private String q(String s) {
        if (s == null) return "";
        return "\"" + s.replace("\"", "\"\"").replace("\r", " ").replace("\n", " ") + "\"";
    }
    private String bucket(Function f) {
        String ns = f.getParentNamespace().getName(true).toLowerCase(Locale.ROOT);
        String name = f.getName().toLowerCase(Locale.ROOT);
        String full = ns + "::" + name;
        if (ns.equals("global") || ns.equals("<global>")) {
            if (name.startsWith("cocos2d") || name.startsWith("cc")) return "engine_candidate";
            return "unclassified";
        }
        if (ns.startsWith("cocos2d") || ns.contains("cocos2d") ||
            ns.startsWith("cocos") || ns.startsWith("axmol") || ns.startsWith("ax::") ||
            ns.startsWith("spine") || ns.startsWith("renderer") || ns.startsWith("ui") ||
            ns.startsWith("extension") || ns.startsWith("kazmath") ||
            ns.startsWith("tinytmx") || ns.startsWith("pugixml") ||
            ns.startsWith("rapidjson") || ns.startsWith("xxhash") ||
            ns.startsWith("chipmunk") || ns.startsWith("box2d") ||
            ns.startsWith("b2") || ns.startsWith("freetype") ||
            ns.startsWith("fontconfig") || ns.startsWith("gl") ||
            ns.startsWith("egl") || ns.startsWith("vulkan")) return "engine_candidate";
        if (ns.startsWith("fmod") || ns.startsWith("FMOD".toLowerCase(Locale.ROOT)) ||
            ns.startsWith("vorbis") || ns.startsWith("ogg") || ns.startsWith("opus")) return "third_party_candidate";
        if (full.contains("cocos2d::") || name.startsWith("cc")) return "engine_candidate";
        return "game_candidate";
    }
    @Override public void run() throws Exception {
        String[] args=getScriptArgs();
        if(args.length<1) throw new IllegalArgumentException("Usage: <output-directory>");
        Path out=Paths.get(args[0]); Files.createDirectories(out);
        Map<Address,Function> byEntry=new HashMap<>();
        List<Function> funcs=new ArrayList<>();
        for(Function f: currentProgram.getFunctionManager().getFunctions(true)) {
            funcs.add(f); byEntry.put(f.getEntryPoint(),f);
        }
        Map<String,Integer> counts=new TreeMap<>();
        Path inv=out.resolve("engine_game_functions.csv");
        Path edges=out.resolve("engine_game_call_edges.csv");
        try(BufferedWriter w=Files.newBufferedWriter(inv,StandardCharsets.UTF_8)) {
            w.write("entry,name,namespace,signature,body_bytes,thunk,bucket\n");
            for(Function f:funcs) {
                String b=bucket(f); counts.put(b,counts.getOrDefault(b,0)+1);
                w.write(q(f.getEntryPoint().toString())+","+q(f.getName())+","+q(f.getParentNamespace().getName(true))+","+
                    q(f.getSignature().getPrototypeString())+","+f.getBody().getNumAddresses()+","+f.isThunk()+","+b+"\n");
            }
        }
        Map<String,Long> edgeCounts=new TreeMap<>();
        try(BufferedWriter w=Files.newBufferedWriter(edges,StandardCharsets.UTF_8)) {
            w.write("source_entry,source_name,source_bucket,target_entry,target_name,target_bucket,reference_type\n");
            for(Function src:funcs) {
                String sb=bucket(src);
                Iterator<Instruction> ins=currentProgram.getListing().getInstructions(src.getBody(),true);
                while(ins.hasNext()) {
                    Instruction instruction=ins.next();
                    for(Reference ref:currentProgram.getReferenceManager().getReferencesFrom(instruction.getAddress())) {
                        Function dst=currentProgram.getFunctionManager().getFunctionAt(ref.getToAddress());
                        if(dst==null) dst=currentProgram.getFunctionManager().getFunctionContaining(ref.getToAddress());
                        if(dst==null) continue;
                        String db=bucket(dst);
                        if(src.getEntryPoint().equals(dst.getEntryPoint())) continue;
                        String key=sb+"->"+db;
                        edgeCounts.put(key,edgeCounts.getOrDefault(key,0L)+1);
                        w.write(q(src.getEntryPoint().toString())+","+q(src.getName())+","+sb+","+
                            q(dst.getEntryPoint().toString())+","+q(dst.getName())+","+db+","+q(ref.getReferenceType().getName())+"\n");
                    }
                }
            }
        }
        try(BufferedWriter w=Files.newBufferedWriter(out.resolve("engine_game_boundary_summary.txt"),StandardCharsets.UTF_8)) {
            w.write("Input: "+currentProgram.getName()+"\nFunctions: "+funcs.size()+"\n\nFunction buckets (heuristic namespace classification):\n");
            for(String k:counts.keySet()) w.write(k+": "+counts.get(k)+"\n");
            w.write("\nCall/reference edges by bucket:\n");
            for(String k:edgeCounts.keySet()) w.write(k+": "+edgeCounts.get(k)+"\n");
            w.write("\nIMPORTANT: bucket labels are candidates, not proof of ownership. Review mixed/unknown namespaces and cross-boundary calls before extraction.\n");
        }
        println("Engine/game boundary export complete: "+funcs.size()+" functions; outputs in "+out);
    }
}
