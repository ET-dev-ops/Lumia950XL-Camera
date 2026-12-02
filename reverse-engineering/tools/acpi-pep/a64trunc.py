"""Scan ARM64 code for 64-bit pointers truncated to 32 bits before use as a memory address.

Pattern (within a short window, same function):
    ldr  xP, [xB, #imm]          ; 64-bit pointer load (optionally a specific #imm, e.g. 0xC0)
    ...  wP used in 32-bit arithmetic / uxtw xQ, wP / mov wQ, wP
    ldr/str  ..., [xQ{,#...}]    ; memory access through the zero-extended 32-bit value
Reports candidate sites with the containing function (from .pdata).
Usage: python -I a64trunc.py BINARY [IMM_HEX]
"""
import struct
import sys

sys.path.insert(0, __file__.rsplit('\\', 1)[0].rsplit('/', 1)[0])
from pe import PE, a64_funcs  # noqa: E402


def decode_ldr_x_imm(w):
    # LDR Xt, [Xn, #imm] (unsigned offset): 0xF9400000
    if (w & 0xFFC00000) == 0xF9400000:
        return w & 31, (w >> 5) & 31, ((w >> 10) & 0xFFF) << 3
    return None


def writes_w_from(w, src):
    """Return destination reg if instruction is a 32-bit op that reads wSRC into wD/xD zero-extended."""
    rd = w & 31
    rn = (w >> 5) & 31
    rm = (w >> 16) & 31
    # UXTW xD, wN == UBFM xD, xN, #0, #31 : 0xD3407C00 | rn<<5 | rd
    if (w & 0xFFFFFC00) == 0xD3407C00 and rn == src:
        return rd
    # ORR wD, wzr, wM (MOV wD, wM): 0x2A0003E0 | rm<<16 | rd
    if (w & 0xFFE0FFE0) == 0x2A0003E0 and rm == src:
        return rd
    # ADD/SUB wD, wN, #imm (32-bit): 0x11000000 / 0x51000000
    if (w & 0xFF000000) in (0x11000000, 0x51000000) and rn == src:
        return rd
    # ADD/SUB wD, wN, wM (shifted reg, 32-bit): 0x0B000000 / 0x4B000000
    if (w & 0xFF200000) in (0x0B000000, 0x4B000000) and (rn == src or rm == src):
        return rd
    return None


def mem_base(w):
    """Base register of a load/store (immediate or register offset forms), else None."""
    op = w & 0x3B000000
    if op in (0x39000000, 0x38000000, 0x29000000, 0x28000000):  # LDR/STR imm, unscaled, pairs
        return (w >> 5) & 31
    return None


def scan(path, imm_filter=None, window=12):
    p = PE(path)
    funcs = a64_funcs(p)
    hits = []
    for name, va, vs, ra, rs in p.secs:
        if name not in ('.text', 'PAGE', 'INIT'):
            continue
        n = min(vs, rs) // 4
        words = struct.unpack_from('<%dI' % n, p.d, ra)
        for i, w in enumerate(words):
            d = decode_ldr_x_imm(w)
            if not d:
                continue
            rt, rb, imm = d
            if imm_filter is not None and imm != imm_filter:
                continue
            tainted = {rt}            # registers holding a truncated copy (w-form) of the pointer
            trunc = set()             # x-registers whose value is a zero-extended 32-bit copy
            for j in range(i + 1, min(n, i + 1 + window)):
                x = words[j]
                for src in list(tainted | trunc):
                    dst = writes_w_from(x, src)
                    if dst is not None:
                        trunc.add(dst)
                b = mem_base(x)
                if b is not None and b in trunc:
                    pc = p.base + va + 4 * i
                    use = p.base + va + 4 * j
                    f = next(((fb, fl) for fb, fl in funcs if fb <= use < fb + fl), None)
                    hits.append((pc, use, imm, f[0] if f else None))
                    break
                # stop if the pointer register is overwritten by an unrelated 64-bit op
    return hits


if __name__ == '__main__':
    imm = int(sys.argv[2], 16) if len(sys.argv) > 2 else None
    seen = set()
    for pc, use, imm_, f in scan(sys.argv[1], imm):
        key = (f, use)
        if key in seen:
            continue
        seen.add(key)
        print('ptr load %s (+0x%x) -> truncated use %s in func %s' % (hex(pc), imm_, hex(use), hex(f) if f else '?'))
