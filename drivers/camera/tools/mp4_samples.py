"""Print per-track sample timing from an MP4 (moov/stbl or fragmented moof/trun)."""
import struct
import sys

CONTAINERS = {b'moov', b'trak', b'mdia', b'minf', b'stbl', b'edts', b'moof', b'traf', b'mvex', b'dinf', b'udta'}


def boxes(d, start, end):
    i = start
    while i + 8 <= end:
        size, typ = struct.unpack_from('>I4s', d, i)
        hdr = 8
        if size == 1:
            size = struct.unpack_from('>Q', d, i + 8)[0]
            hdr = 16
        elif size == 0:
            size = end - i
        yield typ, i + hdr, i + size
        i += size


def walk(d, start, end, path, out):
    for typ, s, e in boxes(d, start, end):
        p = path + [typ]
        out.append((p, s, e))
        if typ in CONTAINERS:
            walk(d, s, e, p, out)


def main():
    d = open(sys.argv[1], 'rb').read()
    out = []
    walk(d, 0, len(d), [], out)
    print('top-level:', [p[0].decode() for p, s, e in out if len(p) == 1])
    tracks = []
    cur = None
    for p, s, e in out:
        t = p[-1]
        if t == b'trak':
            cur = {'deltas': [], 'sizes': []}
            tracks.append(cur)
        elif t == b'hdlr' and cur is not None:
            cur['handler'] = d[s + 8:s + 12].decode()
        elif t == b'mdhd' and cur is not None:
            v = d[s]
            cur['timescale'] = struct.unpack_from('>I', d, s + (20 if v == 1 else 12))[0]
            cur['duration'] = struct.unpack_from('>Q' if v == 1 else '>I', d, s + (24 if v == 1 else 16))[0]
        elif t == b'stts' and cur is not None:
            n = struct.unpack_from('>I', d, s + 4)[0]
            for k in range(n):
                cnt, delta = struct.unpack_from('>II', d, s + 8 + 8 * k)
                cur['deltas'] += [delta] * cnt
        elif t == b'stsz' and cur is not None:
            ssize, n = struct.unpack_from('>II', d, s + 4)
            cur['sizes'] = [ssize] * n if ssize else list(struct.unpack_from('>%dI' % n, d, s + 12))
        elif t == b'stss' and cur is not None:
            n = struct.unpack_from('>I', d, s + 4)[0]
            cur['sync'] = list(struct.unpack_from('>%dI' % n, d, s + 8))
    for tr in tracks:
        ts = tr.get('timescale', 1)
        dl = tr['deltas']
        print('\ntrack %s timescale %d duration %.3f s samples %d' % (tr.get('handler'), ts, tr.get('duration', 0) / ts, len(dl)))
        if not dl:
            continue
        ms = [x * 1000.0 / ts for x in dl]
        print('  avg fps %.2f  delta ms min %.1f max %.1f' % (len(dl) / (sum(dl) / ts), min(ms), max(ms)))
        hist = {}
        for m in ms:
            b = round(m / 10) * 10
            hist[b] = hist.get(b, 0) + 1
        print('  delta histogram (10 ms bins):', dict(sorted(hist.items())))
        t = 0.0
        line = []
        for m in ms:
            line.append('%.0f' % m)
        print('  deltas ms:', ' '.join(line))
        if tr['sizes']:
            print('  sizes: first %s ... total %d bytes' % (tr['sizes'][:8], sum(tr['sizes'])))
        if 'sync' in tr:
            print('  sync samples:', tr['sync'][:20], '... (%d)' % len(tr['sync']))


if __name__ == '__main__':
    main()
