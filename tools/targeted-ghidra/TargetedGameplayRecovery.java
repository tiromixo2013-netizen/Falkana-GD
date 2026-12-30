// Targeted second-pass Ghidra recovery for functions whose full C decompilation
// failed with "Overriding symbol with different type size".
// Usage: <output-directory>
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.data.DataType;
import ghidra.program.model.data.Undefined;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.mem.MemoryBlock;
import ghidra.program.model.listing.Variable;
import ghidra.program.model.listing.VariableStorage;
import ghidra.program.model.pcode.HighFunction;
import ghidra.program.model.pcode.PcodeOpAST;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import ghidra.program.model.symbol.SourceType;
import ghidra.program.model.symbol.Symbol;
import ghidra.program.model.symbol.SymbolIterator;
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Iterator;

public class TargetedGameplayRecovery extends ghidra.app.script.GhidraScript {
    private static final String[][] TARGETS = {
        // Core movement and physics functions that failed in the full-library pass.
        {"0072B290", "PlayerObject", "updateMove"},
        {"00734C40", "PlayerObject", "updateJump"},
        {"0073BC08", "PlayerObject", "ringJump"},
        {"00735D68", "PlayerObject", "spiderTestJumpY"},
        {"00736864", "PlayerObject", "spiderTestJumpX"},
        {"0072A718", "PlayerObject", "startDashing"},
        {"007293D4", "PlayerObject", "boostPlayer"},
        {"0072DCC4", "PlayerObject", "togglePlayerScale"},
        {"0072E7D8", "PlayerObject", "flipGravity"},
        {"00730828", "PlayerObject", "toggleSwingMode"},
        {"00730BB4", "PlayerObject", "toggleSpiderMode"},
        {"00730F50", "PlayerObject", "toggleFlyMode"},
        {"00731214", "PlayerObject", "toggleBirdMode"},
        {"007314A8", "PlayerObject", "toggleDartMode"},
        {"0073173C", "PlayerObject", "toggleRollMode"},
        {"00731898", "PlayerObject", "toggleRobotMode"},
        {"00726D9C", "PlayerObject", "playSpiderDashEffect"},
        {"00989B64", "GJBaseGameLayer", "teleportPlayer"},
        {"0098A348", "GJBaseGameLayer", "toggleDualMode"},
        {"0098B734", "GJBaseGameLayer", "collisionCheckObjects"},
        {"00994970", "GJBaseGameLayer", "checkCollisions"},
        // Narrowphase consumer for section/global collision-block buckets.
        {"0095B57C", "GJBaseGameLayer", "checkCollisionBlocks"},
        // Object lifecycle and visual/effect routines from the failed set.
        // Verified lifecycle functions: recover exact removal order before wiring deletion.
        {"0098B248", "GJBaseGameLayer", "destroyObject"},
        {"00960B54", "GJBaseGameLayer", "removeObjectFromSection"},
        {"007448F4", "GameObject", "destroyObject"},
        {"00741CD8", "GameObject", "~GameObject"},
        {"00AB2CE4", "GameObject", "playDestroyObjectAnim"},
        {"006CC088", "PlayLayer", "playEndAnimationToPos"},
        {"006CDAD8", "PlayLayer", "applyEnterEffect"},
        {"006CE0A0", "PlayLayer", "updateVisibility"},
        {"00728DB0", "PlayerObject", "playingEndEffect"},
        {"007BE578", "LevelEditorLayer", "findAndSelectObject"},
        {"00AE5700", "GJBaseGameLayer", "createMultiTriggerItems"}
    };

    private String safe(String value) {
        return value.replaceAll("[^A-Za-z0-9_.-]", "_");
    }

    private String csv(String value) {
        if (value == null) value = "";
        return "\"" + value.replace("\"", "\"\"").replace("\n", " ") + "\"";
    }

    private void writeVariables(Path path, Function fn) throws Exception {
        try (BufferedWriter w = Files.newBufferedWriter(path, StandardCharsets.UTF_8)) {
            w.write("name,data_type,type_bytes,storage_bytes,valid,source,storage,stack,register\n");
            for (Variable v : fn.getLocalVariables()) {
                VariableStorage storage = v.getVariableStorage();
                int storageSize = storage == null || storage.isBadStorage() ? -1 : storage.size();
                w.write(csv(v.getName()) + "," + csv(v.getDataType().getName()) + "," +
                    v.getDataType().getLength() + "," + storageSize + "," + v.isValid() + "," +
                    csv(v.getSource().toString()) + "," + csv(String.valueOf(storage)) + "," +
                    v.isStackVariable() + "," + v.isRegisterVariable() + "\n");
            }
        }
    }

    private int resetLocalTypes(Function fn) {
        int changed = 0;
        for (Variable v : fn.getLocalVariables()) {
            VariableStorage storage = v.getVariableStorage();
            if (storage == null || storage.isBadStorage() || !storage.isValid()) continue;
            int size = storage.size();
            if (size < 1) continue;
            DataType current = v.getDataType();
            if (current.getLength() == size && Undefined.isUndefined(current)) continue;
            try {
                v.setDataType(Undefined.getUndefinedDataType(size), false, true, SourceType.ANALYSIS);
                changed++;
            } catch (Exception e) {
                println("RESET_LOCAL_FAILED " + v.getName() + " storage=" + storage +
                    " type=" + current.getName() + " size=" + size + " error=" + e.getMessage());
            }
        }
        return changed;
    }

