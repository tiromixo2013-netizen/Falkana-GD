// Export raw ARM64 instructions for gameplay functions whose decompilation fails.
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.Arrays;
import java.util.HashSet;
import java.util.Iterator;
import java.util.Set;

public class ExportGameplayDisassembly extends ghidra.app.script.GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 1) throw new IllegalArgumentException("Usage: <output-directory>");
        Path out = Paths.get(args[0]);
        Files.createDirectories(out);
        Set<String> targets = new HashSet<>(Arrays.asList(
            "boostPlayer", "startDashing", "updateMove", "togglePlayerScale", "flipGravity",
            "toggleSwingMode", "toggleSpiderMode", "toggleFlyMode", "toggleBirdMode",
            "toggleDartMode", "toggleRollMode", "toggleRobotMode", "updateJump",
            "spiderTestJumpY", "spiderTestJumpX", "ringJump", "teleportPlayer", "toggleDualMode",
            "toggleFlipped", "playSpiderDashEffect", "playingEndEffect", "applyEnterEffect",
            "updateVisibility", "playEndAnimationToPos"
        ));
        int exported = 0;
        Iterator<Function> functions = currentProgram.getFunctionManager().getFunctions(true);
        while (functions.hasNext() && !monitor.isCancelled()) {
            Function fn = functions.next();
            if (!targets.contains(fn.getName())) continue;
            String file = "0x" + Long.toHexString(fn.getEntryPoint().getOffset()) + "_" + fn.getName() + ".asm.txt";
            Path dest = out.resolve(file);
            try (BufferedWriter w = Files.newBufferedWriter(dest, StandardCharsets.UTF_8)) {
                w.write("# " + fn.getSignature().getPrototypeString() + "\n");
                w.write("# entry=" + fn.getEntryPoint() + " body_bytes=" + fn.getBody().getNumAddresses() + "\n");
                InstructionIterator it = currentProgram.getListing().getInstructions(fn.getBody(), true);
                while (it.hasNext() && !monitor.isCancelled()) {
                    Instruction ins = it.next();
                    w.write(ins.getAddress() + "  " + ins.toString() + "\n");
                }
            }
            exported++;
            println("EXPORTED GAMEPLAY DISASSEMBLY: " + fn.getName() + " @ " + fn.getEntryPoint() + " -> " + dest);
        }
        println("Gameplay disassembly export complete: " + exported + " functions");
    }
}
