r"""Patch the WOA ARM64 qccamavs8994.sys so AVS never enables the CPP temporal denoise (TNR).

Background: reverse-engineering/reports/CPP_TNR_FIX_OPTIONS.md (option B) and
CPP_TEMPORAL_BF_AEC_SENSORINFO.md.
With the phone's CPP (version 0x50000000), the ISP's GET_CAPABILITIES reply (cmd 0x13D) has byte 0 = 1, so
AVS turns on the CPP temporal BF. Every CPP PROCESS_FRAME then fails its next-state buffer check and no frame
leaves the CPP. W10M never ran TNR on this phone.
FUN_1400a4928 copies byte 0 of that reply into the caller's flag. Its two callers are
ConfigureTemporalDenoise (FUN_1400a3920, flag = TemporalDenoise +0x484) and IsTemporalDenoiseByPassed
(FUN_1400a4998).
Fix: the copy `strb w8,[x19]` at VA 0x1400a4988 becomes `strb wzr,[x19]`, so a successful query always reports
"no HW TNR". CPP wavelet denoise reads the same reply through its own function (FUN_14009c700) and is not
touched. The store at VA 0x1400a4940 (`*out = 1` before the query) stays as it is.

The INF gets two changes:
  1. One added line: `Reboot` in [QCCamAvs.NTarm64], so the device switch waits for a reboot (like the ISP INF)
     instead of restarting the AVS stack live.
  2. Camera profile subkey names without padding (2026-12-02). Windows' INF profile parser (MFSensorGroup.dll
     ProfileParserInf) opens each "OEMCameraProfiles" entry, e.g. "KSCAMERAPROFILE_HighQualityPhoto,0", as a
     subkey with RegOpenKeyExW. The Qualcomm INF creates the subkeys as "KSCAMERAPROFILE_HighQualityPhoto      , 0",
     so the open fails, the sensor group is not built, and no frame-source group exists. The INF's own reference
     comment gives the format without spaces ("KSCAMERAPROFILE_HighQualityPhoto,0\PINNAME_IMAGE").
     Evidence: reverse-engineering/reports/FRAME_DELIVERY_AND_CAMERA_APP.md section 3.
The build script then bumps DriverVer with stampinf.

Inputs (read-only reference; never modified):
  C:/Users/USER/Desktop/Lumia/WOA.Deployer/Downloaded/HARDWARE.CAMERA.MMO_8994/Drivers/Camera/VideoStream
Output (modified Qualcomm binary: test use only, do not redistribute):
  drivers/camera/build/avs-patch/package/{qccamavs.wp638994.inf, arm64/qccamavs8994.sys}
  drivers/camera/build/avs-patch/patch-record.json
"""
import hashlib
import json
import re
import shutil
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = Path('C:/Users/USER/Desktop/Lumia/WOA.Deployer/Downloaded/HARDWARE.CAMERA.MMO_8994/Drivers/Camera/VideoStream')
OUT = ROOT / 'drivers' / 'camera' / 'build' / 'avs-patch'
PKG = OUT / 'package'
INF_NAME = 'qccamavs.wp638994.inf'
SYS_NAME = 'qccamavs8994.sys'

SYS_SHA256 = 'F5B1542D1302D52A0612D1CC1AC322D1C1917DA16B202E889E3111B079231439'
INF_SHA256 = 'FAFC76AEAE3443B40AAD01026ABB80E17169081725B84AFA5DE5A24D0E3274BD'

FUNC_VA = 0x1400A4928              # FUN_1400a4928: query ISP cmd 0x13D, copy reply byte 0 to *out
FUNC_OFF = 0xA3D28
FUNC_LEN = 0x70
FUNC_SHA256 = 'EC84A4A36A1C7883BDB9FA04AAD11E696FF825A38EC9072E901786EED5BFB647'
PATCH_VA = 0x1400A4988
PATCH_OFF = 0xA3D88
OLD = bytes.fromhex('68020039')    # strb w8,[x19]   (*out = reply byte 0)
NEW = bytes.fromhex('7f020039')    # strb wzr,[x19]  (*out = 0)
CONTEXT = {                        # file offset: (bytes, meaning) - checked before patching, unchanged after
    0xA3D28: ('f30f1ff8', 'str x19,[sp,#-0x10]!  (function entry)'),
    0xA3D40: ('68020039', 'strb w8,[x19]  (*out = 1 before the query; must stay)'),
    0xA3D6C: ('a1278052', 'mov w1,#0x13d  (ISP command)'),
    0xA3D84: ('e8434039', 'ldrb w8,[sp,#0x10]  (reply byte 0)'),
    0xA3D94: ('c0035fd6', 'ret  (function end)'),
}
QUERY_BL = (0x1400A4970, 0x1400DF088)   # bl to the ISP command sender
SRC_HEADER_CSUM = 0x00245D91      # value stored in the WOA ARM64 header (stale)
SRC_COMPUTED_CSUM = 0x0023699F    # what the file actually sums to (matches imagehlp)
CALLERS = {0x1400A3958:'ConfigureTemporalDenoise FUN_1400a3920',
           0x1400A49C8: 'IsTemporalDenoiseByPassed FUN_1400a4998'}

