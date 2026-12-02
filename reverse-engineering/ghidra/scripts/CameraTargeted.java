// Decompile explicitly evidenced camera-driver callback addresses.
// @category Camera
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileOptions;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

public class CameraTargeted extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            throw new IllegalArgumentException("Usage: CameraTargeted.java OUTPUT_DIRECTORY ADDRESS...");
        }
        Path output = Paths.get(args[0]);
        Files.createDirectories(output);
        DecompInterface decompiler = new DecompInterface();
        decompiler.setOptions(new DecompileOptions());
        decompiler.toggleCCode(true);
        decompiler.toggleSyntaxTree(true);
        if (!decompiler.openProgram(currentProgram)) {
            throw new IllegalStateException(decompiler.getLastMessage());
        }
        try {
            for (int index = 1; index < args.length; index++) {
                Address address = toAddr(args[index]);
                Function function = getFunctionAt(address);
                if (function == null) {
                    function = getFunctionContaining(address);
                }
                if (function == null) {
                    println("No function at " + address);
                    continue;
                }
                DecompileResults result = decompiler.decompileFunction(function, 120, monitor);
                String name = function.getEntryPoint() + "_" + function.getName().replaceAll("[^A-Za-z0-9_.-]", "_") + ".c";
                if (result != null && result.decompileCompleted() && result.getDecompiledFunction() != null) {
                    Files.writeString(output.resolve(name), result.getDecompiledFunction().getC(), StandardCharsets.UTF_8);
                    println("Exported " + name);
                } else {
                    println("Decompile failed at " + address + ": " + (result == null ? "null" : result.getErrorMessage()));
                }
            }
        } finally {
            decompiler.dispose();
        }
    }
}
