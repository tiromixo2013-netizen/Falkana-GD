// Export a bounded list of existing Ghidra functions to C, ARM64 assembly and xrefs.
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.*;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import ghidra.program.model.symbol.RefType;
import java.io.*;
import java.nio.charset.StandardCharsets;
import java.nio.file.*;
import java.util.*;

public class ExportTargetedFunctionBatch extends GhidraScript {
    private List<String> parseCsv(String line) {
        List<String> out = new ArrayList<>();
        StringBuilder value = new StringBuilder();
        boolean quoted = false;
        for (int i=0; i<line.length(); i++) {
            char c=line.charAt(i);
            if (c=='"') {
                if (quoted && i+1<line.length() && line.charAt(i+1)=='"') {
                    value.append('"'); i++;
                } else quoted=!quoted;
            } else if (c==',' && !quoted) {
                out.add(value.toString()); value.setLength(0);
            } else value.append(c);
        }
        out.add(value.toString());
        return out;
    }

    private String safe(String s) {
        return s.replaceAll("[^A-Za-z0-9_]+","_").replaceAll("^_+|_+$","");
    }

    public void run() throws Exception {
        String[] args=getScriptArgs();
        if (args.length<2) throw new IllegalArgumentException("Usage: <candidate.csv> <output-dir> [max-functions]");
        Path csv=Paths.get(args[0]);
        Path out=Paths.get(args[1]);
        int max=args.length>2 ? Integer.parseInt(args[2]) : 300;
        Files.createDirectories(out);

        List<String> lines=Files.readAllLines(csv,StandardCharsets.UTF_8);
        if (lines.isEmpty()) throw new IOException("Candidate CSV is empty: "+csv);
        List<String> header=parseCsv(lines.get(0));
        int entryCol=header.indexOf("ghidra_entry");
        int classCol=header.indexOf("class");
        int methodCol=header.indexOf("method");
        if (entryCol<0 || classCol<0 || methodCol<0) throw new IOException("Missing class/method/ghidra_entry columns.");

        DecompInterface decomp=new DecompInterface();
        decomp.openProgram(currentProgram);
        int exported=0, missing=0, failed=0, skipped=0;
        Path summary=out.resolve("targeted_export_summary.csv");
        try (BufferedWriter sw=Files.newBufferedWriter(summary,StandardCharsets.UTF_8)) {
            sw.write("class,method,entry,status,body_bytes,output_file\n");
            for (int i=1;i<lines.size();i++) {
                if (exported+missing+failed+skipped>=max) break;
                monitor.checkCancelled();
                List<String> row=parseCsv(lines.get(i));
                if (row.size()<=Math.max(entryCol,Math.max(classCol,methodCol))) continue;
                String raw=row.get(entryCol).trim();
                String cls=row.get(classCol).trim();
                String name=row.get(methodCol).trim();
                if (raw.isEmpty()) { skipped++; continue; }
                Address address;
                try { address=toAddr(Long.parseUnsignedLong(raw.replaceFirst("^0[xX]",""),16)); }
                catch (Exception ex) { failed++; sw.write(csv(cls)+","+csv(name)+","+csv(raw)+",invalid-address,0,\n"); continue; }

                Function fn=currentProgram.getFunctionManager().getFunctionAt(address);
                if (fn==null) fn=currentProgram.getFunctionManager().getFunctionContaining(address);
                if (fn==null) {
                    missing++;
                    sw.write(csv(cls)+","+csv(name)+","+csv(raw)+",no-function,0,\n");
                    continue;
                }
                String stem="0x"+address.toString()+"_"+safe(fn.getName());
                Path cFile=out.resolve(stem+".c");
                Path asmFile=out.resolve(stem+".asm.txt");
                Path refsFile=out.resolve(stem+".xrefs.txt");
                DecompileResults result=decomp.decompileFunction(fn,120,monitor);
                boolean ok=result!=null && result.decompileCompleted() && result.getDecompiledFunction()!=null;
                if (ok) {
                    Files.writeString(cFile,result.getDecompiledFunction().getC(),StandardCharsets.UTF_8);
                    exported++;
                } else {
                    failed++;
                    Files.writeString(cFile,"// DECOMPILATION_FAILED: "+(result==null?"null result":result.getErrorMessage())+"\n",StandardCharsets.UTF_8);
                }

                try (BufferedWriter aw=Files.newBufferedWriter(asmFile,StandardCharsets.UTF_8)) {
                    aw.write("# "+fn.getSignature().getPrototypeString()+"\n");
                    aw.write("# entry="+fn.getEntryPoint()+" body_bytes="+fn.getBody().getNumAddresses()+"\n");
                    InstructionIterator it=currentProgram.getListing().getInstructions(fn.getBody(),true);
                    while(it.hasNext()) { Instruction ins=it.next(); aw.write(ins.getAddress()+"  "+ins+"\n"); }
                }
                try (BufferedWriter rw=Files.newBufferedWriter(refsFile,StandardCharsets.UTF_8)) {
                    rw.write("TARGET "+fn.getName()+" "+fn.getEntryPoint()+"\nCALLEES\n");
                    Set<String> callees=new TreeSet<>();
                    InstructionIterator it=currentProgram.getListing().getInstructions(fn.getBody(),true);
                    while(it.hasNext()) {
                        Instruction ins=it.next();
                        for (Reference ref:currentProgram.getReferenceManager().getReferencesFrom(ins.getAddress())) {
                            if (ref.getReferenceType().isCall()) {
                                Function callee=currentProgram.getFunctionManager().getFunctionAt(ref.getToAddress());
                                if (callee!=null) callees.add(callee.getEntryPoint()+" "+callee.getName()+" "+callee.getSignature().getPrototypeString());
                            }
                        }
                    }
                    for(String callee:callees) rw.write(callee+"\n");
                    rw.write("CALLERS / XREFS\n");
                    ReferenceIterator refs=currentProgram.getReferenceManager().getReferencesTo(fn.getEntryPoint());
                    while(refs.hasNext()) {
                        Reference ref=refs.next();
                        rw.write(ref.getFromAddress()+" type="+ref.getReferenceType()+" source="+ref.getSource()+"\n");
                    }
                }
                sw.write(csv(cls)+","+csv(name)+","+csv(raw)+","+(ok?"decompiled":"decompile-failed")+","+fn.getBody().getNumAddresses()+","+csv(cFile.getFileName().toString())+"\n");
                if ((exported+missing+failed)%25==0) println("Targeted export progress: exported="+exported+" missing="+missing+" failed="+failed);
            }
        } finally { decomp.dispose(); }
        println("Targeted batch complete: exported="+exported+" missing="+missing+" failed="+failed+" skipped="+skipped);
        println("Summary: "+summary);
    }

    private String csv(String s) {
        String v=s==null?"":s;
        return "\""+v.replace("\"","\"\"")+"\"";
    }
}
