// Path-sensitive lock-balance checker for a global KMUTEX.
// Counts, along every control-flow path of each function (decompiler basic blocks):
//   +1 at a CALL to the acquire helper (ACQUIRE_FUNC address),
//   -1 at a call to KeReleaseMutex whose argument derives from a load of GLOBAL_ADDR,
//   +/-k at calls to functions whose own summary is a fixed net effect k.
// MULTIEQUAL (phi) arguments are resolved per path from the in-edge used to enter the phi block.
// Reports every RETURN reachable with a non-zero count, with one example block path.
// Read-only: run with -readOnly.
// Usage: CameraLockPaths.java OUTPUT_FILE ACQUIRE_FUNC_ADDR GLOBAL_ADDR
// @category Lumia950XL
import ghidra.app.decompiler.DecompInterface;
import ghidra.app.decompiler.DecompileResults;
import ghidra.app.script.GhidraScript;
import ghidra.program.model.address.Address;
import ghidra.program.model.listing.Function;
import ghidra.program.model.pcode.HighFunction;
import ghidra.program.model.pcode.PcodeBlock;
import ghidra.program.model.pcode.PcodeBlockBasic;
import ghidra.program.model.pcode.PcodeOp;
import ghidra.program.model.pcode.PcodeOpAST;
import ghidra.program.model.pcode.Varnode;
import ghidra.program.model.symbol.Reference;
import ghidra.program.model.symbol.Symbol;
import java.io.BufferedWriter;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.*;

public class CameraLockPaths extends GhidraScript {
    private Address acquire;
    private long globalOff;
    private DecompInterface dec;
    private final Map<Address, HighFunction> highs = new HashMap<>();
    private final Map<Address, Integer> summary = new HashMap<>();   // fixed net effect, if known
    private BufferedWriter out;

    @Override
    protected void run() throws Exception {
        String[] a = getScriptArgs();
        Path p = Paths.get(a[0]);
        if (p.getParent() != null) Files.createDirectories(p.getParent());
        acquire = toAddr(Long.decode(a[1]));
        globalOff = Long.decode(a[2]);
        dec = new DecompInterface();
        dec.openProgram(currentProgram);
        out = Files.newBufferedWriter(p, StandardCharsets.UTF_8);
        try {
            Set<Function> todo = candidateFunctions();
            out.write("candidate functions: " + todo.size() + "\n");
            summary.put(acquire, 1);
            // Iterate summaries to a fixpoint (net effect per function, when all returns agree).
            for (int iter = 0; iter < 4; iter++) {
                boolean changed = false;
                for (Function f : todo) {
                    if (f.getEntryPoint().equals(acquire)) continue;
                    Result r = analyze(f, false);
                    if (r == null) continue;
                    Integer net = r.returnCounts.size() == 1 ? r.returnCounts.iterator().next() : null;
                    Integer old = summary.get(f.getEntryPoint());
                    if (!Objects.equals(old, net)) {
                        if (net == null) summary.remove(f.getEntryPoint()); else summary.put(f.getEntryPoint(), net);
                        changed = true;
                    }
                }
                if (!changed) break;
            }
            for (Function f : todo) {
                if (f.getEntryPoint().equals(acquire)) continue;
                analyze(f, true);
            }
        } finally {
            out.close();
            dec.dispose();
        }
    }

    private Set<Function> candidateFunctions() throws Exception {
        Set<Function> s = new TreeSet<>(Comparator.comparing(Function::getEntryPoint));
        for (Reference r : getReferencesTo(acquire)) {
            Function f = getFunctionContaining(r.getFromAddress());
            if (f != null) s.add(f);
        }
        for (Reference r : getReferencesTo(toAddr(globalOff))) {
            Function f = getFunctionContaining(r.getFromAddress());
            if (f != null) s.add(f);
        }
        // Callers of those (one level) so cross-function balance is visible.
        Set<Function> extra = new HashSet<>();
        for (Function f : s) {
            for (Reference r : getReferencesTo(f.getEntryPoint())) {
                Function g = getFunctionContaining(r.getFromAddress());
                if (g != null) extra.add(g);
            }
        }
        s.addAll(extra);
        return s;
    }

    private HighFunction high(Function f) {
        return highs.computeIfAbsent(f.getEntryPoint(), k -> {
            DecompileResults res = dec.decompileFunction(f, 120, monitor);
            return res.decompileCompleted() ? res.getHighFunction() : null;
        });
    }

