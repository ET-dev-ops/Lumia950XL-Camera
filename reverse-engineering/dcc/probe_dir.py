import struct, sys
d = open(sys.argv[1], 'rb').read()
print('size', len(d), hex(len(d)), 'hdr', d[:8].hex())
for start in (0x36, 0x38):
    off = start; ents = []
    while off + 6 <= 0x200:
        tag, ln = struct.unpack('>HI', d[off:off+6])
        ents.append((off, tag, ln)); off += 6
        if tag == 0xfe9b: break
    total = sum(e[2] for e in ents)
    print('start', hex(start), 'entries', len(ents), 'dir_end', hex(off), 'sum', hex(total), 'dir_end+sum', hex(off+total))
    for e in ents: print('  ', hex(e[0]), hex(e[1]), hex(e[2]))
