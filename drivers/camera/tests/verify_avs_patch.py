"""Static verification of the patched AVS package (run by build-avs-patch.ps1).

Checks:
  * the unsigned patched binary differs from the WOA original only at the patch (4 bytes) and the PE checksum,
    and its checksum is correct;
  * the patch is `strb wzr,[x19]`; the pre-query store (`*out = 1`) and the reply load are untouched;
  * the signed binary equals the unsigned one except the security directory, the PE checksum and the appended
    certificate table, so the code is untouched by signing;
  * the INF is the original except DriverVer (bumped), one added `Reboot` line in [QCCamAvs.NTarm64], and
    camera profile subkey names without the padding around the comma; every OEMCameraProfiles entry of a
    section now has subkeys of exactly that name and no other profile subkeys exist; the catalog it names was
    produced;
  * manifest hashes match the files on disk.
Usage: python -I verify_avs_patch.py <drivers/camera/build/avs-patch>
"""
import hashlib
import json
import re
import struct
import sys
from pathlib import Path

ORIG = Path('C:/Users/USER/Desktop/Lumia/WOA.Deployer/Downloaded/HARDWARE.CAMERA.MMO_8994/Drivers/Camera/VideoStream')
INF_NAME = 'qccamavs.wp638994.inf'
SYS_NAME = 'qccamavs8994.sys'
PATCH_OFF = 0xA3D88
PRESTORE_OFF = 0xA3D40
LOAD_OFF = 0xA3D84


def fail(msg):
    print('FAIL: ' + msg)
    raise SystemExit(1)


def sha(b):
    return hashlib.sha256(b).hexdigest().upper()


def opt_off(d):
    return struct.unpack_from('<I', d, 0x3C)[0] + 24


def pe_checksum(d, csum_off):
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


def inf_lines(b):
    t = b.decode('utf-16') if b[:2] in (b'\xff\xfe', b'\xfe\xff') else b.decode('utf-8-sig')
    return [l.strip() for l in t.splitlines()]


PROFILE_KEY_RE = re.compile(r'^(HKR\s*,\s*")([^",\\]+?)\s*,\s*(\d+)(?=\\)')
OEM_RE = re.compile(r'HKR\s*,\s*,\s*"OEMCameraProfiles"\s*,\s*0\s*,\s*"([^"]*)"')


def unpad_profile_key(line):
    m = PROFILE_KEY_RE.match(line)
    return line if not m else m.group(1) + '%s,%s' % (m.group(2).strip(), m.group(3)) + line[m.end():]


def check_profile_keys(lines):
    """Each section's OEMCameraProfiles entries must equal the set of its profile subkey names, exactly."""
    sec, lists, keys = None, {}, {}
    for l in lines:
        if l.startswith('['):
            sec = l
            continue
        m = OEM_RE.match(l)
        if m:
            lists[sec] = [e for e in m.group(1).split(';') if e]
        m = PROFILE_KEY_RE.match(l)
        if m:
            keys.setdefault(sec, set()).add(l[len(m.group(1)):m.end()])
    if set(keys) - set(lists):
        fail('profile subkeys in sections without OEMCameraProfiles: %s' % sorted(set(keys) - set(lists)))
    for s, entries in lists.items():
        if set(entries) != keys.get(s, set()):
            fail('%s: OEMCameraProfiles %s vs subkeys %s' % (s, entries, sorted(keys.get(s, set()))))
    return {s: len(v) for s, v in lists.items()}


