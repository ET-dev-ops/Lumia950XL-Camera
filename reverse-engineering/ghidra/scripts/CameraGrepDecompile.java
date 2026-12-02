// Decompile every function and write the lines that match a regular expression, with the
// function name, to OUTPUT_FILE. Read-only: run with -readOnly so the project is never modified.
// Usage: CameraGrepDecompile.java OUTPUT_FILE REGEX
// @category Lumia950XL
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.listing.Function;
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.regex.Pattern;

public class CameraGrepDecompile extends GhidraScript {
    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 2) {
            throw new IllegalArgumentException("Usage: CameraGrepDecompile.java OUTPUT_FILE REGEX");
        }
        Path out = Paths.get(args[0]);
        if (out.getParent() != null) {
            Files.createDirectories(out.getParent());
        }
        Pattern pattern = Pattern.compile(args[1]);
        DecompInterface decompiler = new DecompInterface();
        decompiler.openProgram(currentProgram);
        int functions = 0;
        int hits = 0;
        try (BufferedWriter writer = Files.newBufferedWriter(out, StandardCharsets.UTF_8)) {
            for (Function function : currentProgram.getFunctionManager().getFunctions(true)) {
                if (monitor.isCancelled()) {
                    break;
                }
                functions++;
                DecompileResults results = decompiler.decompileFunction(function, 60, monitor);
                if (!results.decompileCompleted()) {
                    continue;
                }
                String[] lines = results.getDecompiledFunction().getC().split("\n");
                for (String line : lines) {
                    if (pattern.matcher(line).find()) {
                        writer.write(function.getEntryPoint() + " " + function.getName() + ": " + line.trim());
                        writer.newLine();
                        hits++;
                    }
                }
            }
        } finally {
            decompiler.dispose();
        }
        println("Decompiled " + functions + " functions, " + hits + " matching lines -> " + out);
    }
}