INF_ANCHOR = '[QCCamAvs.NTarm64]\r\nCopyFiles = Drivers_Dir_A64\r\n'
INF_ADDED = 'Reboot\r\n'

# HKR, "<profile> , <index>\<pin>", ...  ->  HKR, "<profile>,<index>\<pin>", ...
PROFILE_KEY_RE = re.compile(r'^(\s*HKR\s*,\s*")([^",\\]+?)\s*,\s*(\d+)(?=\\)')
PROFILE_SECTIONS = {'[QCCamAvs.Reg.BackSensor]': 8, '[QCCamAvs.Reg.FrontSensor]': 6}   # profiles per section
PROFILE_LINES = 127                # HKR lines under the 14 profile subkeys in the analysed INF


def section_of(lines):
    sec = None
    for line in lines:
        s = line.strip()
        if s.startswith('['):
            sec = s
        yield sec, line


def oem_profiles(lines):
    """{section: [entries of its OEMCameraProfiles value]}"""
    out = {}
    for sec, line in section_of(lines):
        m = re.match(r'\s*HKR\s*,\s*,\s*"OEMCameraProfiles"\s*,\s*0\s*,\s*"([^"]*)"', line)
        if m:
            if sec in out:
                fail('two OEMCameraProfiles values in ' + sec)
            out[sec] = [e for e in m.group(1).split(';') if e]
    return out


def fix_profile_keys(text):
    """Remove the padding around the comma in profile subkey names; check they then match OEMCameraProfiles."""
    lines = text.split('\r\n')
    lists = oem_profiles(lines)
    if {s: len(v) for s, v in lists.items()} != PROFILE_SECTIONS:
        fail('OEMCameraProfiles lists differ from the analysed INF: %s' % {s: len(v) for s, v in lists.items()})
    renamed, changed, keys = {}, 0, {}
    out = []
    for sec, line in section_of(lines):
        m = PROFILE_KEY_RE.match(line)
        if m:
            if sec not in lists:
                fail('profile subkey outside a profile section: ' + line.strip())
            old_key = line[len(m.group(1)):m.end()]
            new_key = '%s,%s' % (m.group(2).strip(), m.group(3))
            line = m.group(1) + new_key + line[m.end():]
            keys.setdefault(sec, set()).add(new_key)
            if old_key != new_key:
                renamed[(sec, old_key)] = new_key
                changed += 1
        out.append(line)
    for sec, entries in lists.items():
        if set(entries) != keys.get(sec, set()) or len(set(entries)) != len(entries):
            fail('%s: OEMCameraProfiles %s vs subkeys %s' % (sec, sorted(entries), sorted(keys.get(sec, set()))))
    if changed != PROFILE_LINES or len(renamed) != sum(PROFILE_SECTIONS.values()):
        fail('expected %d lines / %d keys renamed, got %d / %d' % (PROFILE_LINES, sum(PROFILE_SECTIONS.values()),
                                                                  changed, len(renamed)))
    return '\r\n'.join(out), changed, [{'section': s, 'old': o, 'new': n} for (s, o), n in renamed.items()]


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


def imagehlp_checksum(path):
    """PE checksum as Windows computes it (imagehlp MapFileAndCheckSumW); None off Windows."""
    if sys.platform != 'win32':
        return None
    import ctypes
    from ctypes import wintypes
    hdr, cs = wintypes.DWORD(), wintypes.DWORD()
    if ctypes.WinDLL('imagehlp').MapFileAndCheckSumW(ctypes.c_wchar_p(str(path)), ctypes.byref(hdr),
                                                      ctypes.byref(cs)) != 0:
        fail('MapFileAndCheckSumW failed for %s' % path)
    return cs.value


def bl_target(word, pc):
    if (word & 0xFC000000) != 0x94000000:
        return None
    imm = word & 0x3FFFFFF
    if imm & 0x2000000:
        imm -= 1 << 26
    return pc + imm * 4


