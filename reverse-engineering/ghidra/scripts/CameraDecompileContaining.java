// Decompile the function CONTAINING each given address (e.g. return addresses from a crash
// stack), plus its callers, and write <entry>_<name>.c / .asm.txt. Read-only analysis.
// Usage: CameraDecompileContaining.java OUTPUT_DIRECTORY ADDRESS...
// @category Camera
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileOptions;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.symbol.Reference;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.LinkedHashSet;
import java.util.Set;

public class CameraDecompileContaining extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            throw new IllegalArgumentException("Usage: CameraDecompileContaining.java OUTPUT_DIRECTORY ADDRESS...");
        }
        Path output = Paths.get(args[0]);
        Files.createDirectories(output);
        Set<Function> functions = new LinkedHashSet<>();
        StringBuilder index = new StringBuilder();
        for (int i = 1; i < args.length; i++) {
            Address address = toAddr(args[i]);
            Function f = getFunctionContaining(address);
            index.append(address).append(" -> ").append(f == null ? "none" : f.getEntryPoint() + " " + f.getName()).append('\n');
            if (f != null) {
                functions.add(f);
                for (Reference ref : getReferencesTo(f.getEntryPoint())) {
                    Function caller = getFunctionContaining(ref.getFromAddress());
                    index.append("    called from ").append(ref.getFromAddress()).append(" in ")
                        .append(caller == null ? "-" : caller.getEntryPoint() + " " + caller.getName()).append('\n');
                }
            }
        }
        Files.writeString(output.resolve("index.txt"), index.toString(), StandardCharsets.UTF_8);
        DecompInterface decompiler = new DecompInterface();
        decompiler.setOptions(new DecompileOptions());
        decompiler.toggleCCode(true);
        decompiler.toggleSyntaxTree(true);
        if (!decompiler.openProgram(currentProgram)) {
            throw new IllegalStateException(decompiler.getLastMessage());
        }
        try {
            for (Function f : functions) {
                String base = f.getEntryPoint() + "_" + f.getName().replaceAll("[^A-Za-z0-9_.-]", "_");
                StringBuilder asm = new StringBuilder();
                for (Instruction insn : currentProgram.getListing().getInstructions(f.getBody(), true)) {
                    asm.append(insn.getAddress()).append("  ").append(insn).append('\n');
                }
                Files.writeString(output.resolve(base + ".asm.txt"), asm.toString(), StandardCharsets.UTF_8);
                DecompileResults result = decompiler.decompileFunction(f, 180, monitor);
                if (result != null && result.decompileCompleted() && result.getDecompiledFunction() != null) {
                    Files.writeString(output.resolve(base + ".c"), result.getDecompiledFunction().getC(), StandardCharsets.UTF_8);
                    println("Exported " + base);
                } else {
                    println("Decompile failed for " + base);
                }
            }
        } finally {
            decompiler.dispose();
        }
    }
}