    static class Result { Set<Integer> returnCounts = new TreeSet<>(); }

    // Effect of one op given the current phi choices. Returns null if not lock-related.
    private Integer effect(PcodeOp op, Map<PcodeBlockBasic, Integer> choice) {
        int opc = op.getOpcode();
        if (opc != PcodeOp.CALL && opc != PcodeOp.CALLIND) return null;
        Address target = callTarget(op);
        if (target == null) return null;
        String name = nameAt(target);
        if (name != null && name.contains("KeReleaseMutex")) {
            if (op.getNumInputs() < 2) return null;
            Boolean g = isGlobal(op.getInput(1), choice, 0);
            if (g == null) return Integer.MIN_VALUE;   // unknown argument: counted as 0, flagged
            return g ? -1 : null;
        }
        if (target.equals(acquire)) return 1;
        Integer s = summary.get(target);
        return (s != null && s != 0) ? s : null;
    }

    private Address callTarget(PcodeOp op) {
        Varnode t = op.getInput(0);
        if (op.getOpcode() == PcodeOp.CALL) return t.getAddress();
        PcodeOp d = t.getDef();
        if (d != null && d.getOpcode() == PcodeOp.LOAD) {
            Varnode ptr = d.getInput(1);
            if (ptr.isConstant()) return toAddr(ptr.getOffset());
        }
        if (t.getAddress() != null && t.getAddress().isMemoryAddress()) return t.getAddress();
        return null;
    }

    private String nameAt(Address a) {
        Function f = getFunctionAt(a);
        if (f != null) {
            if (f.isThunk() && f.getThunkedFunction(true) != null) return f.getThunkedFunction(true).getName();
            return f.getName();
        }
        Symbol s = getSymbolAt(a);
        return s == null ? null : s.getName();
    }

    // true: value derives from a read of the global; false: definitely not; null: unknown (unresolved phi).
    private Boolean isGlobal(Varnode v, Map<PcodeBlockBasic, Integer> choice, int depth) {
        if (v == null || depth > 24) return false;
        if (v.getAddress() != null && v.getAddress().isMemoryAddress() && v.getOffset() == globalOff) return true;
        if (v.isConstant()) return false;
        PcodeOp d = v.getDef();
        if (d == null) return false;
        switch (d.getOpcode()) {
            case PcodeOp.LOAD:
                Varnode ptr = d.getInput(1);
                if (ptr.isConstant() && ptr.getOffset() == globalOff) return true;
                return isGlobal(ptr, choice, depth + 1) == Boolean.TRUE ? true : false;
            case PcodeOp.MULTIEQUAL: {
                Integer idx = choice.get((PcodeBlockBasic) d.getParent());
                if (idx == null || idx >= d.getNumInputs()) return null;
                return isGlobal(d.getInput(idx), choice, depth + 1);
            }
            case PcodeOp.COPY: case PcodeOp.CAST: case PcodeOp.INT_ZEXT: case PcodeOp.INT_SEXT:
            case PcodeOp.INDIRECT:
                return isGlobal(d.getInput(0), choice, depth + 1);
            case PcodeOp.INT_ADD: case PcodeOp.PTRADD: case PcodeOp.PTRSUB: {
                Boolean r = false;
                for (int i = 0; i < d.getNumInputs(); i++) {
                    Boolean x = isGlobal(d.getInput(i), choice, depth + 1);
                    if (x == Boolean.TRUE) return true;
                    if (x == null) r = null;
                }
                return r;
            }
            default:
                return false;
        }
    }

    static class State {
        final int block; final int count; final Map<PcodeBlockBasic, Integer> choice; final State parent; final int depth;
        State(int b, int c, Map<PcodeBlockBasic, Integer> ch, State p) {
            block = b; count = c; choice = ch; parent = p; depth = p == null ? 0 : p.depth + 1;
        }
        String key() { return block + ":" + count + ":" + choice.toString(); }
    }

