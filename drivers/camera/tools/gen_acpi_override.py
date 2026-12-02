"""Build the VFE0 component-3 DSDT override for the Lumia 950 XL camera stack.

Background: reverse-engineering/reports/VFE_BANDWIDTH_VOTE_PEP.md and VFE_PEP_FIX_SPEC.md.

The WOA ARM64 qccamisp8994.sys registers 4 PoFx components, but the firmware's PEP entry for
\\_SB.VFE0 (Name(CPCC) returned by \\_SB.PEP0.CPMD) lists 3. The PEP refuses the device, so every
ISP power control (VFE clock/bandwidth votes) fails with STATUS_NOT_SUPPORTED. This script adds
an empty 4th component with two F-states to that entry. The shape is copied from components the
same firmware already uses (PCI0, UAR2/UAR8, AUDD).

Inputs (read-only):
  reverse-engineering/analysis/acpi/DSDT-table.aml   (WOA UEFI built-in DSDT; byte-identical to
                                                       the phone's live DSDT read on 2026-12-01)
Outputs (build/, proprietary firmware derivative: do not redistribute):
  build/acpi-override/DSDT-vfe0-c3.aml
  build/acpi-override/Lumia950XL-VFE0-DSDT-Override.reg
  build/acpi-override/manifest.json

The .reg file targets the test-signing-only registry table override in the phone's acpi.sys
(10.0.22000):
  HKLM\\SYSTEM\\CurrentControlSet\\Services\\ACPI\\Parameters\\DSDT\\QCOMM_\\MSM8994_\\00000003
    Action      REG_DWORD  0           (apply)
    00000000 .. REG_BINARY             records {u32 offset, u32 length, data[length]}, each value
                                       <= 0x4000 bytes. Value 00000000 starts with the size record
                                       {table_length, 0}, so acpi.sys allocates the full table
                                       before any data record. Otherwise its grow path copies
                                       old->Length bytes into a smaller buffer.
"""
import hashlib
import json
import struct
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
SRC = ROOT / 'reverse-engineering' / 'analysis' / 'acpi' / 'DSDT-table.aml'
OUT = ROOT / 'drivers' / 'camera' / 'build' / 'acpi-override'

SRC_SHA256 = 'BE6CB0C5B66590FEDF53D265C2D72DD8AD3C8EA61E1997C4FC8CE4538D7260FB'
SRC_LEN = 184851

# Verified offsets (VFE_PEP_FIX_SPEC.md section 3.2).
INSERT_AT = 0x18623                      # end of the VFE0 DEVICE package == end of CPCC package
VFE0_PKG_OP = 0x17008                    # Package op of DEVICE "\_SB.VFE0"
VFE0_NUMELEM = 0x1700C
CPCC_NAME = 0x15D37                      # 08 'CPCC' 12 <pkglen> 03
SCOPE_PEP0 = 0x15D11                     # 10 <pkglen> \._SB_PEP0
SCOPE_SB = 0x24                          # 10 <pkglen> \_SB_   (outer, ends at table end)

OLD = {
    'vfe0_pkglen': 5658,
    'cpcc_pkglen': 10470,
    'scope_pep0_pkglen': 15108,
    'scope_sb_pkglen': 184814,
    'vfe0_numelem': 5,
    'cpcc_numelem': 3,
}

FSTATE0 = b'\x12\x0b\x02\x0dFSTATE\x00\x00'
FSTATE1 = b'\x12\x0b\x02\x0dFSTATE\x00\x01'
COMPONENT_HDR = b'\x0dCOMPONENT\x00'


def component_bytes(index_enc):
    body = b'\x04' + COMPONENT_HDR + index_enc + FSTATE0 + FSTATE1
    return b'\x12' + bytes([len(body) + 1]) + body


NEW_COMPONENT = component_bytes(b'\x0a\x03')   # Package(4){"COMPONENT", 0x3, {"FSTATE",0}, {"FSTATE",1}}
REFERENCE_COMPONENT = component_bytes(b'\x0a\x02')  # identical shape already in this DSDT (AUDD component 2)
DELTA = len(NEW_COMPONENT)

