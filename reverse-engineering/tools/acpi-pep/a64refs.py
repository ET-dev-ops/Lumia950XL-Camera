"""Find ARM64 ADRP+ADD / ADRP+LDR(imm) references to target addresses in a PE's executable sections."""
import struct
import sys

sys.path.insert(0, __file__.rsplit('\\', 1)[0].rsplit('/', 1)[0])
from pe import PE  # noqa: E402


def sext(v, bits):
    return v - (1 << bits) if v & (1 << (bits - 1)) else v


def scan(path, targets, window=8):
    p = PE(path)
    targets = set(targets)
    hits = []
    for name, va, vs, ra, rs in p.secs:
        if name not in ('.text', 'PAGE', 'INIT', 'NONPAGED', 'PAGED_CO', 'TZT_ASM'):
            continue
        n = min(vs, rs) // 4
        words = struct.unpack_from('<%dI' % n, p.d, ra)
        for i, w in enumerate(words):
            if (w & 0x9F000000) != 0x90000000:  # ADRP
                continue
            rd = w & 31
            immlo = (w >> 29) & 3
            immhi = (w >> 5) & 0x7FFFF
            imm = sext((immhi << 2) | immlo, 21) << 12
            pc = p.base + va + 4 * i
            page = (pc & ~0xFFF) + imm
            for j in range(i + 1, min(n, i + 1 + window)):
                w2 = words[j]
                rn = (w2 >> 5) & 31
                if rn != rd:
                    continue
                if (w2 & 0xFF800000) == 0x91000000:  # ADD imm (64-bit)
                    sh = (w2 >> 22) & 1
                    off = ((w2 >> 10) & 0xFFF) << (12 if sh else 0)
                elif (w2 & 0xFFC00000) in (0xF9400000, 0xB9400000, 0xF9000000, 0xB9000000):  # LDR/STR imm
                    scale = 3 if (w2 >> 30) == 3 else 2
                    off = ((w2 >> 10) & 0xFFF) << scale
                else:
                    continue
                t = page + off
                if t in targets:
                    hits.append((hex(pc), hex(p.base + va + 4 * j), hex(t)))
                break
    return hits


if __name__ == '__main__':
    path = sys.argv[1]
    tg = [int(x, 16) for x in sys.argv[2:]]
    for h in scan(path, tg):
        print(*h)
