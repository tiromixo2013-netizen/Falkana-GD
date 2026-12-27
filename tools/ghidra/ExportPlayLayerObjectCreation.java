// Ghidra post-script: discover and export PlayLayer object-creation preparation/process routines.
// Usage: <output-directory>
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.mem.MemoryAccessException;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.symbol.*;
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.file.*;
import java.util.*;

public class ExportPlayLayerObjectCreation extends ghidra.app.script.GhidraScript {
    private String q(String s) { return "\"" + (s == null ? "" : s.replace("\"", "\"\"").replace("\r"," ").replace("\n"," ")) + "\""; }
    private String safe(String s) { return s.replaceAll("[^A-Za-z0-9_.-]", "_"); }

    private void add(Map<String,Function> map, Function f) {
        if (f != null) map.put(f.getEntryPoint().toString(), f);
    }

    private void export(Function fn, DecompInterface decomp, Listing listing, Path out,
                       BufferedWriter summary) throws Exception {
        String stem = "0x" + fn.getEntryPoint() + "_" + safe(fn.getName());
        String status = "failed";
        DecompileResults result = decomp.decompileFunction(fn, 120, monitor);
        if (result != null && result.decompileCompleted() && result.getDecompiledFunction() != null) {
            Files.write(out.resolve(stem + ".c"), result.getDecompiledFunction().getC().getBytes(StandardCharsets.UTF_8));
            status = "decompiled";
        } else {
            String error = result == null ? "null result" : result.getErrorMessage();
            Files.write(out.resolve(stem + ".decompile_error.txt"), error.getBytes(StandardCharsets.UTF_8));
        }
        try (BufferedWriter asm = Files.newBufferedWriter(out.resolve(stem + ".asm.txt"), StandardCharsets.UTF_8)) {
            asm.write("FUNCTION " + fn.getName() + " @ " + fn.getEntryPoint() + "\n");
            asm.write("SIGNATURE " + fn.getSignature().getPrototypeString() + "\n");
            asm.write("NAMESPACE " + fn.getParentNamespace().getName(true) + "\n");
            asm.write("BODY_BYTES " + fn.getBody().getNumAddresses() + "\n\n");
            for (Instruction ins : listing.getInstructions(fn.getBody(), true))
                asm.write(ins.getAddress() + ": " + ins.toString() + "\n");
        }
        try (BufferedWriter refs = Files.newBufferedWriter(out.resolve(stem + ".xrefs.txt"), StandardCharsets.UTF_8)) {
            refs.write("INCOMING REFERENCES\n");
            ReferenceIterator incoming = currentProgram.getReferenceManager().getReferencesTo(fn.getEntryPoint());
            while (incoming.hasNext()) {
                Reference r = incoming.next();
                Function caller = currentProgram.getFunctionManager().getFunctionContaining(r.getFromAddress());
                refs.write(r.getFromAddress() + " <- " + (caller == null ? "<none>" : caller.getName()) + "\n");
            }
            refs.write("\nOUTGOING CALLS\n");
            for (Instruction ins : listing.getInstructions(fn.getBody(), true)) {
                for (Reference r : currentProgram.getReferenceManager().getReferencesFrom(ins.getAddress())) {
                    if (!r.getReferenceType().isCall()) continue;
                    Function callee = currentProgram.getFunctionManager().getFunctionAt(r.getToAddress());
                    refs.write(ins.getAddress() + " -> " + r.getToAddress() + " " +
                        (callee == null ? "<unresolved>" : callee.getName()) + "\n");
                }
            }
        }
        summary.write(q(fn.getEntryPoint().toString()) + "," + q(fn.getName()) + "," +
            q(fn.getParentNamespace().getName(true)) + "," + fn.getBody().getNumAddresses() + "," + status + "\n");
        println("OBJECT-CREATION EXPORT " + fn.getEntryPoint() + " " + fn.getName() + " " + status);
    }

    private void exportColorSelectorTable(Path out) throws Exception {
        Address base = toAddr("00fc3680");
        try (BufferedWriter table = Files.newBufferedWriter(
                out.resolve("gameobject_color_selector_table.csv"), StandardCharsets.UTF_8)) {
            table.write("index,address,value_decimal,value_hex\n");
            for (int i = 0; i < 8; i++) {
                Address cell = base.add(i * 4L);
                int value = currentProgram.getMemory().getInt(cell);
                table.write(i + "," + cell + "," + value + ",0x" +
                    Integer.toHexString(value) + "\n");
            }
        }
        try (BufferedWriter refs = Files.newBufferedWriter(
                out.resolve("gameobject_color_selector_table.xrefs.txt"), StandardCharsets.UTF_8)) {
            for (int i = 0; i < 8; i++) {
                Address cell = base.add(i * 4L);
                refs.write("CELL " + i + " @ " + cell + "\n");
                ReferenceIterator incoming = currentProgram.getReferenceManager().getReferencesTo(cell);
                while (incoming.hasNext()) {
                    Reference ref = incoming.next();
                    Function caller = currentProgram.getFunctionManager()
                        .getFunctionContaining(ref.getFromAddress());
                    refs.write("  " + ref.getFromAddress() + " <- " +
                        (caller == null ? "<none>" : caller.getName()) + "\n");
                }
            }
        }
        println("Exported GameObject color selector table at " + base);
    }