VALUE_LIMIT = 0x4000
REG_KEY = r'HKEY_LOCAL_MACHINE\SYSTEM\CurrentControlSet\Services\ACPI\Parameters\DSDT\QCOMM_\MSM8994_\00000003'


def fail(msg):
    raise SystemExit('ERROR: ' + msg)


def read_pkglen(b, i):
    lead = b[i]
    n = lead >> 6
    if n == 0:
        return lead & 0x3F, 1
    v = lead & 0x0F
    for k in range(n):
        v |= b[i + 1 + k] << (4 + 8 * k)
    return v, n + 1


def encode_pkglen(value, nbytes):
    if nbytes == 1:
        if value > 0x3F:
            fail('pkglen %d does not fit 1 byte' % value)
        return bytes([value])
    max_v = (1 << (4 + 8 * (nbytes - 1))) - 1
    if value > max_v:
        fail('pkglen %d does not fit %d bytes' % (value, nbytes))
    out = [((nbytes - 1) << 6) | (value & 0x0F)]
    v = value >> 4
    for _ in range(nbytes - 1):
        out.append(v & 0xFF)
        v >>= 8
    return bytes(out)


def patch_pkglen(buf, at, old, label):
    val, n = read_pkglen(buf, at)
    if val != old:
        fail('%s pkglen at 0x%X is %d, expected %d' % (label, at, val, old))
    new = encode_pkglen(old + DELTA, n)
    if len(new) != n:
        fail('%s encoding size changed' % label)
    buf[at:at + n] = new
    return n


