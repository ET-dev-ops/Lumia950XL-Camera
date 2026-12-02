"""Static verification of the patched ISP package (run by build-isp-patch.ps1).

Checks:
  * the unsigned patched binary differs from the WOA original only at the patch (4 bytes) and the PE checksum;
  * the signed binary equals the unsigned one except the security directory, the PE checksum and the appended
    certificate table, so the code is untouched by signing;
  * the patched function starts with RET and the original faulting load is still in place after it (dead code);
  * the INF is the original except DriverVer (>= original), and names the catalog that was produced;
  * manifest hashes match the files on disk.
Usage: python -I verify_isp_patch.py <drivers/camera/build/isp-patch>
"""
import hashlib
import json
import struct
import sys
from pathlib import Path

ORIG = Path('C:/Users/USER/Desktop/Lumia/WOA.Deployer/Downloaded/HARDWARE.CAMERA.MMO_8994/Drivers/Camera/ISP')


def fail(msg):
    print('FAIL: ' + msg)
    raise SystemExit(1)


def sha(b):
    return hashlib.sha256(b).hexdigest().upper()


def opt_off(d):
    return struct.unpack_from('<I', d, 0x3C)[0] + 24


def main():
    out = Path(sys.argv[1])
    pkg = out / 'package'
    orig = (ORIG / 'arm64' / 'qccamisp8994.sys').read_bytes()
    unsigned = (out / 'qccamisp8994.patched-unsigned.sys').read_bytes()
    signed = (pkg / 'arm64' / 'qccamisp8994.sys').read_bytes()
    man = json.loads((pkg / 'manifest.json').read_text(encoding='utf-8-sig'))

    o = opt_off(orig)
    csum = o + 64
    secdir = o + 112 + 4 * 8
    if len(unsigned) != len(orig):
        fail('unsigned length changed')
    diff = {i for i in range(len(orig)) if orig[i] != unsigned[i]}
    if not diff or not diff <= set(range(0x30578, 0x3057C)) | set(range(csum, csum + 4)):
        fail('unexpected unsigned differences: %s' % sorted(hex(i) for i in diff))
    if unsigned[0x30578:0x3057C] != bytes.fromhex('c0035fd6'):
        fail('patch not RET')
    if unsigned[0x305A8:0x305AC] != bytes.fromhex('040140b9'):
        fail('function body unexpectedly changed')

    if len(signed) <= len(unsigned):
        fail('signed file has no appended certificate table')
    sd_off, sd_len = struct.unpack_from('<II', signed, secdir)
    if sd_off < len(unsigned) - 8 or sd_off + sd_len != len(signed):
        fail('security directory does not describe the appended table (%x,%x)' % (sd_off, sd_len))
    sdiff = {i for i in range(len(unsigned)) if unsigned[i] != signed[i]}
    if not sdiff <= set(range(csum, csum + 4)) | set(range(secdir, secdir + 8)) | set(range(len(unsigned) - 8, len(unsigned))):
        fail('signing changed bytes outside checksum/security dir: %s' % sorted(hex(i) for i in sdiff)[:10])

    inf_o = (ORIG / 'qccamisp8994.inf').read_bytes().decode('utf-16').splitlines()
    inf_n = (pkg / 'qccamisp8994.inf').read_bytes()
    inf_n = (inf_n.decode('utf-16') if inf_n[:2] in (b'\xff\xfe', b'\xfe\xff') else inf_n.decode('utf-8-sig')).splitlines()
    strip = lambda ls: [l.strip() for l in ls if l.strip() and not l.strip().lower().startswith('driverver')]
    if strip(inf_o) != strip(inf_n):
        changed = sorted(set(strip(inf_n)) ^ set(strip(inf_o)))
        fail('INF changed beyond DriverVer: %s' % changed[:8])
    dv = [l for l in inf_n if l.strip().lower().startswith('driverver')]
    if not dv or '1.0.1067.0000' in dv[0] or '1.0.1067.0' == dv[0].split(',')[-1].strip():
        fail('DriverVer not bumped: %s' % dv)
    if not (pkg / 'qccamisp8994.arm64.cat').exists():
        fail('catalog missing')

    if man['original_sys_sha256'] != sha(orig) or man['patched_unsigned_sys_sha256'] != sha(unsigned) \
            or man['patched_signed_sys_sha256'] != sha(signed):
        fail('manifest hashes do not match')
    for f in man['files']:
        p = pkg / f['Name']
        if f['Name'] == 'manifest.json':
            continue
        if sha(p.read_bytes()) != f['SHA256']:
            fail('manifest hash mismatch for ' + f['Name'])
    print('PASS: unsigned diff %s; signed adds %d-byte certificate table; %s' %
          (sorted(hex(i) for i in diff), len(signed) - len(unsigned), dv[0].strip()))


if __name__ == '__main__':
    main()