    private void exportHSVDelimiterStrings(Path out) throws Exception {
        String[][] strings = {
            {"hsvFromString_delimiter", "0107a380"},
            {"objectFromVector_missing_hsv_fallback", "010288a0"}
        };
        try (BufferedWriter writer = Files.newBufferedWriter(
                out.resolve("gameobject_hsv_delimiter_strings.txt"), StandardCharsets.UTF_8)) {
            for (String[] item : strings) {
                Address address = toAddr(item[1]);
                writer.write(item[0] + " @ " + address + ": ");
                for (int i = 0; i < 64; i++) {
                    byte value = currentProgram.getMemory().getByte(address.add(i));
                    if (value == 0) break;
                    int ch = value & 0xff;
                    writer.write(ch >= 32 && ch <= 126 ? Character.toString((char) ch) : String.format("\\x%02x", ch));
                }
                writer.write("\n");
            }
        }
        println("Exported HSV delimiter string bytes.");
    }

    private void exportHSVDefaultAggregates(Path out) throws Exception {
        String[][] constants = {
            {"hsvFromString_empty_return", "01341820"},
            {"objectFromVector_hsv_compare_default", "01342070"}
        };
        try (BufferedWriter writer = Files.newBufferedWriter(
                out.resolve("gameobject_hsv_default_aggregates.txt"), StandardCharsets.UTF_8)) {
            for (String[] item : constants) {
                Address address = toAddr(item[1]);
                writer.write(item[0] + " @ " + address + "\n");
                byte[] raw = new byte[16];
                try {
                    currentProgram.getMemory().getBytes(address, raw);
                    ByteBuffer bytes = ByteBuffer.wrap(raw).order(ByteOrder.LITTLE_ENDIAN);
                    float a = bytes.getFloat(0);
                    float b = bytes.getFloat(4);
                    float c = bytes.getFloat(8);
                    int flags = bytes.getInt(12);
                    writer.write("status=readable\nhex=");
                    for (byte value : raw) writer.write(String.format("%02x", value & 0xff));
                    writer.write("\nfloat32[0..2]=" + a + "," + b + "," + c);
                    writer.write("\nword3=0x" + Integer.toHexString(flags));
                    writer.write("\nbytes12..15=" + (raw[12] & 0xff) + "," +
                        (raw[13] & 0xff) + "," + (raw[14] & 0xff) + "," + (raw[15] & 0xff));
                } catch (MemoryAccessException ex) {
                    MemoryBlock block = currentProgram.getMemory().getBlock(address);
                    writer.write("status=unreadable");
                    writer.write("\nblock=" + (block == null ? "unmapped" : block.getName()));
                    writer.write("\ninitialized=" + (block != null && block.isInitialized()));
                    writer.write("\nreason=" + ex.getMessage());
                }
                writer.write("\n\n");
            }
        }
        println("Exported HSV 16-byte default aggregates.");
    }

    private void exportObjectToolboxStringBlocks(Path out) throws Exception {
        // Include every initialized .rodata region referenced by the factory table.
        // Current ARM64 xrefs span 0x00fa1c70 through 0x00fe9be8.
        Address lower = toAddr("00fa0000");
        Address upper = toAddr("00ff0000");
        try (BufferedWriter manifest = Files.newBufferedWriter(
                out.resolve("objecttoolbox_string_blocks.txt"), StandardCharsets.UTF_8)) {
            for (MemoryBlock block : currentProgram.getMemory().getBlocks()) {
                Address start = block.getStart();
                Address end = block.getEnd();
                if (end.compareTo(lower) < 0 || start.compareTo(upper) >= 0) continue;
                Address selectedStart = start.compareTo(lower) < 0 ? lower : start;
                Address selectedEnd = end.compareTo(upper) >= 0 ? upper.subtract(1) : end;
                long length = selectedEnd.subtract(selectedStart) + 1;
                manifest.write(block.getName() + " " + selectedStart + "-" + selectedEnd +
                    " length=" + length + " initialized=" + block.isInitialized() + "\\n");
                if (!block.isInitialized() || length <= 0 || length > 2_000_000) continue;
                byte[] raw = new byte[(int) length];
                currentProgram.getMemory().getBytes(selectedStart, raw);
                String filename = "objecttoolbox_strings_" + selectedStart + ".bin";
                Files.write(out.resolve(filename), raw);
                manifest.write("  file=" + filename + "\\n");
            }
        }
        println("Exported initialized string-data blocks used by ObjectToolbox::init.");
    }

