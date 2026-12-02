// Decompile and disassemble caller-selected function addresses without changing the program.
// @category Camera
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileOptions;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.Instruction;
import ghidra.program.model.listing.InstructionIterator;

import java.io.BufferedWriter;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

public class CameraDecompile extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            throw new IllegalArgumentException("Usage: CameraDecompile.java OUTPUT_DIRECTORY ADDRESS...");
        }
        Path out = Paths.get(args[0]);
        Files.createDirectories(out);
        DecompInterface decompiler = new DecompInterface();
        decompiler.setOptions(new DecompileOptions());
        decompiler.toggleCCode(true);
        if (!decompiler.openProgram(currentProgram)) {
            throw new IOException(decompiler.getLastMessage());
        }
        try (BufferedWriter index = Files.newBufferedWriter(out.resolve("index.tsv"), StandardCharsets.UTF_8)) {
            index.write("requested\tentry\tname\tstatus\tdiagnostic\n");
            for (int i = 1; i < args.length; i++) {
                Address address = currentProgram.getAddressFactory().getAddress(args[i]);
                Function f = currentProgram.getFunctionManager().getFunctionAt(address);
                if (f == null) {
                    f = currentProgram.getFunctionManager().getFunctionContaining(address);
                }
                if (f == null) {
                    index.write(args[i] + "\t\t\tno_function\t\n");
                    continue;
                }
                String stem = f.getEntryPoint() + "_" + f.getName().replaceAll("[^A-Za-z0-9_.-]", "_");
                String status = "ok";
                String diagnostic = "";
                try {
                    DecompileResults result = decompiler.decompileFunction(f, 180, monitor);
                    if (result != null && result.decompileCompleted() && result.getDecompiledFunction() != null) {
                        Files.writeString(out.resolve(stem + ".c"), result.getDecompiledFunction().getC(), StandardCharsets.UTF_8);
                    }
                    else {
                        status = "failed";
                        diagnostic = result == null ? "null result" : result.getErrorMessage();
                    }
                    try (BufferedWriter asm = Files.newBufferedWriter(out.resolve(stem + ".asm.txt"), StandardCharsets.UTF_8)) {
                        InstructionIterator instructions = currentProgram.getListing().getInstructions(f.getBody(), true);
                        while (instructions.hasNext()) {
                            Instruction instruction = instructions.next();
                            asm.write(instruction.getAddress() + "\t" + instruction.toString() + "\n");
                        }
                    }
                }
                catch (Exception e) {
                    status = "failed";
                    diagnostic = e.toString();
                }
                index.write(args[i] + "\t" + f.getEntryPoint() + "\t" + f.getName() + "\t" + status + "\t" + diagnostic.replace("\t", " ").replace("\n", " ") + "\n");
            }
        }
        decompiler.dispose();
    }
}
