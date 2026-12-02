// Export read-only camera-driver observations from the current Ghidra program.
// @category Camera
import ghidra.app.script.GhidraScript;
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileOptions;
import ghidra.app.decompiler.DecompileResults;
import ghidra.program.model.address.Address;
import ghidra.program.model.address.AddressIterator;
import ghidra.program.model.data.StringDataInstance;
import ghidra.program.model.listing.Data;
import ghidra.program.model.listing.Function;
import ghidra.program.model.listing.FunctionIterator;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.ReferenceIterator;
import ghidra.program.util.DefinedDataIterator;

import java.io.BufferedWriter;
import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.ArrayList;
import java.util.Comparator;
import java.util.LinkedHashMap;
import java.util.List;
import java.util.Map;
import java.util.regex.Pattern;

public class CameraExport extends GhidraScript {
    private static final Pattern LIFECYCLE_NAME = Pattern.compile(
        "(?i)(driverentry|adddevice|evtdevice|evtio|ioqueue|iocontrol|dispatch|preparehardware|releasehardware|selfmanagedio|createfilter|createpin|registerbacksensor|registerfrontsensor|devicemanagerregisterdevices|devicemanager|jpegdeviceopen|espdevicecreate)");
    private static final Pattern LIFECYCLE_STRING = Pattern.compile(
        "(?i)(driverentry|evtdeviceadd|preparehardware|releasehardware|evtio(control|queue)|selfmanagedio|createfilter|createpin|registerbacksensor|registerfrontsensor|devicemanagerregisterdevices|cameradeviceopen|cameraplatforminit|smiapp_power(on|off)|jpegdeviceopen|whiteled_open|espdevicecreate|unsupported ioctl|invalid ioctl)");

    private Path outputDirectory;
    private final Map<Address, Function> selected = new LinkedHashMap<>();
    private final List<String> notes = new ArrayList<>();

    @Override
    public void run() throws Exception {
        String[] args = getScriptArgs();
        if (args.length != 1) {
            throw new IllegalArgumentException("Usage: CameraExport.java OUTPUT_DIRECTORY");
        }
        outputDirectory = Paths.get(args[0]);
        Files.createDirectories(outputDirectory);
        String base = currentProgram.getName().replaceAll("[^A-Za-z0-9_.-]", "_");
        Path programOut = outputDirectory.resolve(base);
        Files.createDirectories(programOut);

        writeProperties(programOut.resolve("program.properties"));
        List<Function> functions = writeFunctions(programOut.resolve("functions.tsv"));
        writeStringsAndSelectLifecycleFunctions(programOut.resolve("strings.tsv"), programOut.resolve("string_xrefs.tsv"));
        selectEntryPointsAndCallees();
        for (Function function : functions) {
            if (LIFECYCLE_NAME.matcher(function.getName()).find()) {
                selected.put(function.getEntryPoint(), function);
            }
        }
        decompileSelected(programOut.resolve("decompiled"));
        try (BufferedWriter writer = Files.newBufferedWriter(programOut.resolve("export_notes.txt"), StandardCharsets.UTF_8)) {
            writer.write("Static Ghidra observations; pseudocode is generated, not original source.\n");
            writer.write("Selected lifecycle functions: " + selected.size() + "\n");
            for (String note : notes) {
                writer.write(note + "\n");
            }
        }
        println("CameraExport: " + currentProgram.getName() + ": " + functions.size() + " functions, " + selected.size() + " lifecycle selections");
    }

    private void writeProperties(Path path) throws IOException {
        try (BufferedWriter w = Files.newBufferedWriter(path, StandardCharsets.UTF_8)) {
            w.write("name=" + currentProgram.getName() + "\n");
            w.write("executable_path=" + currentProgram.getExecutablePath() + "\n");
            w.write("executable_format=" + currentProgram.getExecutableFormat() + "\n");
            w.write("executable_sha256=" + currentProgram.getExecutableSHA256() + "\n");
            w.write("language=" + currentProgram.getLanguageID().getIdAsString() + "\n");
            w.write("compiler=" + currentProgram.getCompilerSpec().getCompilerSpecID().getIdAsString() + "\n");
            w.write("image_base=" + currentProgram.getImageBase() + "\n");
            w.write("address_size=" + currentProgram.getAddressFactory().getDefaultAddressSpace().getSize() + "\n");
        }
    }

    private List<Function> writeFunctions(Path path) throws IOException {
        List<Function> functions = new ArrayList<>();
        FunctionIterator iterator = currentProgram.getFunctionManager().getFunctions(true);
        while (iterator.hasNext()) {
            Function f = iterator.next();
            functions.add(f);
        }
        functions.sort(Comparator.comparing(Function::getEntryPoint));
        try (BufferedWriter w = Files.newBufferedWriter(path, StandardCharsets.UTF_8)) {
            w.write("entry\tname\texternal\tbody_min\tbody_max\tbody_addresses\tsignature\n");
            for (Function f : functions) {
                w.write(f.getEntryPoint() + "\t" + clean(f.getName()) + "\t" + f.isExternal() + "\t" +
                    f.getBody().getMinAddress() + "\t" + f.getBody().getMaxAddress() + "\t" +
                    f.getBody().getNumAddresses() + "\t" + clean(f.getPrototypeString(true, false)) + "\n");
            }
        }
        return functions;
    }

