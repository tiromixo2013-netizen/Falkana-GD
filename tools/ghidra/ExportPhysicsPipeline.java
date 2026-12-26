// Ghidra post-script: export the simulation/trigger pipeline for focused analysis.
// Usage: <output-directory>
// Exports decompiler C, disassembly, and direct call references for each target.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.Listing;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import ghidra.util.task.TaskMonitor;
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.LinkedHashMap;
import java.util.Map;

public class ExportPhysicsPipeline extends ghidra.app.script.GhidraScript {
    private static final String[][] TARGETS = {
        {"0099d808", "GJBaseGameLayer_update"},
        {"009b4f00", "GJEffectManager_prepareMoveActions"},
        {"0099c22c", "GJBaseGameLayer_processAreaEffects"},
        {"0099cdc4", "GJBaseGameLayer_processAreaActions"},
        {"0099d1b4", "GJBaseGameLayer_processMoveActionsStep"},
        {"009af240", "GJEffectManager_postMoveActions"},
        {"0098caa0", "GJBaseGameLayer_processCommands"},
        {"00964370", "GJBaseGameLayer_shouldUseSubstepForButton"},
        {"00966168", "GJBaseGameLayer_getModifiedDelta"},
        {"0073f4d8", "PlayerObject_update"},
        {"0072b290", "PlayerObject_updateMove"},
        {"00734c40", "PlayerObject_updateJump"},
        {"00961abc", "GJBaseGameLayer_processAreaFadeGroupAction"},
        {"00961e40", "GJBaseGameLayer_processAreaTintGroupAction"},
        {"009724c8", "GJBaseGameLayer_processAreaRotateGroupAction"},
        {"00973818", "GJBaseGameLayer_processAreaTransformGroupAction"},
        {"0096ea88", "GJBaseGameLayer_processTransformActions"},
        {"0096e35c", "GJBaseGameLayer_processRotationActions"},
        {"00963088", "GJBaseGameLayer_processMoveActions"},
        {"009631a0", "GJBaseGameLayer_moveObjectsSilent"},
        {"00962808", "GJBaseGameLayer_rotateObject"},
        {"00960b04", "GJBaseGameLayer_getTargetGroup"},
        {"00960b2c", "GJBaseGameLayer_getTargetGroupOrigin"},
        {"0095846c", "GJBaseGameLayer_getEnterEasingValue"},
        {"00972c54", "GJBaseGameLayer_transformAreaObjects"},
        {"00971a90", "GJBaseGameLayer_rotateAreaObjects"},
        {"009bf590", "GJEffectManager_activeColorForIndex"},
        {"006e5fd0", "PlayLayer_init"},
        {"006dc284", "PlayLayer_setupHasCompleted"},
        {"006d7cb0", "PlayLayer_createObjectsFromSetupFinished"},
        {"006d0b5c", "PlayLayer_levelComplete"},
        {"006e5158", "PlayLayer_resetLevel"},
        {"00681070", "GameToolbox_multipliedColorValue"},
        {"00680df0", "GameToolbox_transformColor"},
        {"006812c0", "GameToolbox_getMultipliedHSV"},
    };

    private String safe(String s) {
        return s.replaceAll("[^A-Za-z0-9_.-]", "_");
    }

    private String csv(String s) {
        return "\"" + s.replace("\"", "\"\"").replace("\r", " ").replace("\n", " ") + "\"";
    }

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 1) throw new IllegalArgumentException("Usage: <output-directory>");
        Path out = Paths.get(args[0]);
        Files.createDirectories(out);

        DecompInterface decomp = new DecompInterface();
        decomp.openProgram(currentProgram);
        Listing listing = currentProgram.getListing();
        int found = 0, decompiled = 0, failed = 0;

        try (BufferedWriter summary = Files.newBufferedWriter(out.resolve("physics_pipeline_summary.csv"), StandardCharsets.UTF_8)) {
            summary.write("address,label,name,namespace,body_bytes,decompile_status\n");
            for (String[] target : TARGETS) {
                monitor.checkCancelled();
                Address entry = toAddr(target[0]);
                Function fn = currentProgram.getFunctionManager().getFunctionAt(entry);
                if (fn == null) {
                    summary.write("0x" + target[0] + "," + csv(target[1]) + ",,,,,not_found\n");
                    println("TARGET NOT FOUND: 0x" + target[0] + " " + target[1]);
                    continue;
                }
                found++;
                String stem = "0x" + target[0] + "_" + safe(target[1]);
                String status = "failed";
                DecompileResults result = decomp.decompileFunction(fn, 90, monitor);
                if (result != null && result.decompileCompleted() && result.getDecompiledFunction() != null) {
                    Files.write(out.resolve(stem + ".c"), result.getDecompiledFunction().getC().getBytes(StandardCharsets.UTF_8));
                    status = "decompiled";
                    decompiled++;
                } else {
                    String error = result == null ? "null result" : result.getErrorMessage();
                    Files.write(out.resolve(stem + ".decompile_error.txt"), error.getBytes(StandardCharsets.UTF_8));
                    failed++;
                }

                try (BufferedWriter asm = Files.newBufferedWriter(out.resolve(stem + ".asm.txt"), StandardCharsets.UTF_8)) {
                    asm.write("FUNCTION " + fn.getName() + " @ " + fn.getEntryPoint() + "\n");
                    asm.write("SIGNATURE " + fn.getSignature().getPrototypeString() + "\n");
                    asm.write("BODY_BYTES " + fn.getBody().getNumAddresses() + "\n\n");
                    for (Instruction ins : listing.getInstructions(fn.getBody(), true)) {
                        asm.write(ins.getAddress() + ": " + ins.toString() + "\n");
                    }
                }

                try (BufferedWriter refs = Files.newBufferedWriter(out.resolve(stem + ".xrefs.txt"), StandardCharsets.UTF_8)) {
                    refs.write("INCOMING REFERENCES TO FUNCTION ENTRY\n");
                    ReferenceIterator incoming = currentProgram.getReferenceManager().getReferencesTo(fn.getEntryPoint());
                    while (incoming.hasNext()) {
                        Reference ref = incoming.next();
                        Function caller = currentProgram.getFunctionManager().getFunctionContaining(ref.getFromAddress());
                        refs.write(ref.getFromAddress() + " <- " + (caller == null ? "<no containing function>" : caller.getName()) + "\n");
                    }
                    refs.write("\nOUTGOING REFERENCES FROM FUNCTION BODY\n");
                    for (Instruction ins : listing.getInstructions(fn.getBody(), true)) {
                        for (Reference ref : currentProgram.getReferenceManager().getReferencesFrom(ins.getAddress())) {
                            Function callee = currentProgram.getFunctionManager().getFunctionAt(ref.getToAddress());
                            if (callee != null) refs.write(ins.getAddress() + " -> " + callee.getEntryPoint() + " " + callee.getName() + "\n");
                            else if (ref.getReferenceType().isCall()) refs.write(ins.getAddress() + " -> " + ref.getToAddress() + " <unresolved-call-target>\n");
                        }
                    }
                }
                summary.write(fn.getEntryPoint() + "," + csv(target[1]) + "," + csv(fn.getName()) + "," +
                    csv(fn.getParentNamespace().getName(true)) + "," + fn.getBody().getNumAddresses() + "," + status + "\n");
                println("EXPORTED " + fn.getEntryPoint() + " " + fn.getName() + " status=" + status);
            }
        } finally {
            decomp.dispose();
        }
        println("Physics pipeline export complete: found=" + found + ", decompiled=" + decompiled + ", failed=" + failed);
        println("Output: " + out);
    }
}
