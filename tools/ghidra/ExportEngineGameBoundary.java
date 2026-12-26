// Ghidra post-script: conservative engine/game/third-party boundary inventory.
// Namespace and import-name classifications are candidates, never proof of ownership.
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
    private static final Set<String> KNOWN_GAME_ENTRIES = new HashSet<>(Arrays.asList(
        "00680df0","00681070","006812c0","006d0b5c","006d7cb0","006dc284","006e5158","006e5fd0",
        "0072b290","00734c40","0073f4d8","0095846c","00960b04","00960b2c","00961abc","00961e40",
        "00962808","00963088","009631a0","00964370","00966168","0096e35c","0096ea88","00971a90",
        "009724c8","00972c54","00973818","0098caa0","0099c22c","0099cdc4","0099d1b4","0099d808",
        "009af240","009b4f00","009bf590"
    ));

    private String q(String s) {
        if (s == null) return "";
        return "\"" + s.replace("\"", "\"\"").replace("\r", " ").replace("\n", " ") + "\"";
    }
    private boolean startsAny(String s, String... prefixes) {
        for (String p : prefixes) if (s.startsWith(p)) return true;
        return false;
    }
    private String bucket(Function f) {
        String ns = f.getParentNamespace().getName(true).toLowerCase(Locale.ROOT);
        String name = f.getName().toLowerCase(Locale.ROOT);
        String entry = f.getEntryPoint().toString().toLowerCase(Locale.ROOT);
        if (KNOWN_GAME_ENTRIES.contains(entry)) return "game_candidate";

        if (startsAny(ns, "cocos2d", "cocos", "axmol", "ax::", "spine", "renderer", "ui",
            "extension", "kazmath", "tinytmx", "pugixml", "rapidjson", "xxhash",
            "chipmunk", "box2d", "b2", "freetype", "fontconfig")) return "engine_candidate";
        if (startsAny(ns, "fmod", "vorbis", "ogg", "opus")) return "third_party_candidate";

        // External imports are dependencies, not code owned by Geometry Dash.
        if (ns.equals("<external>")) {
            if (startsAny(name, "_zn4fmod", "fmod_", "fmod::", "_zn4ogg", "_zn6vorbis",
                "_zn4opus", "opus_", "vorbis_", "ogg_")) return "third_party_candidate";
            if (startsAny(name, "gl", "egl", "vk", "cocos2d", "ax")) return "engine_api_candidate";
            if (startsAny(name, "pthread_", "clock_", "time", "get", "set", "open", "close",
                "read", "write", "mmap", "munmap", "malloc", "free", "mem", "str", "dl",
                "android_", "jni", "__", "abort", "exit", "errno", "socket", "poll",
                "select", "pipe", "fcntl", "ioctl", "stat", "fstat", "access", "isatty",
                "tc", "sig", "raise", "sleep", "usleep", "nanosleep")) return "platform_api_candidate";
            return "external_unclassified";
        }

        // Explicitly named internal C++ methods can be classified; auto-generated FUN_ names cannot.
        if (!name.startsWith("fun_") && (name.contains("::") || name.startsWith("_zn"))) {
            if (startsAny(name, "_zn7cocos2d", "_zn8cocos2d", "_zn2ax")) return "engine_candidate";
            if (startsAny(name, "_zn4fmod", "_zn4ogg", "_zn6vorbis", "_zn4opus")) return "third_party_candidate";
            return "game_candidate";
        }
        return "unclassified";
    }
    @Override public void run() throws Exception {
        String[] args=getScriptArgs();
        if(args.length<1) throw new IllegalArgumentException("Usage: <output-directory>");
        Path out=Paths.get(args[0]); Files.createDirectories(out);
        List<Function> funcs=new ArrayList<>();
        for(Function f: currentProgram.getFunctionManager().getFunctions(true)) funcs.add(f);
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
                        if(dst==null || src.getEntryPoint().equals(dst.getEntryPoint())) continue;
                        String db=bucket(dst), key=sb+"->"+db;
                        edgeCounts.put(key,edgeCounts.getOrDefault(key,0L)+1);
                        w.write(q(src.getEntryPoint().toString())+","+q(src.getName())+","+sb+","+
                            q(dst.getEntryPoint().toString())+","+q(dst.getName())+","+db+","+q(ref.getReferenceType().getName())+"\n");
                    }
                }
            }
        }
        try(BufferedWriter w=Files.newBufferedWriter(out.resolve("engine_game_boundary_summary.txt"),StandardCharsets.UTF_8)) {
            w.write("Input: "+currentProgram.getName()+"\nFunctions: "+funcs.size()+
                "\n\nFunction buckets (conservative candidates; namespace/import heuristics plus 35 known gameplay targets):\n");
            for(String k:counts.keySet()) w.write(k+": "+counts.get(k)+"\n");
            w.write("\nCall/reference edges by bucket:\n");
            for(String k:edgeCounts.keySet()) w.write(k+": "+edgeCounts.get(k)+"\n");
            w.write("\nLIMITATION: most internal functions may remain unclassified because Ghidra names them FUN_<address>. "+
                "Do not interpret unclassified as engine code or game code. Use demangling, RTTI/vtables, xrefs, call graph and decompiler evidence for the next boundary pass.\n");
        }
        println("Conservative engine/game boundary export complete: "+funcs.size()+" functions; outputs in "+out);
    }
}
