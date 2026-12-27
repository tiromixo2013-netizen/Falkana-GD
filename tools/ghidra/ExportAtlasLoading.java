// Export the game's atlas registration and resource-loading path for Axmol migration.
// Usage: <output-directory>
import ghidra.app.decompiler.*;
import ghidra.program.model.address.*;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.io.*;
import java.util.*;

public class ExportAtlasLoading extends ghidra.app.script.GhidraScript {
    private String safe(String s) { return s.replaceAll("[^A-Za-z0-9_.-]", "_"); }
    private void add(Map<String,Function> out, Function f) {
        if (f != null) out.put(f.getEntryPoint().toString(), f);
    }
    private String dumpBytes(String address, int count) throws Exception {
        Address start = toAddr(address);
        byte[] bytes = new byte[count];
        int read = getBytes(start, bytes, count);
        StringBuilder out = new StringBuilder();
        out.append("0x").append(address).append(" read=").append(read).append("\\nHEX ");
        for (int i = 0; i < read; i++) out.append(String.format("%02x ", bytes[i] & 0xff));
        out.append("\\nASCII ");
        for (int i = 0; i < read; i++) {
            int b = bytes[i] & 0xff;
            if (b == 0) break;
            out.append(b >= 32 && b <= 126 ? (char)b : '.');
        }
        return out.append("\\n").toString();
    }
    private void export(Function f, DecompInterface d, Path out, Listing listing, BufferedWriter summary) throws Exception {
        String stem = "0x" + f.getEntryPoint() + "_" + safe(f.getName());
        DecompileResults r = d.decompileFunction(f, 120, monitor);
        String status = "failed";
        if (r != null && r.decompileCompleted() && r.getDecompiledFunction() != null) {
            Files.write(out.resolve(stem + ".c"), r.getDecompiledFunction().getC().getBytes(StandardCharsets.UTF_8));
            status = "decompiled";
        } else {
            Files.write(out.resolve(stem + ".error.txt"), (r == null ? "null result" : r.getErrorMessage()).getBytes(StandardCharsets.UTF_8));
        }
        try (BufferedWriter w = Files.newBufferedWriter(out.resolve(stem + ".asm.txt"), StandardCharsets.UTF_8)) {
            w.write("FUNCTION " + f.getName() + " @ " + f.getEntryPoint() + "\n");
            w.write("SIGNATURE " + f.getSignature().getPrototypeString() + "\n");
            for (Instruction i : listing.getInstructions(f.getBody(), true)) w.write(i.getAddress() + ": " + i + "\n");
        }
        try (BufferedWriter w = Files.newBufferedWriter(out.resolve(stem + ".xrefs.txt"), StandardCharsets.UTF_8)) {
            w.write("INCOMING REFERENCES\n");
            ReferenceIterator it = currentProgram.getReferenceManager().getReferencesTo(f.getEntryPoint());
            while (it.hasNext()) {
                Reference x = it.next();
                Function caller = currentProgram.getFunctionManager().getFunctionContaining(x.getFromAddress());
                w.write(x.getFromAddress() + " <- " + (caller == null ? "<none>" : caller.getName()) + "\n");
            }
            w.write("\nOUTGOING CALLS\n");
            for (Instruction i : listing.getInstructions(f.getBody(), true))
                for (Reference x : currentProgram.getReferenceManager().getReferencesFrom(i.getAddress())) {
                    if (!x.getReferenceType().isCall()) continue;
                    Function callee = currentProgram.getFunctionManager().getFunctionAt(x.getToAddress());
                    w.write(i.getAddress() + " -> " + x.getToAddress() + " " + (callee == null ? "<unresolved>" : callee.getName()) + "\n");
                }
        }
        summary.write(f.getEntryPoint() + "," + f.getName() + "," + f.getParentNamespace().getName(true) + "," + f.getBody().getNumAddresses() + "," + status + "\n");
        println("ATLAS EXPORT " + f.getEntryPoint() + " " + f.getName() + " " + status);
    }
    @Override public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 1) throw new IllegalArgumentException("Usage: <output-directory>");
        Path out = Paths.get(args[0]); Files.createDirectories(out);
        FunctionManager fm = currentProgram.getFunctionManager();
        Listing listing = currentProgram.getListing();
        Map<String,Function> targets = new LinkedHashMap<>();
        String[] anchors = {"006c4530", "0099ea34", "00c1baf4", "00c1a758", "00c1a718", "00c197b8", "00c34ed8", "00c0b430", "00c0b400", "00c0b2c4", "00c041a0", "00c09110", "00c062e8", "00c0950c", "00c067cc"};
        try (BufferedWriter anchorsOut = Files.newBufferedWriter(out.resolve("atlas_anchor_functions.txt"), StandardCharsets.UTF_8)) {
            for (String a : anchors) {
                Function f = fm.getFunctionAt(toAddr(a));
                anchorsOut.write("0x" + a + " => " + (f == null ? "NOT_FOUND" : f.getName()) + "\n");
                add(targets, f);
                if (f != null) {
                    ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(f.getEntryPoint());
                    while (refs.hasNext()) {
                        Function caller = fm.getFunctionContaining(refs.next().getFromAddress());
                        add(targets, caller);
                    }
                }
            }
        }
        FunctionIterator all = fm.getFunctions(true);
        while (all.hasNext()) {
            Function f = all.next();
            String n = f.getName().toLowerCase(Locale.ROOT).replace("_", "");
            String ns = f.getParentNamespace().getName(true).toLowerCase(Locale.ROOT);
            boolean atlasFunction = n.contains("loadassets") || n.contains("setuplayers") ||
                n.contains("addspriteframeswithfile") || n.contains("loadatlas") ||
                ns.contains("spriteframecache");
            boolean fileResolutionFunction = ns.contains("fileutils") ||
                n.contains("searchpaths") || n.contains("searchresolutions") ||
                n.contains("fullpathforfilename") || n.contains("fullpathfromrelativefile") ||
                n.contains("getpathforfilename") || n.contains("setdefaultresourcerootpath") ||
                n.contains("getwritablepath") || n.contains("sharedfileutils");
            if (atlasFunction || fileResolutionFunction) {
                add(targets, f);
                if (fileResolutionFunction) {
                    ReferenceIterator callers = currentProgram.getReferenceManager().getReferencesTo(f.getEntryPoint());
                    while (callers.hasNext()) add(targets, fm.getFunctionContaining(callers.next().getFromAddress()));
                }
            }
        }
        List<Function> first = new ArrayList<>(targets.values());
        for (Function parent : first) {
            for (Instruction i : listing.getInstructions(parent.getBody(), true)) {
                for (Reference x : currentProgram.getReferenceManager().getReferencesFrom(i.getAddress())) {
                    if (!x.getReferenceType().isCall()) continue;
                    Function callee = fm.getFunctionAt(x.getToAddress());
                    if (callee == null) callee = fm.getFunctionContaining(x.getToAddress());
                    add(targets, callee);
                }
            }
        }
        StringBuilder constants = new StringBuilder();
        for (String a : new String[] {"01019c98", "01019ca0", "0102a0a8", "010288a0"}) {
            constants.append(dumpBytes(a, 64));
        }
        Files.write(out.resolve("resource_resolution_constants.txt"), constants.toString().getBytes(StandardCharsets.UTF_8));
        DecompInterface d = new DecompInterface(); d.openProgram(currentProgram);
        try (BufferedWriter summary = Files.newBufferedWriter(out.resolve("atlas_loading_summary.csv"), StandardCharsets.UTF_8)) {
            summary.write("entry,name,namespace,body_bytes,decompile_status\n");
            for (Function f : targets.values()) { monitor.checkCancelled(); export(f, d, out, listing, summary); }
        } finally { d.dispose(); }
        Files.write(out.resolve("README.txt"), ("Atlas/resource-loading export from " + currentProgram.getName() +
            "\nAnchors: LoadingLayer::loadAssets (0x006c4530), GJBaseGameLayer::setupLayers (0x0099ea34), SpriteFrameCache, TextureCache, and CCFileUtils resource-resolution paths." +
            "\nIncludes callers of atlas registration methods, direct callees, and file search/resolution methods for HD/SD behavior recovery.\n").getBytes(StandardCharsets.UTF_8));
        println("Atlas loading export complete: " + targets.size() + " functions.");
    }
}