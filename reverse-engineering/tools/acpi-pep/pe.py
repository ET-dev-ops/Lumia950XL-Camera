import struct,sys
class PE:
    def __init__(s,path):
        s.d=open(path,'rb').read(); d=s.d
        e=struct.unpack_from('<I',d,0x3c)[0]; s.nsec=struct.unpack_from('<H',d,e+6)[0]; opt=struct.unpack_from('<H',d,e+20)[0]
        magic=struct.unpack_from('<H',d,e+24)[0]; s.base=struct.unpack_from('<Q',d,e+24+24)[0] if magic==0x20b else struct.unpack_from('<I',d,e+24+28)[0]
        so=e+24+opt; s.secs=[]
        for i in range(s.nsec):
            n,vs,va,rs,ra=struct.unpack_from('<8sIIII',d,so+40*i); s.secs.append((n.rstrip(b'\0').decode(),va,vs,ra,rs))
    def off(s,va):
        rva=va-s.base if va>=s.base else va
        for n,v,vs,ra,rs in s.secs:
            if v<=rva<v+max(vs,rs): return ra+rva-v
        raise ValueError(hex(va))
    def rd(s,va,n): o=s.off(va); return s.d[o:o+n]
    def u32(s,va): return struct.unpack('<I',s.rd(va,4))[0]
    def u64(s,va): return struct.unpack('<Q',s.rd(va,8))[0]
    def guid(s,va):
        b=s.rd(va,16); a,b1,c=struct.unpack_from('<IHH',b); return '%08X-%04X-%04X-%s-%s'%(a,b1,c,b[8:10].hex().upper(),b[10:].hex().upper())

def a64_funcs(p):
    """ARM64 .pdata: (begin, length) list."""
    out = []
    for n, va, vs, ra, rs in p.secs:
        if n != '.pdata':
            continue
        for k in range(0, vs // 8):
            b, u = struct.unpack_from('<II', p.d, ra + 8 * k)
            if b == 0:
                continue
            if u & 3:  # packed unwind
                ln = ((u >> 2) & 0x7FF) * 4
            else:
                x = struct.unpack_from('<I', p.d, p.off(p.base + u))[0]
                ln = (x & 0x3FFFF) * 4
            out.append((p.base + b, ln))
    return sorted(out)

def a64_containing(p, va):
    for b, ln in a64_funcs(p):
        if b <= va < b + ln:
            return b, ln
    return None
