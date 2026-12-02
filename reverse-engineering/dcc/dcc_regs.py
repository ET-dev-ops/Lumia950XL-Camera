import struct, sys
from dcc_blocks import blocks
REGLIST_TAGS = None
def triples(b):
    return [(struct.unpack('>H', b[i:i+2])[0], b[i+2]) for i in range(0, len(b) - len(b) % 3, 3)]
if __name__ == '__main__':
    d, bl, _ = blocks(sys.argv[1])
    want = [int(x, 16) for x in sys.argv[2:]]
    for tag, pos, ln, b in bl:
        if tag not in want: continue
        t = triples(b)
        print(f'== block {tag:#06x} @{pos:#x} len {ln} -> {len(t)} triples, rem {ln%3}')
        print(' '.join(f'{r:04x}={v:02x}' for r, v in t))
