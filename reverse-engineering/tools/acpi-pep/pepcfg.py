import sys

BS = chr(92)


def num(t):
    named = {'Zero': 0, 'One': 1, 'Ones': 0xFFFFFFFFFFFFFFFF}
    if t in named:
        return named[t]
    if t.startswith('0x'):
        return int(t, 16)
    if t.isdigit():
        return int(t)
    return t


def norm(s):
    return s.strip().rstrip(',').strip('"').replace(BS + BS, BS)


def device_block(path, devname):
    L = open(path, encoding='utf-8', errors='replace').read().splitlines()
    start = next(i for i, l in enumerate(L) if norm(l) == devname)
    end = next(i for i in range(start + 1, len(L)) if '"DEVICE"' in L[i])
    return start, end, L[start:end]


def walk(blk):
    toks = [l.strip().rstrip(',') for l in blk]
    toks = [t for t in toks if t and t not in ('{', '}') and not t.startswith('Package')]
    i = 0
    out = []
    ind = {'"COMPONENT"': '', '"FSTATE"': '  ', '"PSTATE_SET"': '  ', '"PSTATE"': '    '}
    while i < len(toks):
        t = toks[i]
        if t in ind:
            out.append('%s%s %s' % (ind[t], t.strip('"'), num(toks[i + 1])))
            i += 2
            continue
        if t == '"BUSARB"':
            a = toks[i + 1:i + 6]
            out[-1] += ' BUSARB %s %s>%s ib=%s ab=%s' % (num(a[0]), a[1].strip('"'), a[2].strip('"'), num(a[3]), num(a[4]))
            i += 6
            continue
        if t == '"CLOCK"':
            a = [x.strip('"') if x.startswith('"') else num(x) for x in toks[i + 1:i + 5]]
            out[-1] += ' CLOCK %s' % a
            i += 5
            continue
        if t == '"FOOTSWITCH"':
            a = toks[i + 1:i + 3]
            out[-1] += ' FOOTSWITCH %s %s' % (a[0].strip('"'), num(a[1]))
            i += 3
            continue
        i += 1
    return out


if __name__ == '__main__':
    s, e, b = device_block(sys.argv[1], sys.argv[2])
    print('lines', s + 1, '-', e)
    print('\n'.join(walk(b)))
