// List every reference TO the given addresses (code and data), with the containing function,
// so vtable slots and callers can be found. Read-only; run with -readOnly -noanalysis.
// Usage: CameraXrefs.java OUTPUT_FILE ADDRESS...
// @category Camera
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.symbol.Reference;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Paths;

public class CameraXrefs extends GhidraScript {
    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length < 2) {
            throw new IllegalArgumentException("Usage: CameraXrefs.java OUTPUT_FILE ADDRESS...");
        }
        StringBuilder text = new StringBuilder();
        for (int index = 1; index < args.length; index++) {
            Address target = toAddr(args[index]);
            text.append("TO ").append(target).append('\n');
            for (Reference ref : getReferencesTo(target)) {
                Address from = ref.getFromAddress();
                Function f = getFunctionContaining(from);
                text.append("  from ").append(from).append(' ').append(ref.getReferenceType())
                    .append(" in ").append(f == null ? "-" : f.getEntryPoint() + " " + f.getName()).append('\n');
            }
        }
        Files.writeString(Paths.get(args[0]), text.toString(), StandardCharsets.UTF_8);
        println("Wrote " + args[0]);
    }
}
