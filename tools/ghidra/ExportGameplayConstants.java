// Export bytes at recovered gameplay global constants for independent verification.
import ghidra.program.model.address.Address;
import java.nio.ByteBuffer;
import java.nio.ByteOrder;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.nio.charset.StandardCharsets;

public class ExportGameplayConstants extends ghidra.app.script.GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 1) throw new IllegalArgumentException("Usage: <output-directory>");
        Path out = Paths.get(args[0]);
        Files.createDirectories(out);
        long[] targets = {0x0099e930L};
        StringBuilder report = new StringBuilder();
        for (long offset : targets) {
            Address address = toAddr(offset);
            report.append(String.format("ADDRESS 0x%08x%n", offset));
            byte[] bytes = new byte[64];
            for (int i = 0; i < bytes.length; i++) {
                try {
                    bytes[i] = currentProgram.getMemory().getByte(address.add(i));
                } catch (Exception e) {
                    report.append("READ_ERROR offset=").append(i).append(" reason=").append(e.getMessage()).append('\n');
                    break;
                }
            }
            StringBuilder hex = new StringBuilder();
            for (int i = 0; i < bytes.length; i++) {
                if (i > 0) hex.append(' ');
                hex.append(String.format("%02x", bytes[i] & 0xff));
            }
            report.append("BYTES_LE ").append(hex).append('\n');
            ByteBuffer bb = ByteBuffer.wrap(bytes).order(ByteOrder.LITTLE_ENDIAN);
            report.append("U32_0 ").append(Integer.toUnsignedString(bb.getInt(0))).append('\n');
            report.append("F32_0 ").append(Float.toString(bb.getFloat(0))).append('\n');
            report.append("F64_0 ").append(Double.toString(bb.getDouble(0))).append('\n');
            report.append("F64_8 ").append(Double.toString(bb.getDouble(8))).append('\n');
            println("Exported constant bytes at " + address);
        }
        Files.write(out.resolve("gameplay-constant-bytes.txt"),
            report.toString().getBytes(StandardCharsets.UTF_8));
    }
}