    private void exportFactoryFloatConstants(Path out) throws Exception {
        String[][] constants = {
            {"DAT_00756200", "00756200"},
            {"DAT_00756208", "00756208"}
        };
        try (BufferedWriter writer = Files.newBufferedWriter(
                out.resolve("gameobject_factory_float_constants.csv"), StandardCharsets.UTF_8)) {
            writer.write("symbol,address,value_decimal,value_hex\n");
            for (String[] item : constants) {
                Address address = toAddr(item[1]);
                byte[] raw = new byte[4];
                currentProgram.getMemory().getBytes(address, raw);
                float value = ByteBuffer.wrap(raw).order(ByteOrder.LITTLE_ENDIAN).getFloat();
                writer.write(item[0] + "," + address + "," + value + "," +
                    Float.toHexString(value) + "\n");
            }
        }
        println("Exported GameObject factory float constants.");
    }

    @Override public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 1) throw new IllegalArgumentException("Usage: <output-directory>");
        Path out = Paths.get(args[0]);
        Files.createDirectories(out);
        exportColorSelectorTable(out);
        exportFactoryFloatConstants(out);
        exportObjectToolboxStringBlocks(out);
        exportHSVDelimiterStrings(out);
        exportHSVDefaultAggregates(out);
        Map<String,Function> targets = new LinkedHashMap<>();
        FunctionManager fm = currentProgram.getFunctionManager();
        Function init = fm.getFunctionAt(toAddr("006e5fd0"));
        if (init == null) throw new IllegalStateException("PlayLayer::init not found at 0x006e5fd0");

        // Search symbols without assuming C++ demangling succeeded.
        FunctionIterator all = fm.getFunctions(true);
        while (all.hasNext()) {
            Function f = all.next();
            String n = f.getName().toLowerCase(Locale.ROOT).replace("_", "");
            String namespace = f.getParentNamespace().getName(true).toLowerCase(Locale.ROOT);
            if (n.contains("preparecreateobjectsfromsetup") ||
                n.contains("processcreateobjectsfromsetup") ||
                n.contains("createobjectsfromsetup") ||
                n.contains("hsvfromstring") ||
                n.contains("intkeytoframe") ||
                namespace.contains("objecttoolbox")) add(targets, f);
        }

        // Include every direct callee of PlayLayer::init. The call inventory lets us
        // identify stripped FUN_* targets by their actual body and cross-references.
        Listing listing = currentProgram.getListing();
        try (BufferedWriter calls = Files.newBufferedWriter(out.resolve("playlayer_init_direct_callees.csv"), StandardCharsets.UTF_8)) {
            calls.write("call_site,target_entry,target_name,namespace,body_bytes\n");
            for (Instruction ins : listing.getInstructions(init.getBody(), true)) {
                for (Reference r : currentProgram.getReferenceManager().getReferencesFrom(ins.getAddress())) {
                    if (!r.getReferenceType().isCall()) continue;
                    Function callee = fm.getFunctionAt(r.getToAddress());
                    if (callee == null) callee = fm.getFunctionContaining(r.getToAddress());
                    if (callee == null) continue;
                    add(targets, callee);
                    calls.write(q(ins.getAddress().toString()) + "," + q(callee.getEntryPoint().toString()) + "," +
                        q(callee.getName()) + "," + q(callee.getParentNamespace().getName(true)) + "," +
                        callee.getBody().getNumAddresses() + "\n");
                }
            }
        }

        // Export direct callees of any matching named object-creation routines as well.
        List<Function> firstWave = new ArrayList<>(targets.values());
        for (Function parent : firstWave) {
            for (Instruction ins : listing.getInstructions(parent.getBody(), true)) {
                for (Reference r : currentProgram.getReferenceManager().getReferencesFrom(ins.getAddress())) {
                    if (!r.getReferenceType().isCall()) continue;
                    Function callee = fm.getFunctionAt(r.getToAddress());
                    if (callee == null) callee = fm.getFunctionContaining(r.getToAddress());
                    if (callee != null && targets.size() < 220) add(targets, callee);
                }
            }
        }

        DecompInterface decomp = new DecompInterface();
        decomp.openProgram(currentProgram);
        int count = 0;
        try (BufferedWriter summary = Files.newBufferedWriter(out.resolve("playlayer_object_creation_summary.csv"), StandardCharsets.UTF_8)) {
            summary.write("entry,name,namespace,body_bytes,decompile_status\n");
            for (Function fn : targets.values()) {
                monitor.checkCancelled();
                export(fn, decomp, listing, out, summary);
                count++;
            }
        } finally { decomp.dispose(); }
        Files.write(out.resolve("README.txt"), ("Input: " + currentProgram.getName() +
            "\nPlayLayer init: " + init.getEntryPoint() + " " + init.getName() +
            "\nExported functions: " + count +
            "\nTargets include matching object-creation symbols and direct init callees, plus one direct-call expansion from matching symbols. " +
            "ObjectToolbox namespace methods and intKeyToFrame are included with one direct-call expansion to recover factory-key-to-frame lookup behavior. " +
            "Stripped FUN_* names are retained for manual body/xref classification.\n").getBytes(StandardCharsets.UTF_8));
        println("PlayLayer object creation export complete: " + count + " functions.");
    }
}
