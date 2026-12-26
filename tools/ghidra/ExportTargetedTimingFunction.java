// Targeted evidence export for timing/physics functions in the Android ARM64 GD binary.
// Usage: <output-directory> [function-name] [entry-address-hex]
// Defaults target GJBaseGameLayer::getModifiedDelta at Ghidra address 0x00966168.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

public class ExportTargetedTimingFunction extends ghidra.app.script.GhidraScript {
    private String safe(String value) {
        return value.replaceAll("[^A-Za-z0-9_.-]", "_");
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 1) {
            throw new IllegalArgumentException("Usage: <output-directory> [function-name] [entry-address-hex]");
        }

        Path out = Paths.get(args[0]);
        Files.createDirectories(out);
        String targetName = args.length > 1 ? args[1] : "getModifiedDelta";
        String targetAddress = args.length > 2 ? args[2] : "00966168";

        Address address = toAddr(Long.parseUnsignedLong(targetAddress.replaceFirst("^0x", ""), 16));
        Function fn = currentProgram.getFunctionManager().getFunctionAt(address);
        if (fn == null) {
            java.util.List<Function> matches = getGlobalFunctions(targetName);
            fn = matches.isEmpty() ? null : matches.get(0);
        }
        if (fn == null) {
            throw new IllegalStateException("Target function not found: " + targetName + " @ " + address);
        }

        String stem = "0x" + fn.getEntryPoint().toString().replace(":", "_") + "_" + safe(fn.getName());
        Path pseudocode = out.resolve(stem + ".c");
        Path assembly = out.resolve(stem + ".asm.txt");
        Path references = out.resolve(stem + ".xrefs.txt");

        DecompInterface decomp = new DecompInterface();
        decomp.openProgram(currentProgram);
        try {
            DecompileResults result = decomp.decompileFunction(fn, 120, monitor);
            try (BufferedWriter w = Files.newBufferedWriter(pseudocode, StandardCharsets.UTF_8)) {
                w.write("// target=" + fn.getName() + " signature=" + fn.getSignature().getPrototypeString() + "\n");
                w.write("// entry=" + fn.getEntryPoint() + " body_bytes=" + fn.getBody().getNumAddresses() + "\n");
                if (result != null && result.decompileCompleted() && result.getDecompiledFunction() != null) {
                    w.write(result.getDecompiledFunction().getC());
                } else {
                    w.write("// DECOMPILATION_FAILED: " + (result == null ? "null result" : result.getErrorMessage()));
                }
            }

            try (BufferedWriter w = Files.newBufferedWriter(assembly, StandardCharsets.UTF_8)) {
                w.write("# " + fn.getSignature().getPrototypeString() + "\n");
                w.write("# entry=" + fn.getEntryPoint() + " body_bytes=" + fn.getBody().getNumAddresses() + "\n");
                InstructionIterator it = currentProgram.getListing().getInstructions(fn.getBody(), true);
                while (it.hasNext() && !monitor.isCancelled()) {
                    Instruction ins = it.next();
                    w.write(ins.getAddress() + "  " + ins.toString() + "\n");
                }
            }

            try (BufferedWriter w = Files.newBufferedWriter(references, StandardCharsets.UTF_8)) {
                w.write("TARGET " + fn.getName() + " " + fn.getEntryPoint() + "\n");
                w.write("CALLEES\n");
                for (Function callee : fn.getCalledFunctions(monitor)) {
                    w.write(callee.getEntryPoint() + " " + callee.getName() + " " +
                        callee.getSignature().getPrototypeString() + "\n");
                }
                w.write("CALLERS / XREFS\n");
                ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(fn.getEntryPoint());
                while (refs.hasNext() && !monitor.isCancelled()) {
                    Reference ref = refs.next();
                    Function caller = currentProgram.getFunctionManager().getFunctionContaining(ref.getFromAddress());
                    w.write(ref.getFromAddress() + " type=" + ref.getReferenceType() +
                        " caller=" + (caller == null ? "<no-function>" : caller.getName()) +
                        " caller_entry=" + (caller == null ? "<none>" : caller.getEntryPoint()) + "\n");
                }
            }
        } finally {
            decomp.dispose();
        }

        println("TARGETED TIMING EXPORT COMPLETE");
        println("Function: " + fn.getSignature().getPrototypeString() + " @ " + fn.getEntryPoint());
        println("Decompile: " + pseudocode);
        println("Disassembly: " + assembly);
        println("References: " + references);
    }
}