def build():
    src = SRC.read_bytes()
    if len(src) != SRC_LEN or hashlib.sha256(src).hexdigest().upper() != SRC_SHA256:
        fail('source DSDT does not match the verified firmware table')
    if src[:4] != b'DSDT' or struct.unpack_from('<I', src, 4)[0] != SRC_LEN or sum(src) & 0xFF:
        fail('source header/checksum unexpected')
    if src[10:16] != b'QCOMM ' or src[16:24] != b'MSM8994 ' or struct.unpack_from('<I', src, 24)[0] != 3:
        fail('source OEM fields unexpected')
    if src.count(REFERENCE_COMPONENT) != 1:
        fail('reference component (AUDD component 2) not found exactly once')
    if src.count(NEW_COMPONENT) != 0:
        fail('component-3 bytes already present')

    # Structure assertions before patching.
    if src[VFE0_PKG_OP] != 0x12:
        fail('VFE0 package op missing')
    vfe_len, vfe_n = read_pkglen(src, VFE0_PKG_OP + 1)
    if VFE0_PKG_OP + 1 + vfe_n != VFE0_NUMELEM or src[VFE0_NUMELEM] != OLD['vfe0_numelem']:
        fail('VFE0 NumElements location/value unexpected')
    vfe0_strings = b'\x0dDEVICE\x00\x0d\\_SB.VFE0\x00'
    if src[VFE0_NUMELEM + 1:VFE0_NUMELEM + 1 + len(vfe0_strings)] != vfe0_strings:
        fail('VFE0 DEVICE strings unexpected')
    if VFE0_PKG_OP + 1 + vfe_len != INSERT_AT:
        fail('VFE0 package does not end at the insertion point')
    if src[CPCC_NAME:CPCC_NAME + 6] != b'\x08CPCC\x12':
        fail('Name(CPCC) not at expected offset')
    cp_len, cp_n = read_pkglen(src, CPCC_NAME + 6)
    if CPCC_NAME + 6 + cp_len != INSERT_AT or src[CPCC_NAME + 6 + cp_n] != OLD['cpcc_numelem']:
        fail('CPCC package bounds unexpected')
    if src[SCOPE_PEP0] != 0x10:
        fail('Scope(\\_SB_.PEP0) op missing')
    sp_len, sp_n = read_pkglen(src, SCOPE_PEP0 + 1)
    if src[SCOPE_PEP0 + 1 + sp_n:SCOPE_PEP0 + 1 + sp_n + 10] != b'\\._SB_PEP0':
        fail('Scope(\\_SB_.PEP0) name unexpected')
    if not (SCOPE_PEP0 < CPCC_NAME and INSERT_AT < SCOPE_PEP0 + 1 + sp_len):
        fail('CPCC not inside Scope(\\_SB_.PEP0)')
    if src[SCOPE_SB] != 0x10:
        fail('outer Scope(\\_SB_) op missing')
    sb_len, sb_n = read_pkglen(src, SCOPE_SB + 1)
    if src[SCOPE_SB + 1 + sb_n:SCOPE_SB + 1 + sb_n + 5] != b'\\_SB_' or SCOPE_SB + 1 + sb_len != SRC_LEN:
        fail('outer Scope(\\_SB_) unexpected')

    buf = bytearray(src)
    buf[INSERT_AT:INSERT_AT] = NEW_COMPONENT          # offsets below INSERT_AT are unchanged
    buf[VFE0_NUMELEM] = OLD['vfe0_numelem'] + 1
    patch_pkglen(buf, VFE0_PKG_OP + 1, OLD['vfe0_pkglen'], 'VFE0')
    patch_pkglen(buf, CPCC_NAME + 6, OLD['cpcc_pkglen'], 'CPCC')
    patch_pkglen(buf, SCOPE_PEP0 + 1, OLD['scope_pep0_pkglen'], 'Scope(\\_SB_.PEP0)')
    patch_pkglen(buf, SCOPE_SB + 1, OLD['scope_sb_pkglen'], 'Scope(\\_SB_)')
    new_len = SRC_LEN + DELTA
    struct.pack_into('<I', buf, 4, new_len)
    buf[9] = 0
    buf[9] = (-sum(buf)) & 0xFF
    if len(buf) != new_len or sum(buf) & 0xFF:
        fail('patched length/checksum wrong')

    # Post-patch structure checks.
    v_len, v_n = read_pkglen(buf, VFE0_PKG_OP + 1)
    if VFE0_PKG_OP + 1 + v_len != INSERT_AT + DELTA or buf[VFE0_NUMELEM] != 6:
        fail('patched VFE0 bounds wrong')
    if bytes(buf[INSERT_AT:INSERT_AT + DELTA]) != NEW_COMPONENT:
        fail('inserted bytes wrong')
    if bytes(buf[INSERT_AT + DELTA:]) != src[INSERT_AT:]:
        fail('tail moved incorrectly')
    diff = [i for i in range(INSERT_AT) if buf[i] != src[i]]
    allowed = set(range(4, 8)) | {9} | set(range(VFE0_PKG_OP + 1, VFE0_NUMELEM + 1)) | \
        set(range(CPCC_NAME + 6, CPCC_NAME + 6 + cp_n)) | set(range(SCOPE_PEP0 + 1, SCOPE_PEP0 + 1 + sp_n)) | \
        set(range(SCOPE_SB + 1, SCOPE_SB + 1 + sb_n))
    if not set(diff) <= allowed:
        fail('unexpected byte changes before the insertion point: %s' % [hex(i) for i in diff if i not in allowed])
    return src, bytes(buf), sorted(diff)


def records(table):
    """Return the list of REG_BINARY values (bytes) for the acpi.sys override."""
    values = []
    first = struct.pack('<II', len(table), 0)       # size record: allocate the full table first
    pos = 0
    cur = bytearray(first)
    while pos < len(table):
        room = VALUE_LIMIT - len(cur) - 8
        chunk = table[pos:pos + room]
        cur += struct.pack('<II', pos, len(chunk)) + chunk
        pos += len(chunk)
        values.append(bytes(cur))
        cur = bytearray()
    for v in values:
        if len(v) > VALUE_LIMIT:
            fail('value too large')
    return values


def simulate_acpi_sys(header_only, values):
    """Model FUN_1c00ab158 (acpi.sys 22000) applying records to the 0x24-byte header copy."""
    tbl = bytearray(header_only)
    alloc = struct.unpack_from('<I', tbl, 4)[0]
    for v in values:
        off = 0
        while off < len(v):
            o, ln = struct.unpack_from('<II', v, off)
            hdr_len = struct.unpack_from('<I', tbl, 4)[0]
            if ln == 0:
                if o != hdr_len:
                    new = bytearray(o)
                    n = min(o, hdr_len)
                    new[:n] = tbl[:n]
                    tbl = new
                    alloc = o
            else:
                end = o + ln
                if alloc < end:
                    if hdr_len > end:
                        fail('simulated acpi.sys grow would overrun (old Length %d > new size %d)' % (hdr_len, end))
                    new = bytearray(end)
                    new[:hdr_len] = tbl[:hdr_len]
                    tbl = new
                    alloc = end
                tbl[o:end] = v[off + 8:off + 8 + ln]
            off += 8 + ln
    return bytes(tbl)


