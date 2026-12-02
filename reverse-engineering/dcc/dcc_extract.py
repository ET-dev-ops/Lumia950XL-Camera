"""Read-only extractor for Lumia CDCC (.dcc) camera-module files.

Every rule here is recovered from the original ARM32 rear sensor library
qccamrearsensor_primarySMIApp8994.sys (sha256 14230b5b...6a99), not invented:

  * Container (FUN_00414ad0, cam_drv_SMIApp_extract_config_data_blocks):
      u32be format (0x1e or 0x1f), u32be total size, ..., u8 block count at 0x34,
      directory at 0x38: format 0x1f -> {u16be tag, u32be size} * count,
      format 0x1e -> {u16be tag, u16be size} * count; data follows the directory.
  * Tag -> slot mapping: same function (switch on tag).
  * Register lists (FUN_0041378c, cam_drv_SMIApp_store_register_settings):
      triples {u16be reg, u8 value}, terminated by 00 00 00 (terminator not stored).
      Slots 0x0c (SW config) and 0x0d (DTI) are binary, not register lists.
  * Interpreter (FUN_004138dc, cam_drv_SMIApp_apply_register_settings):
      reg < 0xfff9 : data byte; consecutive registers coalesce into one burst
                     (max 8 bytes) to the current device/address size
      0xfff9 v     : register address size in bits (8 or 16) for this block
      0xfffa v     : device address for this block (0 = default sensor address)
      0xfffb       : HW module identifier (error outside lens MSR blocks)
      0xfffc v     : apply nested block id v (v==6 or v>10 rejected; v>6 -> v-1)
      0xfffd/e/f v : delay v us / ms / s
      slots 0x10..0x15 (OIS) default to device 0x7c; reg 0x524 is a special
      OIS handshake (FUN_00416320) and breaks bursts.
"""
import json
import struct
import sys

SLOT_BY_TAG = {
    0x00: (0x00, 'idle'), 0x01: (0x01, 'still_vf'), 0x02: (0x02, 'video_vf'),
    0x03: (0x03, 'video_rec'), 0x04: (0x04, 'capture'), 0x05: (0x05, 'override'),
    0x07: (0x06, 'vf_night_mode'), 0x08: (0x07, 'capture_night_mode'),
    0x09: (0x08, 'prod_test_mode'), 0x0a: (0x09, 'seq_shot_mode'),
    0x0c: (0x0c, 'sw_config_data'), 0x0f: (0x0a, 'standby_mode'),
    0x10: (0x0b, 'actuator1_msr'), 0x11: (0x0d, 'dti_data'),
    0x12: (0x0e, 'standby_entering'), 0x13: (0x0f, 'standby_exiting'),
    0x14: (0x10, 'ois_off'), 0x15: (0x11, 'ois_on_vf'), 0x16: (0x12, 'ois_on_video'),
    0x17: (0x13, 'ois_on_still'), 0x18: (0x14, 'ois_init'), 0x19: (0x15, 'ois_deinit'),
}
for _i in range(6):
    SLOT_BY_TAG[0x1a + _i] = (0x16 + _i, f'conditional_config_{_i + 1}')
BINARY_SLOTS = {0x0c, 0x0d}


def parse_container(data):
    fmt, total = struct.unpack('>II', data[:8])
    if fmt not in (0x1e, 0x1f):
        raise ValueError(f'unsupported DCC format {fmt:#x}')
    if total != len(data):
        raise ValueError(f'size field {total:#x} != file size {len(data):#x}')
    count = data[0x34]
    entry = 6 if fmt == 0x1f else 4
    pos = 0x38 + count * entry
    blocks = []
    for i in range(count):
        off = 0x38 + i * entry
        if fmt == 0x1f:
            tag, size = struct.unpack('>HI', data[off:off + 6])
        else:
            tag, size = struct.unpack('>HH', data[off:off + 4])
        blocks.append({'tag': tag, 'offset': pos, 'size': size, 'raw': data[pos:pos + size]})
        pos += size
    return {'format': fmt, 'name': data[8:0x28].split(b'\0')[0].decode('ascii', 'replace'),
            'count': count, 'end': pos, 'trailer': data[pos:].hex(), 'blocks': blocks}


def slot_for(tag):
    if tag > 0xfeff:
        mode = tag & 0xff
        return 0x1c + mode, f'mode_{mode + 1}'
    return SLOT_BY_TAG.get(tag, (None, f'unknown_{tag:#06x}'))