    private void writeStringsAndSelectLifecycleFunctions(Path stringsPath, Path xrefsPath) throws IOException {
        try (BufferedWriter strings = Files.newBufferedWriter(stringsPath, StandardCharsets.UTF_8);
             BufferedWriter xrefs = Files.newBufferedWriter(xrefsPath, StandardCharsets.UTF_8)) {
            strings.write("address\tlength\ttext\n");
            xrefs.write("string_address\tfrom\tfunction_entry\tfunction_name\ttext\n");
            for (Data data : DefinedDataIterator.byDataInstance(currentProgram, StringDataInstance::isString)) {
                String value = StringDataInstance.getStringDataInstance(data).getStringValue();
                if (value == null) {
                    continue;
                }
                strings.write(data.getAddress() + "\t" + data.getLength() + "\t" + clean(value) + "\n");
                ReferenceIterator refs = currentProgram.getReferenceManager().getReferencesTo(data.getAddress());
                while (refs.hasNext()) {
                    Reference ref = refs.next();
                    Function f = currentProgram.getFunctionManager().getFunctionContaining(ref.getFromAddress());
                    xrefs.write(data.getAddress() + "\t" + ref.getFromAddress() + "\t" +
                        (f == null ? "" : f.getEntryPoint().toString()) + "\t" +
                        (f == null ? "" : clean(f.getName())) + "\t" + clean(value) + "\n");
                    if (f != null && LIFECYCLE_STRING.matcher(value).find()) {
                        selected.put(f.getEntryPoint(), f);
                    }
                }
            }
        }
    }

    private void selectEntryPointsAndCallees() {
        AddressIterator entries = currentProgram.getSymbolTable().getExternalEntryPointIterator();
        while (entries.hasNext()) {
            Address address = entries.next();
            Function f = currentProgram.getFunctionManager().getFunctionAt(address);
            if (f == null) {
                f = currentProgram.getFunctionManager().getFunctionContaining(address);
            }
            if (f != null) {
                selected.put(f.getEntryPoint(), f);
                try {
                    for (Function callee : f.getCalledFunctions(monitor)) {
                        if (!callee.isExternal()) {
                            selected.put(callee.getEntryPoint(), callee);
                        }
                    }
                }
                catch (Exception e) {
                    notes.add("Callee enumeration failed at " + f.getEntryPoint() + ": " + e);
                }
            }
            else {
                notes.add("No function at external entry " + address);
            }
        }
    }

    private void decompileSelected(Path directory) throws IOException {
        Files.createDirectories(directory);
        DecompInterface decompiler = new DecompInterface();
        DecompileOptions options = new DecompileOptions();
        decompiler.setOptions(options);
        decompiler.toggleCCode(true);
        decompiler.toggleSyntaxTree(true);
        if (!decompiler.openProgram(currentProgram)) {
            notes.add("Decompiler openProgram failed: " + decompiler.getLastMessage());
            decompiler.dispose();
            return;
        }
        try (BufferedWriter index = Files.newBufferedWriter(directory.resolve("index.tsv"), StandardCharsets.UTF_8)) {
            index.write("entry\tname\tstatus\tfile\tdiagnostic\n");
            for (Function f : selected.values()) {
                String filename = f.getEntryPoint().toString() + "_" + f.getName().replaceAll("[^A-Za-z0-9_.-]", "_") + ".c";
                String status = "ok";
                String diagnostic = "";
                try {
                    DecompileResults result = decompiler.decompileFunction(f, 120, monitor);
                    if (result != null && result.decompileCompleted() && result.getDecompiledFunction() != null) {
                        Files.writeString(directory.resolve(filename), result.getDecompiledFunction().getC(), StandardCharsets.UTF_8);
                    }
                    else {
                        status = "failed";
                        diagnostic = result == null ? "null result" : result.getErrorMessage();
                    }
                }
                catch (Exception e) {
                    status = "failed";
                    diagnostic = e.toString();
                }
                index.write(f.getEntryPoint() + "\t" + clean(f.getName()) + "\t" + status + "\t" + filename + "\t" + clean(diagnostic) + "\n");
            }
        }
        decompiler.dispose();
    }

    private static String clean(String value) {
        if (value == null) {
            return "";
        }
        return value.replace("\\", "\\\\").replace("\t", "\\t").replace("\r", "\\r").replace("\n", "\\n");
    }
}
