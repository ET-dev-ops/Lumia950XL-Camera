"""Patch the WOA ARM64 qccamisp8994.sys so its broken debug register dump returns immediately.

Background: reverse-engineering/reports/ISP_MUTEX_LEAK_APC_MISMATCH.md.
FUN_140031178 logs every VFE register ("DUALISP VFE%d - 0x%x = 0x%x"). It truncates the 64-bit
register pointer to 32 bits before reading it, which faults on ARM64. DAL_vfe_start calls it on
every PIX-path start, right after the bandwidth vote; warm-start capture calls it too. AVS catches
the fault, and the ISP's global command mutex leaks: bugcheck 0x1 APC_INDEX_MISMATCH.
Fix: replace its first instruction with RET. The function is void and only logs.

Inputs (read-only reference; never modified):
  C:/Users/USER/Desktop/Lumia/WOA.Deployer/Downloaded/HARDWARE.CAMERA.MMO_8994/Drivers/Camera/ISP
Output (modified Qualcomm binary: test use only, do not redistribute):
  drivers/camera/build/isp-patch/package/{qccamisp8994.inf, arm64/qccamisp8994.sys}
  drivers/camera/build/isp-patch/patch-record.json
"""
import hashlib
import json
import shutil
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = Path('C:/Users/USER/Desktop/Lumia/WOA.Deployer/Downloaded/HARDWARE.CAMERA.MMO_8994/Drivers/Camera/ISP')
OUT = ROOT / 'drivers' / 'camera' / 'build' / 'isp-patch'
PKG = OUT / 'package'

SYS_SHA256 = '22E946413ACED6C7C5073DE687A3578D1D0C5A97E02DC12D2C5F82170C14FAB4'
INF_SHA256 = '79984BF18BAC4BC7437F37F8D976D09C508CD8B21D609CCBEEA425E115DDA5D7'

FUNC_VA = 0x140031178
FUNC_OFF = 0x30578
FUNC_LEN = 0x70
FUNC_SHA256 = 'F4AC2E19095EFCDF8A6E019A7398F6317B017038C7A5D0F01BCCD8C42EFBDA54'
OLD = bytes.fromhex('f353bea9')    # stp x19,x20,[sp,#-0x20]!
NEW = bytes.fromhex('c0035fd6')    # ret
FAULT_OFF = 0x305A8                # ldr w4,[x8]  (the truncated-pointer read)
FAULT_INSN = bytes.fromhex('040140b9')
CALLERS = {0x67A28: 'DAL_vfe_start (VA 0x14007b428)', 0x6DF98: 'warm-start capture (VA 0x140081998)'}


def fail(msg):
    raise SystemExit('ERROR: ' + msg)


def sha(b):
    return hashlib.sha256(b).hexdigest().upper()


def pe_layout(d):
    e = struct.unpack_from('<I', d, 0x3C)[0]
    if d[e:e + 4] != b'PE\0\0' or struct.unpack_from('<H', d, e + 4)[0] != 0xAA64:
        fail('not an ARM64 PE')
    opt = e + 24
    if struct.unpack_from('<H', d, opt)[0] != 0x20B:
        fail('not PE32+')
    base = struct.unpack_from('<Q', d, opt + 24)[0]
    nsec = struct.unpack_from('<H', d, e + 6)[0]
    optsz = struct.unpack_from('<H', d, e + 20)[0]
    secs = []
    for i in range(nsec):
        so = opt + optsz + 40 * i
        name, vsz, va, rsz, raw = struct.unpack_from('<8sIIII', d, so)
        secs.append((name.rstrip(b'\0').decode(), va, vsz, raw, rsz))
    return e, opt, base, secs


def va_to_off(base, secs, va):
    rva = va - base
    for n, v, vs, raw, rs in secs:
        if v <= rva < v + max(vs, rs):
            return raw + rva - v
    fail('VA outside sections: 0x%X' % va)