def main():
    out = Path(sys.argv[1])
    pkg = out / 'package'
    orig = (ORIG / 'arm64' / SYS_NAME).read_bytes()
    unsigned = (out / 'qccamavs8994.patched-unsigned.sys').read_bytes()
    signed = (pkg / 'arm64' / SYS_NAME).read_bytes()
    man = json.loads((pkg / 'manifest.json').read_text(encoding='utf-8-sig'))

    o = opt_off(orig)
    csum = o + 64
    secdir = o + 112 + 4 * 8
    if len(unsigned) != len(orig):
        fail('unsigned length changed')
    diff = {i for i in range(len(orig)) if orig[i] != unsigned[i]}
    if not diff or not diff <= set(range(PATCH_OFF, PATCH_OFF + 4)) | set(range(csum, csum + 4)):
        fail('unexpected unsigned differences: %s' % sorted(hex(i) for i in diff))
    if orig[PATCH_OFF:PATCH_OFF + 4] != bytes.fromhex('68020039'):
        fail('original patch site is not strb w8,[x19]')
    if unsigned[PATCH_OFF:PATCH_OFF + 4] != bytes.fromhex('7f020039'):
        fail('patch is not strb wzr,[x19]')
    if unsigned[PRESTORE_OFF:PRESTORE_OFF + 4] != bytes.fromhex('68020039'):
        fail('pre-query store *out = 1 changed')
    if unsigned[LOAD_OFF:LOAD_OFF + 4] != bytes.fromhex('e8434039'):
        fail('reply load ldrb w8,[sp,#0x10] changed')
    if struct.unpack_from('<I', unsigned, csum)[0] != pe_checksum(unsigned, csum):
        fail('unsigned PE checksum is wrong')

    if len(signed) <= len(unsigned):
        fail('signed file has no appended certificate table')
    sd_off, sd_len = struct.unpack_from('<II', signed, secdir)
    if sd_off < len(unsigned) - 8 or sd_off + sd_len != len(signed):
        fail('security directory does not describe the appended table (%x,%x)' % (sd_off, sd_len))
    sdiff = {i for i in range(len(unsigned)) if unsigned[i] != signed[i]}
    if not sdiff <= set(range(csum, csum + 4)) | set(range(secdir, secdir + 8)) | set(range(len(unsigned) - 8, len(unsigned))):
        fail('signing changed bytes outside checksum/security dir: %s' % sorted(hex(i) for i in sdiff)[:10])
    if struct.unpack_from('<I', signed, csum)[0] != pe_checksum(signed, csum):
        fail('signed PE checksum is wrong')

    inf_o = inf_lines((ORIG / INF_NAME).read_bytes())
    inf_n = inf_lines((pkg / INF_NAME).read_bytes())
    # Remove exactly the one added Reboot line, which must sit in [QCCamAvs.NTarm64].
    section, reboot_at = None, []
    for i, l in enumerate(inf_n):
        if l.startswith('['):
            section = l.lower()
        elif l.lower() == 'reboot':
            reboot_at.append((i, section))
    if len(reboot_at) != 1 or reboot_at[0][1] != '[qccamavs.ntarm64]':
        fail('expected one Reboot line in [QCCamAvs.NTarm64], found %s' % reboot_at)
    inf_n_base = inf_n[:reboot_at[0][0]] + inf_n[reboot_at[0][0] + 1:]
    strip = lambda ls: [l for l in ls if l and not l.lower().startswith('driverver')]
    inf_o_unpadded = [unpad_profile_key(l) for l in inf_o]
    renamed = sum(1 for a, b in zip(inf_o, inf_o_unpadded) if a != b)
    if strip(inf_o_unpadded) != strip(inf_n_base):
        changed = sorted(set(strip(inf_n_base)) ^ set(strip(inf_o_unpadded)))
        fail('INF changed beyond DriverVer, Reboot and profile key names: %s' % changed[:8])
    if renamed != 127:
        fail('expected 127 profile lines renamed, got %d' % renamed)
    profiles = check_profile_keys(inf_n)
    dv = [l for l in inf_n if l.lower().startswith('driverver')]
    if len(dv) != 1 or dv[0].split(',')[-1].strip() in ('1.0.0.0', '1.0.0.0000') or '03/18/2021' in dv[0]:
        fail('DriverVer not bumped: %s' % dv)
    if not any(l.replace(' ', '').lower() == 'catalogfile.ntarm64=qccamavs8994.arm64.cat' for l in inf_n):
        fail('INF does not name qccamavs8994.arm64.cat')
    if not (pkg / 'qccamavs8994.arm64.cat').exists():
        fail('catalog missing')

    if man['original_sys_sha256'] != sha(orig) or man['patched_unsigned_sys_sha256'] != sha(unsigned) \
            or man['patched_signed_sys_sha256'] != sha(signed):
        fail('manifest hashes do not match')
    for f in man['files']:
        if f['Name'] == 'manifest.json':
            continue
        if sha((pkg / f['Name']).read_bytes()) != f['SHA256']:
            fail('manifest hash mismatch for ' + f['Name'])
    for script in ('AvsPatch-Common.ps1', 'Install-AvsPatch.ps1', 'Rollback-AvsPatch.ps1', 'Check-AvsPatch.ps1',
                   'Lumia950XLCamera-Test.cer'):
        if not (pkg / script).exists():
            fail('package is missing ' + script)
    for private in ('Lumia950XLCamera-Test.pfx', 'pfx-password.txt'):
        if any(p.name == private for p in pkg.rglob('*')):
            fail('private signing file in package: ' + private)
    print('PASS: unsigned diff %s; signed adds %d-byte certificate table; %s; Reboot in [QCCamAvs.NTarm64]; '
          '%d profile lines renamed, profile keys match OEMCameraProfiles %s' %
          (sorted(hex(i) for i in diff), len(signed) - len(unsigned), dv[0], renamed, profiles))


if __name__ == '__main__':
    main()