def register_list(raw):
    out = []
    for i in range(0, len(raw) - 2, 3):
        reg, val = struct.unpack('>H', raw[i:i + 2])[0], raw[i + 2]
        if reg == 0 and val == 0:
            return out, True
        out.append((reg, val))
    return out, False


def interpret(slot, entries, lists, default_dev, depth=0):
    """Expand one slot into ordered I2C operations exactly as FUN_004138dc does."""
    ois = 0x10 <= slot <= 0x15
    dev = 0x7c if ois else default_dev
    addr_bits = 16
    ops, run_reg, run = [], None, []

    def flush():
        nonlocal run_reg, run
        if run:
            ops.append({'op': 'write', 'dev': dev, 'addr_bits': addr_bits,
                        'reg': run_reg, 'data': list(run)})
        run_reg, run = None, []

    for reg, val in entries:
        if reg < 0xfff9:
            if ois and reg == 0x524:
                flush()
                ops.append({'op': 'ois_handshake', 'dev': dev, 'reg': reg, 'data': [val]})
                continue
            if run and (run_reg + len(run) != reg or len(run) == 8):
                flush()
            if not run:
                run_reg = reg
            run.append(val)
            continue
        flush()
        if reg == 0xfff9:
            addr_bits = val
        elif reg == 0xfffa:
            dev = (0x7c if ois else default_dev) if val == 0 else val
        elif reg == 0xfffc:
            nested = val - 1 if val > 6 else val
            ops.append({'op': 'apply_block', 'slot': nested})
            if depth < 4 and nested in lists and nested != slot:
                ops.extend(interpret(nested, lists[nested], lists, default_dev, depth + 1))
        elif reg in (0xfffd, 0xfffe, 0xffff):
            ops.append({'op': 'delay_us', 'us': val * {0xfffd: 1, 0xfffe: 1000, 0xffff: 1000000}[reg]})
        else:
            ops.append({'op': 'unsupported', 'reg': reg, 'val': val})
    flush()
    return ops


def mode_summary(entries):
    r = dict(entries)
    g = lambda a: r.get(a)
    w16 = lambda a: (g(a) << 8 | g(a + 1)) if g(a) is not None and g(a + 1) is not None else None
    return {
        'csi_data_format': w16(0x0112), 'csi_lanes': (g(0x0114) + 1) if g(0x0114) is not None else None,
        'output_width': w16(0x034c), 'output_height': w16(0x034e),
        'line_length_pck': w16(0x0342), 'link_bit_rate_mbps': w16(0x0820),
        'x_addr_start': w16(0x0344), 'y_addr_start': w16(0x0346),
        'x_addr_end': w16(0x0348), 'y_addr_end': w16(0x034a),
    }


def main(path, out_json=None, sensor_addr=0x20):
    data = open(path, 'rb').read()
    c = parse_container(data)
    lists, report = {}, []
    for b in c['blocks']:
        slot, name = slot_for(b['tag'])
        item = {'tag': f"{b['tag']:#06x}", 'slot': slot, 'name': name,
                'offset': f"{b['offset']:#x}", 'size': b['size']}
        if slot is not None and slot not in BINARY_SLOTS:
            entries, terminated = register_list(b['raw'])
            lists[slot] = entries
            item.update(entries=len(entries), terminated=terminated)
            if slot >= 0x1c:
                item['summary'] = mode_summary(entries)
        report.append(item)
    for item in report:
        s = item['slot']
        if s in lists:
            item['ops'] = interpret(s, lists[s], lists, sensor_addr)
            item['writes_bytes'] = sum(len(o['data']) for o in item['ops'] if o['op'] == 'write')
    header = {k: c[k] for k in ('format', 'name', 'count', 'trailer')}
    print(f"{path}: format {c['format']:#x} name {c['name']} blocks {c['count']} trailer {c['trailer']}")
    for item in report:
        line = f"  {item['tag']} slot={item['slot']!s:>4} {item['name']:<22} size={item['size']}"
        if 'entries' in item:
            line += f" entries={item['entries']} term={item['terminated']} bytes={item.get('writes_bytes')}"
        if 'summary' in item:
            s = item['summary']
            line += (f" {s['output_width']}x{s['output_height']} fmt={s['csi_data_format']:#06x}"
                     f" lanes={s['csi_lanes']} llp={s['line_length_pck']} link={s['link_bit_rate_mbps']}Mbps")
        print(line)
    if out_json:
        with open(out_json, 'w') as f:
            json.dump({'source': path, 'container': header, 'blocks': report}, f, indent=1)
        print('wrote', out_json)


if __name__ == '__main__':
    main(sys.argv[1], sys.argv[2] if len(sys.argv) > 2 else None)