    private static class Attempt {
        String cCode;
        String pcode;
        String error;
        boolean completed;
    }

    private Attempt runDecompiler(Function fn, String style, int timeoutSeconds) {
        DecompInterface decomp = new DecompInterface();
        Attempt attempt = new Attempt();
        try {
            decomp.setSimplificationStyle(style);
            decomp.toggleSyntaxTree(true);
            decomp.toggleCCode(style.equals("decompile"));
            decomp.openProgram(currentProgram);
            DecompileResults result = decomp.decompileFunction(fn, timeoutSeconds, monitor);
            attempt.completed = result != null && result.decompileCompleted();
            attempt.error = result == null ? "null result" : result.getErrorMessage();
            if (result != null && result.getDecompiledFunction() != null)
                attempt.cCode = result.getDecompiledFunction().getC();
            HighFunction high = result == null ? null : result.getHighFunction();
            if (high != null) {
                StringBuilder pcode = new StringBuilder();
                Iterator<PcodeOpAST> ops = high.getPcodeOps();
                while (ops.hasNext() && !monitor.isCancelled()) {
                    PcodeOpAST op = ops.next();
                    pcode.append(op.getSeqnum().getTarget()).append(" ").append(op.toString()).append("\n");
                }
                attempt.pcode = pcode.toString();
            }
            decomp.flushCache();
            return attempt;
        } finally {
            decomp.dispose();
        }
    }

    private String exportAttempt(Path out, Function fn, String style, int timeoutSeconds) throws Exception {
        Attempt result = runDecompiler(fn, style, timeoutSeconds);
        String stem = "0x" + fn.getEntryPoint().toString().replace(":", "_") + "_" + safe(fn.getName());
        if (result != null && result.completed && result.cCode != null) {
            Path file = out.resolve(stem + "_" + safe(style) + ".c");
            try (BufferedWriter w = Files.newBufferedWriter(file, StandardCharsets.UTF_8)) {
                w.write("// target=" + fn.getParentNamespace().getName() + "::" + fn.getName() + "\n");
                w.write("// signature=" + fn.getSignature().getPrototypeString() + "\n");
                w.write("// entry=" + fn.getEntryPoint() + " body_bytes=" + fn.getBody().getNumAddresses() + "\n");
                w.write(result.cCode);
            }
            println("DECOMPILE_C_SUCCESS " + fn.getName() + " style=" + style);
            return "C";
        }

        if (result != null && result.pcode != null) {
            Path file = out.resolve(stem + "_" + safe(style) + ".pcode.txt");
            try (BufferedWriter w = Files.newBufferedWriter(file, StandardCharsets.UTF_8)) {
                w.write("# target=" + fn.getParentNamespace().getName() + "::" + fn.getName() + "\n");
                w.write("# signature=" + fn.getSignature().getPrototypeString() + "\n");
                w.write(result.pcode);
            }
            println("PCODE_SUCCESS " + fn.getName() + " style=" + style);
            return "PCODE";
        }

        String error = result == null ? "null result" : result.error;
        println("DECOMPILE_FAILED " + fn.getName() + " style=" + style + " error=" + error);
        return "FAILED";
    }

    private void exportAssemblyAndReferences(Path out, Function fn) throws Exception {
        String stem = "0x" + fn.getEntryPoint().toString().replace(":", "_") + "_" + safe(fn.getName());
        try (BufferedWriter w = Files.newBufferedWriter(out.resolve(stem + ".asm.txt"), StandardCharsets.UTF_8)) {
            w.write("# " + fn.getSignature().getPrototypeString() + "\n");
            w.write("# entry=" + fn.getEntryPoint() + " body_bytes=" + fn.getBody().getNumAddresses() + "\n");
            InstructionIterator it = currentProgram.getListing().getInstructions(fn.getBody(), true);
            while (it.hasNext() && !monitor.isCancelled()) {
                Instruction ins = it.next();
                w.write(ins.getAddress() + "  " + ins.toString() + "\n");
            }
        }
        try (BufferedWriter w = Files.newBufferedWriter(out.resolve(stem + ".xrefs.txt"), StandardCharsets.UTF_8)) {
            w.write("TARGET " + fn.getParentNamespace().getName() + "::" + fn.getName() + " " + fn.getEntryPoint() + "\n");
            w.write("CALLEES\n");
            for (Function callee : fn.getCalledFunctions(monitor))
                w.write(callee.getEntryPoint() + " " + callee.getName() + " " + callee.getSignature().getPrototypeString() + "\n");
            w.write("CALLERS\n");
            ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(fn.getEntryPoint());
            while (refs.hasNext() && !monitor.isCancelled()) {
                Reference ref = refs.next();
                Function caller = currentProgram.getFunctionManager().getFunctionContaining(ref.getFromAddress());
                w.write(ref.getFromAddress() + " caller=" + (caller == null ? "<none>" : caller.getName()) +
                    " caller_entry=" + (caller == null ? "<none>" : caller.getEntryPoint()) + "\n");
            }
        }
    }