def pe_checksum(d, csum_off):
    """Standard PE image checksum (as in imagehlp CheckSumMappedFile)."""
    total = 0
    n = len(d)
    if n % 2:
        d = d + b'\0'
    for i in range(0, len(d), 2):
        if i == csum_off or i == csum_off + 2:
            continue
        total += struct.unpack_from('<H', d, i)[0]
        total = (total & 0xFFFF) + (total >> 16)
    total = (total & 0xFFFF) + (total >> 16)
    return (total + n) & 0xFFFFFFFF


def bl_target(word, pc):
    if (word & 0xFC000000) != 0x94000000:
        return None
    imm = word & 0x3FFFFFF
    if imm & 0x2000000:
        imm -= 1 << 26
    return pc + imm * 4


def main():
    sys_src = SRC / 'arm64' / 'qccamisp8994.sys'
    inf_src = SRC / 'qccamisp8994.inf'
    d = sys_src.read_bytes()
    inf = inf_src.read_bytes()
    if sha(d) != SYS_SHA256:
        fail('source qccamisp8994.sys is not the analysed build')
    if sha(inf) != INF_SHA256:
        fail('source INF differs from the analysed package')
    e, opt, base, secs = pe_layout(d)
    if va_to_off(base, secs, FUNC_VA) != FUNC_OFF:
        fail('function VA/offset mapping changed')
    if sha(d[FUNC_OFF:FUNC_OFF + FUNC_LEN]) != FUNC_SHA256:
        fail('dump function bytes differ from the analysed build')
    if d[FUNC_OFF:FUNC_OFF + 4] != OLD or d[FAULT_OFF:FAULT_OFF + 4] != FAULT_INSN:
        fail('prologue/faulting instruction not as expected')
    if d[FUNC_OFF + FUNC_LEN - 4:FUNC_OFF + FUNC_LEN] != NEW:
        fail('function does not end with RET where expected')
    for off, label in CALLERS.items():
        pc = base + next(v + off - raw for n, v, vs, raw, rs in secs if raw <= off < raw + rs)
        if bl_target(struct.unpack_from('<I', d, off)[0], pc) != FUNC_VA:
            fail('caller %s does not BL the dump function' % label)
    csum_off = opt + 64
    old_csum = struct.unpack_from('<I', d, csum_off)[0]
    if pe_checksum(d, csum_off) != old_csum:
        fail('source PE checksum does not verify (checksum algorithm mismatch?)')
    secdir = struct.unpack_from('<II', d, opt + 112 + 4 * 8)
    if secdir != (0, 0):
        fail('source unexpectedly has an embedded signature')

    p = bytearray(d)
    p[FUNC_OFF:FUNC_OFF + 4] = NEW
    new_csum = pe_checksum(bytes(p), csum_off)
    struct.pack_into('<I', p, csum_off, new_csum)
    diff = [i for i in range(len(d)) if p[i] != d[i]]
    allowed = set(range(FUNC_OFF, FUNC_OFF + 4)) | set(range(csum_off, csum_off + 4))
    if not diff or not set(diff) <= allowed:
        fail('unexpected byte differences: %s' % [hex(i) for i in diff])

    if PKG.exists():
        shutil.rmtree(PKG)
    (PKG / 'arm64').mkdir(parents=True)
    (PKG / 'arm64' / 'qccamisp8994.sys').write_bytes(bytes(p))
    (PKG / 'qccamisp8994.inf').write_bytes(inf)
    rec = {
        'source_dir': str(SRC), 'source_sys_sha256': SYS_SHA256, 'source_inf_sha256': INF_SHA256,
        'patched_unsigned_sys_sha256': sha(bytes(p)),
        'patch': {'va': '0x%X' % FUNC_VA, 'file_offset': '0x%X' % FUNC_OFF,
                  'old': OLD.hex(' '), 'new': NEW.hex(' '), 'meaning': 'FUN_140031178 (DUALISP VFE register dump) -> ret'},
        'pe_checksum': {'offset': '0x%X' % csum_off, 'old': '0x%08X' % old_csum, 'new': '0x%08X' % new_csum},
        'changed_offsets': ['0x%X' % i for i in diff],
        'callers_verified': list(CALLERS.values()),
    }
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'patch-record.json').write_text(json.dumps(rec, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(rec, indent=2))


if __name__ == '__main__':
    main()
