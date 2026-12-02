import struct, sys
def blocks(path):
    d = open(path, 'rb').read()
    count, size = struct.unpack('>II', d[:8])
    assert size == len(d), (size, len(d))
    off = 0x38; ents = []
    while True:
        tag, ln = struct.unpack('>HI', d[off:off+6]); ents.append((tag, ln)); off += 6
        if tag == 0xfe9b: break
    pos = off; out = []
    for tag, ln in ents:
        out.append((tag, pos, ln, d[pos:pos+ln])); pos += ln
    return d, out, pos
if __name__ == '__main__':
    d, bl, end = blocks(sys.argv[1])
    print('blocks', len(bl), 'end', hex(end), 'trailer', d[end:].hex())
    for tag, pos, ln, b in bl:
        desc = ''
        if len(b) > 8:
            dl = struct.unpack('>H', b[4:6])[0]
            desc = b[8:8+dl].split(b'\0')[0].decode('latin1', 'replace')
        print(f'{tag:#06x} @{pos:#08x} len={ln:#08x} hdr={b[:8].hex()} desc={desc!r}')