    private void exportIndirectFunction(Path out, Path report, String pointerAddress, String label) throws Exception {
        Address slot = toAddr(Long.parseUnsignedLong(pointerAddress, 16));
        long raw = getLong(slot);
        Address target = toAddr(raw);
        Function fn = currentProgram.getFunctionManager().getFunctionAt(target);
        if (fn == null) fn = currentProgram.getFunctionManager().getFunctionContaining(target);
        try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8,
                java.nio.file.StandardOpenOption.APPEND)) {
            w.write("\nINDIRECT_TARGET " + label + " slot=" + slot + " raw=0x" +
                Long.toUnsignedString(raw, 16) + " resolved=" + target + "\n");
            if (fn == null) {
                w.write("INDIRECT_TARGET_FUNCTION_NOT_FOUND\n");
                println("INDIRECT_TARGET_FUNCTION_NOT_FOUND " + label + " slot=" + slot + " raw=0x" +
                    Long.toUnsignedString(raw, 16));
                return;
            }
            w.write("FUNCTION " + fn.getParentNamespace().getName() + "::" + fn.getName() +
                " entry=" + fn.getEntryPoint() + " bytes=" + fn.getBody().getNumAddresses() + "\n");
            println("INDIRECT_TARGET_RESOLVED " + label + " -> " + fn.getEntryPoint() + " " + fn.getName());
        }
        String stem = "0x" + fn.getEntryPoint().toString().replace(":", "_") + "_" + safe(fn.getName());
        writeVariables(out.resolve(stem + ".variables.csv"), fn);
        exportAssemblyAndReferences(out, fn);
        String status = exportAttempt(out, fn, "decompile", 240);
        if ("FAILED".equals(status)) status = exportAttempt(out, fn, "normalize", 240);
        if ("FAILED".equals(status)) status = exportAttempt(out, fn, "firstpass", 240);
        try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8,
                java.nio.file.StandardOpenOption.APPEND)) {
            w.write("INDIRECT_TARGET_FINAL_STATUS " + status + "\n");
        }
    }


    private void exportFunctionAtAddress(Path out, Path report, String addressText, String label) throws Exception {
        Address address = toAddr(Long.parseUnsignedLong(addressText, 16));
        Function fn = currentProgram.getFunctionManager().getFunctionAt(address);
        if (fn == null) fn = currentProgram.getFunctionManager().getFunctionContaining(address);
        try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8,
                java.nio.file.StandardOpenOption.APPEND)) {
            w.write("\nDIRECT_TARGET " + label + " requested=" + address + "\n");
            if (fn == null) {
                w.write("DIRECT_TARGET_FUNCTION_NOT_FOUND\n");
                println("DIRECT_TARGET_FUNCTION_NOT_FOUND " + label + " @ " + address);
                return;
            }
            w.write("FUNCTION " + fn.getParentNamespace().getName() + "::" + fn.getName() +
                " entry=" + fn.getEntryPoint() + " bytes=" + fn.getBody().getNumAddresses() + "\n");
        }
        writeVariables(out.resolve("0x" + fn.getEntryPoint() + "_" + safe(fn.getName()) + ".variables.csv"), fn);
        exportAssemblyAndReferences(out, fn);
        String status = exportAttempt(out, fn, "decompile", 240);
        if ("FAILED".equals(status)) status = exportAttempt(out, fn, "normalize", 240);
        if ("FAILED".equals(status)) status = exportAttempt(out, fn, "firstpass", 240);
        try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8,
                java.nio.file.StandardOpenOption.APPEND)) {
            w.write("DIRECT_TARGET_FINAL_STATUS " + status + "\n");
        }
    }

    private void exportReferenceSites(Path out, Path report, String addressText, String label, long slotDelta) throws Exception {
        Address target = toAddr(Long.parseUnsignedLong(addressText, 16));
        Path file = out.resolve("REFERENCE_SITES_" + safe(label) + ".txt");
        int count = 0;
        try (BufferedWriter w = Files.newBufferedWriter(file, StandardCharsets.UTF_8)) {
            w.write("REFERENCE SITES " + label + " target=" + target + "\n");
            ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(target);
            while (refs.hasNext() && !monitor.isCancelled()) {
                Reference ref = refs.next();
                Address from = ref.getFromAddress();
                Address candidateBase = null;
                try {
                    if (Long.compareUnsigned(from.getOffset(), slotDelta) >= 0)
                        candidateBase = from.subtract(slotDelta);
                } catch (Exception ignored) {}
                long raw = 0;
                boolean readable = false;
                try { raw = getLong(from); readable = true; } catch (Exception ignored) {}
                w.write("from=" + from + " type=" + ref.getReferenceType() +
                    " source=" + ref.getSource() + " raw=" +
                    (readable ? "0x" + Long.toUnsignedString(raw, 16) : "<unreadable>") +
                    " candidate_vtable_base_for_delta_0x" + Long.toHexString(slotDelta) +
                    "=" + candidateBase + "\n");
                for (int offset = -16; offset <= 16; offset += 8) {
                    try {
                        Address probe = from.add(offset);
                        try { w.write("  qword[" + probe + "]=0x" + Long.toUnsignedString(getLong(probe), 16) + "\n"); }
                        catch (Exception ignored) { w.write("  qword[" + probe + "]=<unreadable>\n"); }
                    } catch (Exception ignored) {
                        w.write("  qword[offset=" + offset + "]=<out-of-address-range>\n");
                    }
                }
                count++;
            }
            w.write("COUNT " + count + "\n");
        }
        try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8, java.nio.file.StandardOpenOption.APPEND)) {
            w.write("\nREFERENCE_SITE_EXPORT " + label + " count=" + count + " file=" + file.getFileName() + "\n");
        }
        println("REFERENCE_SITE_EXPORT " + label + " count=" + count);
    }

    // Discover class-related RTTI/vtable symbols even when Ghidra did not
    // create a demangled "vtable for ..." symbol. Record every class symbol,
    // then dump likely vtable/typeinfo candidates without guessing the slot.
    private void exportNamedVtables(Path out, Path report) throws Exception {
        int classSymbols = 0;
        int tableCandidates = 0;
        SymbolIterator symbols = currentProgram.getSymbolTable().getAllSymbols(true);
        Path inventory = out.resolve("GJBASEGAMELAYER_SYMBOL_INVENTORY.txt");
        try (BufferedWriter w = Files.newBufferedWriter(inventory, StandardCharsets.UTF_8)) {
            while (symbols.hasNext() && !monitor.isCancelled()) {
                Symbol symbol = symbols.next();
                String name = symbol.getName();
                String lower = name.toLowerCase();
                if (!lower.contains("gjbasegamelayer") && !lower.contains("gameobject")) continue;
                classSymbols++;
                ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(symbol.getAddress());
                int refCount = 0;
                while (refs.hasNext()) { refs.next(); refCount++; }
                w.write("symbol=" + name + " address=" + symbol.getAddress() +
                    " references=" + refCount + "\n");
                if (!(lower.contains("vtable") || lower.contains("_ztv") ||
                      lower.contains("typeinfo") || lower.contains("type_info"))) continue;
                tableCandidates++;
                Address base = symbol.getAddress();
                Path file = out.resolve("VTABLE_CANDIDATE_" + safe(name) + "_" + base + ".txt");
                try (BufferedWriter table = Files.newBufferedWriter(file, StandardCharsets.UTF_8)) {
                    table.write("symbol=" + name + " address=" + base + "\n");
                    for (int offset = 0; offset <= 0x800 && !monitor.isCancelled(); offset += 8) {
                        Address slot = base.add(offset);
                        try {
                            long raw = getLong(slot);
                            Address target = toAddr(raw);
                            Function fn = currentProgram.getFunctionManager().getFunctionAt(target);
                            if (fn == null) fn = currentProgram.getFunctionManager().getFunctionContaining(target);
                            table.write(String.format("offset=0x%03x slot=%s raw=0x%s target=%s function=%s\n",
                                offset, slot, Long.toUnsignedString(raw, 16), target,
                                fn == null ? "<unresolved>" : fn.getName()));
                        } catch (Exception e) {
                            table.write(String.format("offset=0x%03x unreadable=%s\n", offset, e.getMessage()));
                        }
                    }
                }
                w.write("candidate_file=" + file.getFileName() + "\n");
            }
        }
        try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8,
                java.nio.file.StandardOpenOption.APPEND)) {
            w.write("\nGJBASEGAME_LAYER_SYMBOL_COUNT " + classSymbols +
                " TABLE_OR_RTTI_CANDIDATES " + tableCandidates +
                " INVENTORY_FILE " + inventory.getFileName() + "\n");
        }
        println("GJBASEGAME_LAYER_SYMBOL_COUNT " + classSymbols +
            " TABLE_OR_RTTI_CANDIDATES " + tableCandidates);
    }

    // Raw aligned qword scan: references to virtual targets are often not
    // represented as Ghidra references when ELF data was not typed as pointers.
    // reorderObjectSection dispatches through vtable byte offset +0x510.
    private void scanRawFunctionPointers(Path out, Path report, String addressText, String label, long slotDelta) throws Exception {
        Address target = toAddr(Long.parseUnsignedLong(addressText, 16));
        int matches = 0;
        Path file = out.resolve("RAW_POINTER_SCAN_" + safe(label) + ".txt");
        try (BufferedWriter w = Files.newBufferedWriter(file, StandardCharsets.UTF_8)) {
            w.write("RAW POINTER SCAN target=" + target + " expected_vtable_slot_delta=0x" + Long.toHexString(slotDelta) + "\\n");
            for (MemoryBlock block : currentProgram.getMemory().getBlocks()) {
                if (!block.isInitialized() || !block.isRead()) continue;
                Address start = block.getStart();
                long length = block.getSize();
                long first = start.getOffset();
                long aligned = (first + 7L) & ~7L;
                long end = first + length;
                for (long off = aligned; Long.compareUnsigned(off, end - 8L) <= 0 && !monitor.isCancelled(); off += 8L) {
                    Address slot = toAddr(off);
                    long raw;
                    try { raw = getLong(slot); } catch (Exception e) { continue; }
                    if (raw != target.getOffset()) continue;
                    matches++;
                    Address base = null;
                    try { if (Long.compareUnsigned(off, slotDelta) >= 0) base = toAddr(off - slotDelta); } catch (Exception ignored) {}
                    w.write("MATCH slot=" + slot + " raw=0x" + Long.toUnsignedString(raw, 16) +
                        " candidate_vtable_base=" + (base == null ? "<underflow>" : base.toString()) + "\\n");
                    for (int delta = -32; delta <= 32; delta += 8) {
                        try { w.write("  qword[" + slot.add(delta) + "]=0x" + Long.toUnsignedString(getLong(slot.add(delta)), 16) + "\\n"); }
                        catch (Exception ignored) {}
                    }
                }
            }
            w.write("MATCH_COUNT " + matches + "\\n");
        }
        try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8, java.nio.file.StandardOpenOption.APPEND)) {
            w.write("\\nRAW_POINTER_SCAN " + label + " matches=" + matches + " file=" + file.getFileName() + "\\n");
        }
        println("RAW_POINTER_SCAN " + label + " matches=" + matches);
    }


    // Export the raw bytes and IEEE-754 interpretation of a known float
    // constant, plus all references, without relying on Ghidra's guessed type.
    private void exportFloatConstant(Path out, String addressText, String label) throws Exception {
        Address address = toAddr(Long.parseUnsignedLong(addressText, 16));
        byte[] bytes = getBytes(address, 4);
        if (bytes == null || bytes.length != 4) {
            throw new IllegalStateException("Unable to read four bytes for constant " + label + " at " + address);
        }
        int bits = java.nio.ByteBuffer.wrap(bytes)
            .order(java.nio.ByteOrder.LITTLE_ENDIAN).getInt();
        float value = Float.intBitsToFloat(bits);
        Path file = out.resolve("CONSTANT_" + safe(label) + "_" + address + ".txt");
        try (BufferedWriter w = Files.newBufferedWriter(file, StandardCharsets.UTF_8)) {
            w.write("label=" + label + "\\naddress=" + address + "\\n");
            w.write(String.format("bytes=%02x %02x %02x %02x\\n", bytes[0]&255, bytes[1]&255, bytes[2]&255, bytes[3]&255));
            w.write(String.format("u32=0x%08x\\nfloat=%s\\n", bits, Float.toString(value)));
            MemoryBlock block = currentProgram.getMemory().getBlock(address);
            w.write("memory_block=" + (block == null ? "<none>" : block.getName()) + "\\n");
            ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(address);
            while (refs.hasNext()) {
                Reference ref = refs.next();
                w.write("reference_from=" + ref.getFromAddress() + " type=" +
                    ref.getReferenceType() + " source=" + ref.getSource() + "\\n");
            }
        }
        println("CONSTANT_EXPORTED " + label + " @ " + address + " float=" + value);
    }

    private void exportFunctionsByName(Path out, Path report, String fragment) throws Exception {
        int matches = 0;
        FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
        while (it.hasNext() && !monitor.isCancelled()) {
            Function fn = it.next();
            String fullName = fn.getParentNamespace().getName() + "::" + fn.getName();
            if (!fn.getName().contains(fragment) && !fullName.contains(fragment)) continue;
            matches++;
            try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8,
                    java.nio.file.StandardOpenOption.APPEND)) {
                w.write("\nNAME_MATCH " + fragment + " -> " + fullName + " entry=" + fn.getEntryPoint() +
                    " bytes=" + fn.getBody().getNumAddresses() + "\n");
            }
            String stem = "0x" + fn.getEntryPoint().toString().replace(":", "_") + "_" + safe(fn.getName());
            writeVariables(out.resolve(stem + ".variables.csv"), fn);
            exportAssemblyAndReferences(out, fn);
            String status = exportAttempt(out, fn, "decompile", 240);
            if ("FAILED".equals(status)) status = exportAttempt(out, fn, "normalize", 240);
            if ("FAILED".equals(status)) status = exportAttempt(out, fn, "firstpass", 240);
            try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8,
                    java.nio.file.StandardOpenOption.APPEND)) {
                w.write("NAME_MATCH_FINAL_STATUS " + status + "\n");
            }
        }
        try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8,
                java.nio.file.StandardOpenOption.APPEND)) {
            w.write("\nNAME_MATCH_COUNT " + fragment + " " + matches + "\n");
        }
        println("NAME_MATCH_COUNT " + fragment + " " + matches);
    }
    // Export only PlayerObject lifecycle entry points; avoid dumping the entire class.
    private void exportPlayerObjectLifecycleFunctions(Path out, Path report) throws Exception {
        String[] fragments = {"PlayerObject", "init", "reset", "create", "spawn", "revive", "respawn", "startDashing"};
        int matches = 0;
        FunctionIterator it = currentProgram.getFunctionManager().getFunctions(true);
        while (it.hasNext() && !monitor.isCancelled()) {
            Function fn = it.next();
            if (!fn.getParentNamespace().getName().equals("PlayerObject")) continue;
            String name = fn.getName();
            boolean selected = name.equals("PlayerObject");
            for (int i = 1; i < fragments.length && !selected; i++)
                selected = name.toLowerCase().contains(fragments[i].toLowerCase());
            if (!selected) continue;
            matches++;
            String fullName = fn.getParentNamespace().getName() + "::" + name;
            try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8,
                    java.nio.file.StandardOpenOption.APPEND)) {
                w.write("PLAYEROBJECT_LIFECYCLE_MATCH " + fullName + " entry=" + fn.getEntryPoint() +
                    " bytes=" + fn.getBody().getNumAddresses() + "\\n");
            }
            String stem = "0x" + fn.getEntryPoint().toString().replace(":", "_") + "_" + safe(name);
            writeVariables(out.resolve(stem + ".variables.csv"), fn);
            exportAssemblyAndReferences(out, fn);
            String status = exportAttempt(out, fn, "decompile", 240);
            if ("FAILED".equals(status)) status = exportAttempt(out, fn, "normalize", 240);
            if ("FAILED".equals(status)) status = exportAttempt(out, fn, "firstpass", 240);
            try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8,
                    java.nio.file.StandardOpenOption.APPEND)) {
                w.write("PLAYEROBJECT_LIFECYCLE_FINAL_STATUS " + fullName + " " + status + "\\n");
            }
        }
        try (BufferedWriter w = Files.newBufferedWriter(report, StandardCharsets.UTF_8,
                java.nio.file.StandardOpenOption.APPEND)) {
            w.write("\\nPLAYEROBJECT_LIFECYCLE_MATCH_COUNT " + matches + "\\n");
        }
        println("PLAYEROBJECT_LIFECYCLE_MATCH_COUNT " + matches);
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 1) throw new IllegalArgumentException("Usage: <output-directory>");
        Path out = Paths.get(args[0]);
        Files.createDirectories(out);
        Path summary = out.resolve("TARGETED_RECOVERY_SUMMARY.txt");

        try (BufferedWriter report = Files.newBufferedWriter(summary, StandardCharsets.UTF_8)) {
            report.write("Targeted gameplay second-pass decompilation\n");
            report.write("Program: " + currentProgram.getName() + "\n");
            for (String[] target : TARGETS) {
                if (monitor.isCancelled()) break;
                Address address = toAddr(Long.parseUnsignedLong(target[0], 16));
                Function fn = currentProgram.getFunctionManager().getFunctionAt(address);
                if (fn == null) {
                    report.write("MISSING " + target[1] + "::" + target[2] + " @ " + address + "\n");
                    continue;
                }
                String stem = "0x" + fn.getEntryPoint().toString().replace(":", "_") + "_" + safe(fn.getName());
                report.write("\nFUNCTION " + target[1] + "::" + target[2] + " " + fn.getEntryPoint() +
                    " bytes=" + fn.getBody().getNumAddresses() + "\n");
                writeVariables(out.resolve(stem + ".variables-before.csv"), fn);
                exportAssemblyAndReferences(out, fn);

                String status = exportAttempt(out, fn, "decompile", 120);
                if ("FAILED".equals(status)) {
                    int changed;
                    int tx = currentProgram.startTransaction("Reset local variable type locks for targeted recovery");
                    try {
                        changed = resetLocalTypes(fn);
                    } finally {
                        currentProgram.endTransaction(tx, true);
                    }
                    report.write("LOCAL_TYPES_RESET " + changed + "\n");
                    writeVariables(out.resolve(stem + ".variables-after-reset.csv"), fn);
                    status = exportAttempt(out, fn, "decompile", 240);
                }
                if ("FAILED".equals(status)) status = exportAttempt(out, fn, "normalize", 240);
                if ("FAILED".equals(status)) status = exportAttempt(out, fn, "firstpass", 240);
                report.write("FINAL_STATUS " + status + "\n");
            }
            exportIndirectFunction(out, summary, "0132e6f0", "mIDCompSort comparator");
            exportFunctionAtAddress(out, summary, "00995d80", "sortSectionVector");
            exportFunctionAtAddress(out, summary, "006e5158", "PlayLayer::resetLevel");
            // Section-bucket lifecycle: reset, relocation, and player collision-block refresh.
            exportFunctionAtAddress(out, summary, "0098a930", "GJBaseGameLayer::resetLevelVariables");
            exportFunctionAtAddress(out, summary, "00960b54", "GJBaseGameLayer::removeObjectFromSection");
            exportFunctionAtAddress(out, summary, "00960d08", "GJBaseGameLayer::reorderObjectSection");
            exportFunctionAtAddress(out, summary, "00960d40", "GJBaseGameLayer::updatePlayerCollisionBlocks");
            exportFunctionAtAddress(out, summary, "009614c8", "GJBaseGameLayer::updateObjectSection");
            exportFunctionAtAddress(out, summary, "00960e4c", "GJBaseGameLayer::updateCollisionBlocks");
            // Resolve virtual lifecycle slots found in the recovered GameObject vtable.
            // Object vptr is the Itanium address point (symbol + 0x10):
            // vptr+0x208 => symbol+0x218 removeMeAndCleanup;
            // vptr+0x510 => symbol+0x520 deactivateObject for GameObject,
            // while GJBaseGameLayer's corresponding slot is addToSection.
            exportFunctionAtAddress(out, summary, "00bcaa54", "removeMeAndCleanup");
            exportFunctionAtAddress(out, summary, "007414e8", "GameObject::deactivateObject");
            exportFunctionAtAddress(out, summary, "00bcaa24", "CCNode::removeFromParentAndCleanup");
            exportFunctionAtAddress(out, summary, "00741070", "GameObject::setVisible");
            exportFunctionAtAddress(out, summary, "00741ba8", "EnhancedGameObject::deactivateObject override");
            exportFunctionsByName(out, summary, "removeGlow");
            exportFunctionsByName(out, summary, "removeSpecial");
            exportFunctionsByName(out, summary, "deleteObject");
            exportFunctionsByName(out, summary, "waitForAnimationTrigger");
            exportFloatConstant(out, "009614c4", "updateCollisionBlocks section scale clamp");
            exportFunctionAtAddress(out, summary, "00761284", "GJBaseGameLayer::removePlayerCollisionBlock");
            // Resolve named lifecycle/section routines from Ghidra's symbol database;
            // do not assume unverified addresses or equate these routines with destruction.
            exportFunctionsByName(out, summary, "removeObject");
            exportFunctionsByName(out, summary, "removeCheckpoint");
            exportFunctionsByName(out, summary, "onDisableObject");
            exportFunctionsByName(out, summary, "addUIObject");
            exportFunctionsByName(out, summary, "updateExtendedCollision");
            exportFunctionsByName(out, summary, "handleAction");
            exportFunctionsByName(out, summary, "reorderObjectSection");
            // Complete the requested PlayerObject movement bundle: resolve every overload by symbol name.
            exportFunctionsByName(out, summary, "updateTimeMod");
            exportFunctionsByName(out, summary, "updateRotation");
            exportFunctionsByName(out, summary, "updateShipRotation");
            exportFunctionsByName(out, summary, "updateSlopeRotation");
            // Constructor/init/reset paths are needed to establish initial mode and movement state.
            exportPlayerObjectLifecycleFunctions(out, summary);
            // ResetObject calls this central mode transition; export its complete body next pass.
            exportFunctionAtAddress(out, summary, "00730a6c", "PlayerObject::switchedToMode");

            exportFunctionsByName(out, summary, "addToSection");
            exportReferenceSites(out, summary, "00978b60", "addToSection", 0x510L);
            scanRawFunctionPointers(out, summary, "00978b60", "addToSection", 0x510L);
            exportNamedVtables(out, summary);
            // GameObject::destroyObject dispatches through vptr+0x380. Resolve every
            // inherited/overridden setOpacity implementation at the matching ABI slot
            // before treating this call as visibility-only lifecycle work.
            exportFunctionsByName(out, summary, "setOpacity");
            // Locate GameObject destructor entries in raw read-only data even when RTTI/vtable names are stripped.
            scanRawFunctionPointers(out, summary, "00741cd8", "GameObject_complete_destructor_vtable_entries", 0L);
            scanRawFunctionPointers(out, summary, "00741e0c", "GameObject_base_destructor_vtable_entries", 0L);
            // Ordered gameplay action phases: recover complete bodies, callees, callers and variable storage.
            exportFunctionsByName(out, summary, "processAreaActions");
            exportFunctionsByName(out, summary, "processTransformActions");
            exportFunctionsByName(out, summary, "processRotationActions");
            exportFunctionsByName(out, summary, "processDynamicObjectActions");
            exportFunctionsByName(out, summary, "processPlayerFollowActions");
            exportFunctionsByName(out, summary, "processAdvancedFollowActions");
            exportFunctionsByName(out, summary, "processFollowActions");
            // Lifecycle follow-up: resolve EnhancedGameObject vptr+0x728 and parent removeChild dispatch.
            exportFunctionAtAddress(out, summary, "00ab0ccc", "updateSyncedAnimation");
            exportFunctionAtAddress(out, summary, "00c16784", "CCNode_removeChild_virtual_0x218");
            exportFunctionAtAddress(out, summary, "00bcaa74", "CCNode_removeChild_base");
            // Actual three-argument CCNode::removeChild implementation reached by removeFromParentAndCleanup.
            exportFunctionAtAddress(out, summary, "00bcc9ec", "CCNode_removeChild_cleanup_impl");
            // Trace the child-detachment implementation: it owns array removal and the child release decision.
            exportFunctionAtAddress(out, summary, "00bcc920", "CCNode_detachChild_impl");
            // Inspect the actual CCArray removal/release path and both CCObject destructor variants.
            exportFunctionAtAddress(out, summary, "00bd4618", "CCArray_removeObject");
            exportFunctionAtAddress(out, summary, "00bd4620", "CCArray_removeObjectAtIndex");
            exportFunctionAtAddress(out, summary, "00bd4628", "CCArray_removeObjectAtIndexChild");
            // Follow CCArray inline wrappers to the real refcount-mutating C implementations.
            exportFunctionAtAddress(out, summary, "00c21774", "ccArrayRemoveObject_impl");
            exportFunctionAtAddress(out, summary, "00c212d8", "ccArrayRemoveObjectAtIndex_impl");
            exportFunctionAtAddress(out, summary, "00c21348", "ccArrayRemoveObjectAtIndexChild_impl");
            exportFunctionAtAddress(out, summary, "00c2149c", "ccArrayRemoveAllObjects_impl");
            exportFunctionAtAddress(out, summary, "00bd2970", "CCObject_regular_destructor");
            exportFunctionAtAddress(out, summary, "00bd2a28", "CCObject_deleting_destructor");
            exportFunctionAtAddress(out, summary, "00bd2ac4", "CCObject_release");

            exportFunctionAtAddress(out, summary, "00bcd1a8", "CCNode_cleanup");
            // GameObject deleting destructor: verify whether it calls operator delete(this).
            exportFunctionAtAddress(out, summary, "00741e0c", "GameObject_deleting_destructor");
            // Reference-counting ownership path used by CCNode child removal.
            exportFunctionsByName(out, summary, "CCObject");
            // Autorelease ownership: pool manager, pool lifetime and array retain/release callers.
            exportFunctionsByName(out, summary, "CCPoolManager");
            exportFunctionsByName(out, summary, "CCAutoreleasePool");
            exportFunctionsByName(out, summary, "ccArray");
            // Recover callees that own shared object/group/command mutations.
            exportFunctionAtAddress(out, summary, "0099c22c", "processAreaEffects");
            exportFunctionAtAddress(out, summary, "00983aa8", "processAdvancedFollowAction");
            exportFunctionAtAddress(out, summary, "00962884", "prepareTransformParent");
            exportFunctionAtAddress(out, summary, "00962dd0", "claimMoveAction");
            exportFunctionAtAddress(out, summary, "0096e04c", "claimRotationAction");
            exportFunctionAtAddress(out, summary, "009aec0c", "getMoveCommandNode");
            exportFunctionAtAddress(out, summary, "009a9be0", "getTempGroupCommand");
            exportFunctionAtAddress(out, summary, "00b6b9cc", "stepTransformCommand");
            exportFunctionAtAddress(out, summary, "00963528", "getRotateCommandAngleDelta");
            // Nested mutation and geometry helpers exposed by the previous callee pass.
            exportFunctionAtAddress(out, summary, "00b6bd78", "EnterEffectInstance::updateTransitions");
            exportFunctionAtAddress(out, summary, "0095c2d0", "applyPositionLimits");
            exportFunctionAtAddress(out, summary, "00962f04", "moveObjects");
            exportFunctionAtAddress(out, summary, "00963034", "moveObject");
            // Area-effect value and group handlers: preserve the exact group/action fan-out.
            exportFunctionAtAddress(out, summary, "00b6bc60", "EnterEffectInstance::setValue");
            exportFunctionAtAddress(out, summary, "0095846c", "GJBaseGameLayer::getEnterEasingValue");
            exportFunctionAtAddress(out, summary, "00961abc", "processAreaFadeGroupAction");
            exportFunctionAtAddress(out, summary, "00961e40", "processAreaTintGroupAction");
            exportFunctionAtAddress(out, summary, "00970b50", "processAreaMoveGroupAction");
            exportFunctionAtAddress(out, summary, "009724c8", "processAreaRotateGroupAction");
            exportFunctionAtAddress(out, summary, "00973818", "processAreaTransformGroupAction");
            // Advanced-follow dependencies: key/group resolution, physics snapshots and transforms.
            exportFunctionAtAddress(out, summary, "00960a10", "GJBaseGameLayer::getSpecialKey");
            exportFunctionAtAddress(out, summary, "00960b04", "GJBaseGameLayer::getTargetGroup");
            exportFunctionAtAddress(out, summary, "0095d980", "GJBaseGameLayer::tryGetMainObject");
            exportFunctionAtAddress(out, summary, "0095d2bc", "GJBaseGameLayer::getGroup");
            exportFunctionAtAddress(out, summary, "009837f0", "getSavedPosition");
            exportFunctionAtAddress(out, summary, "00963768", "getFollowSpeedVal");
            exportFunctionAtAddress(out, summary, "00962808", "GJBaseGameLayer::rotateObject");
            exportFunctionAtAddress(out, summary, "009628ec", "GJBaseGameLayer::rotateObjects");
            exportFunctionAtAddress(out, summary, "00980b00", "GJGameState::getGameObjectPhysics");
            // Area rotation/transform fan-out helpers and target-origin resolution.
            exportFunctionAtAddress(out, summary, "00971a90", "rotateAreaObjects");
            exportFunctionAtAddress(out, summary, "00972c54", "transformAreaObjects");
            exportFunctionAtAddress(out, summary, "00960b2c", "getTargetGroupOrigin");
            // Area tint color pipeline.
            exportFunctionAtAddress(out, summary, "00680df0", "transformColor");
            exportFunctionAtAddress(out, summary, "006812c0", "getMultipliedHSV");
            exportFunctionAtAddress(out, summary, "00681070", "multipliedColorValue");
            exportFunctionAtAddress(out, summary, "009bf590", "activeColorForIndex");
            exportFunctionAtAddress(out, summary, "0074a0f8", "hasSecondaryColor");
            // Advanced-follow position and physics mutation dependencies.
            exportFunctionAtAddress(out, summary, "0095fc30", "tryGetObject");
            exportFunctionAtAddress(out, summary, "0074ac60", "getLastPosition");
            exportFunctionAtAddress(out, summary, "00963938", "modifyObjectPhysics");
            exportFunctionAtAddress(out, summary, "009634c8", "convertToClosestDirection");
            exportFunctionAtAddress(out, summary, "007440d8", "getUnmodifiedPosition");
            exportFunctionAtAddress(out, summary, "00681e94", "fast_rand_0_1");
            exportFunctionAtAddress(out, summary, "00992848", "advancedFollowInsertionSort");


        }
        println("TARGETED GAMEPLAY RECOVERY COMPLETE: " + summary);
    }
}
