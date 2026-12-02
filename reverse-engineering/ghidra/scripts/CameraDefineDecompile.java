// Define (Thumb) functions at evidenced vtable targets that auto-analysis left undefined, then
// decompile them. Run with -readOnly so the shared project is never modified.
// Usage: CameraDefineDecompile.java OUTPUT_DIRECTORY ADDRESS...
// @category Camera
import ghidra.app.cmd.disassemble.ArmDisassembleCommand;
import ghidra.app.cmd.function.CreateFunctionCmd;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileOptions;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressSet;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

public class CameraDefineDecompile extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            throw new IllegalArgumentException("Usage: CameraDefineDecompile.java OUTPUT_DIRECTORY ADDRESS...");
        }
        Path output = Paths.get(args[0]);
        Files.createDirectories(output);
        for (int index = 1; index < args.length; index++) {
            Address address = toAddr(args[index]);
            if (getInstructionAt(address) == null) {
                ArmDisassembleCommand dis = new ArmDisassembleCommand(address, new AddressSet(address), true);
                dis.applyTo(currentProgram, monitor);
            }
            if (getFunctionAt(address) == null) {
                new CreateFunctionCmd(address).applyTo(currentProgram, monitor);
            }
        }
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
                    println("No function at " + address);
                    continue;
                }
                String base = function.getEntryPoint() + "_" + function.getName().replaceAll("[^A-Za-z0-9_.-]", "_");
                StringBuilder asm = new StringBuilder();
                for (Instruction insn : currentProgram.getListing().getInstructions(function.getBody(), true)) {
                    asm.append(insn.getAddress()).append("  ").append(insn).append('\n');
                }
                Files.writeString(output.resolve(base + ".asm.txt"), asm.toString(), StandardCharsets.UTF_8);
                DecompileResults result = decompiler.decompileFunction(function, 120, monitor);
                if (result != null && result.decompileCompleted() && result.getDecompiledFunction() != null) {
                    Files.writeString(output.resolve(base + ".c"), result.getDecompiledFunction().getC(), StandardCharsets.UTF_8);
                    println("Exported " + base);
                } else {
                    println("Decompile failed at " + address + ": " + (result == null ? "null" : result.getErrorMessage()));
                }
            }
        } finally {
            decompiler.dispose();
        }
    }
}
