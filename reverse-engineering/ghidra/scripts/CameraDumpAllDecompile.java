// Decompile every function and write all of the C, one block per function, to OUTPUT_FILE.
// Lets later searches run locally (regexes with alternation break analyzeHeadless.bat arguments).
// Read-only: run with -readOnly so the project is never modified.
// Usage: CameraDumpAllDecompile.java OUTPUT_FILE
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

public class CameraDumpAllDecompile extends GhidraScript {
    @Override
    protected void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) {
            throw new IllegalArgumentException("Usage: CameraDumpAllDecompile.java OUTPUT_FILE");
        }
        Path out = Paths.get(args[0]);
        if (out.getParent() != null) {
            Files.createDirectories(out.getParent());
        }
        DecompInterface decompiler = new DecompInterface();
        decompiler.openProgram(currentProgram);
        int functions = 0;
        int failed = 0;
        try (BufferedWriter writer = Files.newBufferedWriter(out, StandardCharsets.UTF_8)) {
            for (Function function : currentProgram.getFunctionManager().getFunctions(true)) {
                if (monitor.isCancelled()) {
                    break;
                }
                functions++;
                writer.write("//// FUNCTION " + function.getEntryPoint() + " " + function.getName());
                writer.newLine();
                DecompileResults results = decompiler.decompileFunction(function, 60, monitor);
                if (!results.decompileCompleted()) {
                    failed++;
                    writer.write("//// DECOMPILE FAILED");
                    writer.newLine();
                    continue;
                }
                writer.write(results.getDecompiledFunction().getC());
                writer.newLine();
            }
        } finally {
            decompiler.dispose();
        }
        println("Decompiled " + functions + " functions (" + failed + " failed) -> " + out);
    }
}
