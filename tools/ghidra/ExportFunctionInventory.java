// Ghidra post-script: exports a machine-readable function inventory and optional decompilation.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.listing.Function;
import ghidra.util.task.TaskMonitor;
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Iterator;

public class ExportFunctionInventory extends ghidra.app.script.GhidraScript {
    private String csv(String s) {
        if (s == null) return "";
        return "\"" + s.replace("\"", "\"\"").replace("\r", " ").replace("\n", " ") + "\"";
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 1) throw new IllegalArgumentException("Usage: <output-directory> [decompile-all]");
        Path out = Paths.get(args[0]);
        Files.createDirectories(out);
        boolean decompileAll = args.length > 1 && Boolean.parseBoolean(args[1]);
        Path cDir = out.resolve("decompiled");
        if (decompileAll) Files.createDirectories(cDir);

        DecompInterface decomp = new DecompInterface();
        decomp.openProgram(currentProgram);
        int count = 0, decompiled = 0, failed = 0;
        try (BufferedWriter csv = Files.newBufferedWriter(out.resolve("functions.csv"), StandardCharsets.UTF_8)) {
            csv.write("entry,name,namespace,signature,body_bytes,thunk,decompile_status,decompiled_file\n");
            Iterator<Function> it = currentProgram.getFunctionManager().getFunctions(true).iterator();
            while (it.hasNext() && !monitor.isCancelled()) {
                Function fn = it.next();
                String entry = fn.getEntryPoint().toString();
                String name = fn.getName();
                String namespace = fn.getParentNamespace().getName(true);
                String signature = fn.getSignature().getPrototypeString();
                long bodyBytes = fn.getBody().getNumAddresses();
                String status = "not_requested";
                String outputName = "";
                if (decompileAll) {
                    DecompileResults result = decomp.decompileFunction(fn, 60, monitor);
                    boolean ok = result != null && result.decompileCompleted() && result.getDecompiledFunction() != null;
                    if (!ok && !monitor.isCancelled()) {
                        String firstError = result == null ? "null decompile result" : result.getErrorMessage();
                        println("RETRYING in fresh decompiler at " + entry + " (" + name + "): " + firstError);
                        decomp.dispose();
                        decomp = new DecompInterface();
                        decomp.openProgram(currentProgram);
                        result = decomp.decompileFunction(fn, 90, monitor);
                        ok = result != null && result.decompileCompleted() && result.getDecompiledFunction() != null;
                        if (ok) println("RETRY SUCCEEDED at " + entry + " (" + name + ")");
                    }
                    if (ok) {
                        outputName = "0x" + Long.toHexString(fn.getEntryPoint().getOffset()) + ".c";
                        Files.write(cDir.resolve(outputName), result.getDecompiledFunction().getC().getBytes(StandardCharsets.UTF_8));
                        status = "success";
                        decompiled++;
                    } else {
                        status = "failed";
                        failed++;
                        String error = result == null ? "null decompile result" : result.getErrorMessage();
                        println("DECOMPILATION FAILED at " + entry + " (" + name + "): " + error);
                    }
                }
                csv.write(entry + "," + csv(name) + "," + csv(namespace) + "," + csv(signature) + "," +
                    bodyBytes + "," + fn.isThunk() + "," + status + "," + csv(outputName) + "\n");
                count++;
                if ((count % 500) == 0) println("Indexed " + count + " functions; decompiled " + decompiled + "; failures " + failed);
            }
        } finally {
            decomp.dispose();
        }
        println("Function inventory complete: " + count + " functions; decompiled " + decompiled + "; failures " + failed);
        println("CSV: " + out.resolve("functions.csv"));
    }
}