def main():
    d = (SRC / 'arm64' / SYS_NAME).read_bytes()
    inf = (SRC / INF_NAME).read_bytes()
    if sha(d) != SYS_SHA256:
        fail('source qccamavs8994.sys is not the analysed build')
    if sha(inf) != INF_SHA256:
        fail('source INF differs from the analysed package')
    e, opt, base, secs = pe_layout(d)
    if va_to_off(base, secs, FUNC_VA) != FUNC_OFF or va_to_off(base, secs, PATCH_VA) != PATCH_OFF:
        fail('VA/offset mapping changed')
    if sha(d[FUNC_OFF:FUNC_OFF + FUNC_LEN]) != FUNC_SHA256:
        fail('FUN_1400a4928 bytes differ from the analysed build')
    if d[PATCH_OFF:PATCH_OFF + 4] != OLD:
        fail('patch site is not strb w8,[x19]')
    for off, (hexb, meaning) in CONTEXT.items():
        if d[off:off + 4] != bytes.fromhex(hexb):
            fail('context instruction differs at 0x%X (%s)' % (off, meaning))
    pc, target = QUERY_BL
    if bl_target(struct.unpack_from('<I', d, va_to_off(base, secs, pc))[0], pc) != target:
        fail('query call no longer reaches the ISP command sender')
    for pc, label in CALLERS.items():
        if bl_target(struct.unpack_from('<I', d, va_to_off(base, secs, pc))[0], pc) != FUNC_VA:
            fail('caller %s does not BL FUN_1400a4928' % label)
    csum_off = opt + 64
    old_csum = struct.unpack_from('<I', d, csum_off)[0]
    src_csum = pe_checksum(d, csum_off)
    # The WOA ARM64 header holds a stale checksum (the ARM32 copy's verifies). The phone loads it anyway.
    if (old_csum, src_csum) != (SRC_HEADER_CSUM, SRC_COMPUTED_CSUM):
        fail('source PE checksum fields changed: header 0x%08X computed 0x%08X' % (old_csum, src_csum))
    if imagehlp_checksum(SRC / 'arm64' / SYS_NAME) not in (None, src_csum):
        fail('checksum algorithm disagrees with imagehlp MapFileAndCheckSumW')
    if struct.unpack_from('<II', d, opt + 112 + 4 * 8) != (0, 0):
        fail('source unexpectedly has an embedded signature')

    p = bytearray(d)
    p[PATCH_OFF:PATCH_OFF + 4] = NEW
    new_csum = pe_checksum(bytes(p), csum_off)
    struct.pack_into('<I', p, csum_off, new_csum)
    diff = [i for i in range(len(d)) if p[i] != d[i]]
    allowed = set(range(PATCH_OFF, PATCH_OFF + 4)) | set(range(csum_off, csum_off + 4))
    if not diff or not set(diff) <= allowed:
        fail('unexpected byte differences: %s' % [hex(i) for i in diff])
    for off, (hexb, meaning) in CONTEXT.items():
        if p[off:off + 4] != bytes.fromhex(hexb):
            fail('patch touched context instruction at 0x%X' % off)

    if inf[:2] != b'\xff\xfe':
        fail('source INF is not UTF-16LE with BOM')
    text = inf[2:].decode('utf-16-le')
    if text.count(INF_ANCHOR) != 1:
        fail('INF anchor [QCCamAvs.NTarm64] / CopyFiles not found exactly once')
    if any(l.strip().lower() == 'reboot' for l in text.splitlines()):
        fail('source INF already has a Reboot directive')
    new_text = text.replace(INF_ANCHOR, INF_ANCHOR + INF_ADDED)
    new_text, profile_lines, profile_keys = fix_profile_keys(new_text)
    new_inf = b'\xff\xfe' + new_text.encode('utf-16-le')

    if PKG.exists():
        shutil.rmtree(PKG)
    (PKG / 'arm64').mkdir(parents=True)
    (PKG / 'arm64' / SYS_NAME).write_bytes(bytes(p))
    (PKG / INF_NAME).write_bytes(new_inf)
    if imagehlp_checksum(PKG / 'arm64' / SYS_NAME) not in (None, new_csum):
        fail('patched checksum disagrees with imagehlp MapFileAndCheckSumW')
    rec = {
        'source_dir': str(SRC), 'source_sys_sha256': SYS_SHA256, 'source_inf_sha256': INF_SHA256,
        'patched_unsigned_sys_sha256': sha(bytes(p)),
        'patch': {'va': '0x%X' % PATCH_VA, 'file_offset': '0x%X' % PATCH_OFF,
                  'old': OLD.hex(' '), 'new': NEW.hex(' '),
                  'meaning': 'FUN_1400a4928: strb w8,[x19] -> strb wzr,[x19] (CPP temporal denoise always reported '
                             'unsupported; CPP wavelet denoise unchanged)'},
        'pe_checksum': {'offset': '0x%X' % csum_off, 'old_header': '0x%08X' % old_csum,
                        'old_computed': '0x%08X' % src_csum, 'new': '0x%08X' % new_csum,
                        'note': 'source header checksum was stale; the patched file carries the correct one'},
        'changed_offsets': ['0x%X' % i for i in diff],
        'context_verified': {'0x%X' % k: v[1] for k, v in CONTEXT.items()},
        'callers_verified': list(CALLERS.values()),
        'inf_change': 'added "Reboot" to [QCCamAvs.NTarm64]; camera profile subkey names without padding '
                      '(%d HKR lines, %d keys) so they match OEMCameraProfiles; DriverVer is set later by stampinf'
                      % (profile_lines, len(profile_keys)),
        'profile_keys_renamed': profile_keys,
    }
    OUT.mkdir(parents=True, exist_ok=True)
    (OUT / 'patch-record.json').write_text(json.dumps(rec, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(rec, indent=2))


if __name__ == '__main__':
    main()
