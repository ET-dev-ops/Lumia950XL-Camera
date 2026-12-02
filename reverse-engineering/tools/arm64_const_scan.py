"""Find ARM64 MOVZ/MOVK (or MOVN) sequences that build a 32-bit constant in a PE file.

usage: python arm64_const_scan.py <pe> <hex-constant> [...]
Prints the VA of each MOVZ/MOVN that starts the constant (register-matched MOVK within 6 instructions).
"""
import struct
import sys


def sections(data):
    pe = struct.unpack_from("<I", data, 0x3C)[0]
    nsec = struct.unpack_from("<H", data, pe + 6)[0]
    opt = struct.unpack_from("<H", data, pe + 20)[0]
    magic = struct.unpack_from("<H", data, pe + 24)[0]
    base = struct.unpack_from("<Q", data, pe + 24 + 24)[0] if magic == 0x20B else struct.unpack_from("<I", data, pe + 24 + 28)[0]
    out = []
    for i in range(nsec):
        o = pe + 24 + opt + 40 * i
        name = data[o:o + 8].rstrip(b"\0").decode(errors="replace")
        vsize, va, rsize, raw = struct.unpack_from("<IIII", data, o + 8)
        ch = struct.unpack_from("<I", data, o + 36)[0]
        out.append((name, va, vsize, raw, rsize, ch))
    return base, out


def scan(data, const):
    base, secs = sections(data)
    lo, hi = const & 0xFFFF, (const >> 16) & 0xFFFF
    nlo = (~const) & 0xFFFF
    hits = []
    for name, va, vsize, raw, rsize, ch in secs:
        if not ch & 0x20000000:  # IMAGE_SCN_MEM_EXECUTE
            continue
        n = min(vsize, rsize) // 4
        words = struct.unpack_from("<%dI" % n, data, raw)
        for i, w in enumerate(words):
            rd = w & 0x1F
            hw = (w >> 21) & 3
            imm = (w >> 5) & 0xFFFF
            opc = w & 0x7F800000
            if hw != 0:
                continue
            # MOVZ (32/64): 0x52800000 / 0xD2800000 ; MOVN: 0x12800000 / 0x92800000
            is_movz = (w & 0x7F800000) == 0x52800000
            is_movn = (w & 0x7F800000) == 0x12800000
            if not ((is_movz and imm == lo) or (is_movn and imm == nlo)):
                continue
            for j in range(i + 1, min(i + 7, n)):
                w2 = words[j]
                if (w2 & 0x7F800000) == 0x72800000 and (w2 & 0x1F) == rd and ((w2 >> 21) & 3) == 1 and ((w2 >> 5) & 0xFFFF) == hi:
                    hits.append(base + va + 4 * i)
                    break
    return hits


if __name__ == "__main__":
    data = open(sys.argv[1], "rb").read()
    for c in sys.argv[2:]:
        const = int(c, 16)
        h = scan(data, const)
        print("0x%08X: %d hit(s)" % (const, len(h)))
        for a in h:
            print("  0x%X" % a)


def literal_refs(data, const):
    """VAs of LDR (literal) instructions that load a 32-bit constant from a literal pool."""
    base, secs = sections(data)
    lit = struct.pack("<I", const)
    targets = set()
    for name, va, vsize, raw, rsize, ch in secs:
        blob = data[raw:raw + min(vsize, rsize)]
        p = blob.find(lit)
        while p >= 0:
            targets.add(va + p)
            p = blob.find(lit, p + 1)
    refs = []
    for name, va, vsize, raw, rsize, ch in secs:
        if not ch & 0x20000000:
            continue
        n = min(vsize, rsize) // 4
        words = struct.unpack_from("<%dI" % n, data, raw)
        for i, w in enumerate(words):
            if (w & 0xBF000000) == 0x18000000:  # LDR Wt/Xt, literal
                imm = (w >> 5) & 0x7FFFF
                if imm & 0x40000:
                    imm -= 0x80000
                t = va + 4 * i + imm * 4
                if t in targets:
                    refs.append((base + va + 4 * i, base + t, w & 0x1F))
    return refs
