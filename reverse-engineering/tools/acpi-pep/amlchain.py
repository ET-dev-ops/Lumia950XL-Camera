"""List PkgLength-bearing AML objects (Scope/Method/Device) whose range strictly contains an offset."""
import sys

BS = 0x5C  # backslash


def pkglen(b, i):
    lead = b[i]
    n = lead >> 6
    if n == 0:
        return lead & 0x3F, 1
    v = lead & 0x0F
    for k in range(n):
        v |= b[i + 1 + k] << (4 + 8 * k)
    return v, n + 1


def looks_like_name(nm):
    c = nm[0]
    return c in (BS, ord('^'), ord('_'), ord('.'), ord('/')) or 65 <= c <= 90


def enclosing(d, ins):
    out = []
    for j in range(36, ins):
        op = d[j]
        if op in (0x10, 0x14) or (op == 0x5B and d[j + 1] == 0x82):
            p = j + 1 if op != 0x5B else j + 2
            L, n = pkglen(d, p)
            end = p + L
            if p < ins < end <= len(d) and L > 1 and looks_like_name(d[p + n:p + n + 10]):
                out.append((j, op, p, L, n, end, d[p + n:p + n + 10]))
    return out


if __name__ == '__main__':
    d = open(sys.argv[1], 'rb').read()
    ins = int(sys.argv[2], 16)
    for j, op, p, L, n, end, nm in enclosing(d, ins):
        print(hex(j), hex(op), 'pkglen@', hex(p), 'L', L, 'enc', n, 'end', hex(end), nm)