def reg_hex(data, indent='  '):
    hexes = ['%02x' % b for b in data]
    lines = []
    line = []
    for h in hexes:
        line.append(h)
        if len(line) == 25:
            lines.append(','.join(line))
            line = []
    if line:
        lines.append(','.join(line))
    return (',\\\r\n' + indent).join(lines)


def write_reg(path, values):
    parts = ['Windows Registry Editor Version 5.00', '',
             '; Lumia 950 XL camera: VFE0 PEP component-3 DSDT override (test-signing only).',
             '; Generated by drivers/camera/tools/gen_acpi_override.py. Do not redistribute.',
             '[%s]' % REG_KEY, '"Action"=dword:00000000']
    for i, v in enumerate(values):
        parts.append('"%08x"=hex:%s' % (i, reg_hex(v)))
    parts.append('')
    path.write_bytes(('\r\n'.join(parts) + '\r\n').encode('utf-16'))


def parse_reg(path):
    """Re-read the generated .reg file and return (action, [values]) exactly as reg.exe would parse it."""
    text = path.read_bytes().decode('utf-16')
    text = text.replace('\\\r\n', '')
    action = None
    values = {}
    for line in text.split('\r\n'):
        line = line.strip()
        if line.startswith('"Action"=dword:'):
            action = int(line.split(':', 1)[1], 16)
        elif line.startswith('"') and '=hex:' in line:
            name, data = line.split('=hex:', 1)
            values[name.strip('"')] = bytes(int(h, 16) for h in data.replace(' ', '').split(',') if h)
    ordered = []
    for i in range(len(values)):
        ordered.append(values['%08x' % i])
    if len(ordered) != len(values):
        fail('reg value names are not contiguous')
    return action, ordered


def stage_scripts():
    src_dir = ROOT / 'drivers' / 'camera' / 'acpi-override'
    for f in sorted(src_dir.iterdir()):
        if f.suffix.lower() in ('.ps1', '.md'):
            (OUT / f.name).write_bytes(f.read_bytes())


def main():
    src, new, diff = build()
    vals = records(new)
    header_only = bytearray(src[:0x24])
    struct.pack_into('<I', header_only, 4, 0x24)
    sim = simulate_acpi_sys(bytes(header_only), vals)
    if sim != new:
        fail('simulated acpi.sys result differs from the patched table')
    OUT.mkdir(parents=True, exist_ok=True)
    aml = OUT / 'DSDT-vfe0-c3.aml'
    aml.write_bytes(new)
    reg = OUT / 'Lumia950XL-VFE0-DSDT-Override.reg'
    write_reg(reg, vals)
    action, reread = parse_reg(reg)
    if action != 0 or reread != vals or simulate_acpi_sys(bytes(header_only), reread) != new:
        fail('re-parsed .reg does not rebuild the patched table')
    stage_scripts()
    man = {
        'source': str(SRC.relative_to(ROOT)), 'source_sha256': SRC_SHA256, 'source_length': SRC_LEN,
        'patched': str(aml.relative_to(ROOT)), 'patched_sha256': hashlib.sha256(new).hexdigest().upper(),
        'patched_length': len(new), 'inserted_at': '0x%X' % INSERT_AT, 'inserted_bytes': NEW_COMPONENT.hex(' '),
        'changed_bytes_before_insert': ['0x%X' % i for i in diff],
        'registry_key': REG_KEY, 'registry_values': len(vals),
        'registry_value_sizes': [len(v) for v in vals],
        'simulated_acpi_sys_result_matches': True,
        'reg_file_reparse_matches': True,
        'reg_file_sha256': hashlib.sha256(reg.read_bytes()).hexdigest().upper(),
    }
    (OUT / 'manifest.json').write_text(json.dumps(man, indent=2) + '\n', encoding='utf-8')
    print(json.dumps(man, indent=2))


if __name__ == '__main__':
    main()