    private Result analyze(Function f, boolean report) throws Exception {
        HighFunction hf = high(f);
        if (hf == null) return null;
        ArrayList<PcodeBlockBasic> blocks = hf.getBasicBlocks();
        if (blocks.isEmpty()) return null;
        Map<PcodeBlockBasic, Integer> index = new HashMap<>();
        for (int i = 0; i < blocks.size(); i++) index.put(blocks.get(i), i);
        // Phi blocks that feed release arguments: track the in-edge used to enter them.
        Set<PcodeBlockBasic> phiBlocks = new HashSet<>();
        boolean touches = false;
        for (PcodeBlockBasic b : blocks) {
            Iterator<PcodeOp> it = b.getIterator();
            while (it.hasNext()) {
                PcodeOp op = it.next();
                if (op.getOpcode() == PcodeOp.CALL || op.getOpcode() == PcodeOp.CALLIND) {
                    Address t = callTarget(op);
                    if (t == null) continue;
                    String n = nameAt(t);
                    if (t.equals(acquire) || summary.containsKey(t)) touches = true;
                    if (n != null && n.contains("KeReleaseMutex") && op.getNumInputs() > 1) {
                        touches = true;
                        collectPhi(op.getInput(1), phiBlocks, 0);
                    }
                }
            }
        }
        Result res = new Result();
        if (!touches) { res.returnCounts.add(0); return res; }
        Deque<State> work = new ArrayDeque<>();
        Set<String> seen = new HashSet<>();
        List<State> bad = new ArrayList<>();
        Set<String> unknownSites = new TreeSet<>();
        work.add(new State(0, 0, new HashMap<>(), null));
        int explored = 0;
        while (!work.isEmpty() && explored < 400000) {
            State s = work.poll();
            if (!seen.add(s.key())) continue;
            explored++;
            PcodeBlockBasic b = blocks.get(s.block);
            int c = s.count;
            boolean isReturn = false;
            Iterator<PcodeOp> it = b.getIterator();
            while (it.hasNext()) {
                PcodeOp op = it.next();
                Integer e = effect(op, s.choice);
                if (e != null) {
                    if (e == Integer.MIN_VALUE) {
                        unknownSites.add(op.getSeqnum().getTarget().toString());
                    } else {
                        c += e;
                    }
                }
                if (op.getOpcode() == PcodeOp.RETURN) isReturn = true;
            }
            c = Math.max(-4, Math.min(4, c));
            if (isReturn || b.getOutSize() == 0) {
                res.returnCounts.add(c);
                if (c != 0) bad.add(new State(s.block, c, s.choice, s.parent));
                continue;
            }
            for (int i = 0; i < b.getOutSize(); i++) {
                PcodeBlock nb = b.getOut(i);
                if (!(nb instanceof PcodeBlockBasic)) continue;
                PcodeBlockBasic n = (PcodeBlockBasic) nb;
                Map<PcodeBlockBasic, Integer> ch = s.choice;
                if (phiBlocks.contains(n)) {
                    int inIdx = -1;
                    for (int k = 0; k < n.getInSize(); k++) if (n.getIn(k) == b) { inIdx = k; break; }
                    ch = new HashMap<>(s.choice);
                    ch.put(n, inIdx);
                }
                work.add(new State(index.get(n), c, ch, s));
            }
        }
        if (report) {
            out.write(String.format("%n== %s @ %s  blocks=%d states=%d returns=%s summary=%s%n",
                f.getName(), f.getEntryPoint(), blocks.size(), explored, res.returnCounts,
                summary.get(f.getEntryPoint())));
            if (!unknownSites.isEmpty()) out.write("   unresolved release args at: " + unknownSites + "\n");
            Set<String> printed = new HashSet<>();
            for (State s : bad) {
                String retAddr = blocks.get(s.block).getStart().toString();
                String k = retAddr + "/" + s.count;
                if (!printed.add(k)) continue;
                List<String> path = new ArrayList<>();
                for (State x = s; x != null; x = x.parent) path.add(blocks.get(x.block).getStart().toString());
                Collections.reverse(path);
                out.write(String.format("   RETURN at %s with lock count %+d; example path (%d blocks): %s%n",
                    retAddr, s.count, path.size(), String.join(" > ", path)));
            }
        }
        return res;
    }

    private void collectPhi(Varnode v, Set<PcodeBlockBasic> acc, int depth) {
        if (v == null || depth > 24) return;
        PcodeOp d = v.getDef();
        if (d == null) return;
        if (d.getOpcode() == PcodeOp.MULTIEQUAL) {
            acc.add((PcodeBlockBasic) d.getParent());
        }
        for (int i = 0; i < d.getNumInputs(); i++) {
            if (d.getOpcode() == PcodeOp.LOAD && i == 0) continue;
            collectPhi(d.getInput(i), acc, depth + 1);
        }
    }
}
