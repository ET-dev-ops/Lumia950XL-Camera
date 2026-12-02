// List references to explicitly supplied data addresses.
// @category Camera
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;

public class CameraDataXrefs extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            throw new IllegalArgumentException("Usage: CameraDataXrefs.java OUTPUT_FILE ADDRESS...");
        }
        Path output = Paths.get(args[0]);
        Files.createDirectories(output.getParent());
        StringBuilder text = new StringBuilder();
        for (int index = 1; index < args.length; index++) {
            Address address = toAddr(args[index]);
            text.append("Target ").append(address).append('\n');
            ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(address);
            while (refs.hasNext()) {
                Reference ref = refs.next();
                Function function = getFunctionContaining(ref.getFromAddress());
                text.append(ref.getFromAddress()).append('\t').append(ref.getReferenceType()).append('\t')
                    .append(function == null ? "" : function.getEntryPoint()).append('\t')
                    .append(function == null ? "" : function.getName()).append('\n');
            }
        }
        Files.writeString(output, text.toString(), StandardCharsets.UTF_8);
        println("Wrote " + output);
    }
}
