"""Generate build/generated/lumia_dcc_tables.h from the original module CDCC file.

The register data is NOT written by hand: it is decoded from the read-only reference
copy of the original Lumia module file (default 0AEACA05.dcc) with the parser/
interpreter rules recovered from qccamrearsensor_primarySMIApp8994.sys
(see reverse-engineering/reports/REAR_SENSOR_DCC_AND_STREAM_SEQUENCE.md).

The generated header contains proprietary module configuration data. It is written
under build/ and must not be redistributed.

Usage: gen_dcc_tables.py DCC_FILE OUTPUT_HEADER MODE_NUMBER(1-based)
"""
import hashlib
import struct
import importlib.util
import sys
from pathlib import Path

WORKSPACE = Path(__file__).resolve().parents[3]
EXTRACT = WORKSPACE / 'reverse-engineering' / 'dcc' / 'dcc_extract.py'

spec = importlib.util.spec_from_file_location('dcc_extract', EXTRACT)
dcc = importlib.util.module_from_spec(spec)
spec.loader.exec_module(dcc)

SENSOR_ADDR = 0x20  # verified on hardware (v0.2.22-v0.2.24): CCI master 1, 8-bit 0x20


def plain_writes(slot, lists):
    ops = dcc.interpret(slot, lists[slot], lists, SENSOR_ADDR)
    for op in ops:
        # Only plain sensor bursts are accepted; any DCC command (delay, nested block,
        # device/addr-size change) would need driver support and is rejected here.
        if op['op'] != 'write' or op['dev'] != SENSOR_ADDR or op['addr_bits'] != 16:
            raise SystemExit(f'slot {slot:#x}: unsupported op {op}')
        if not 1 <= len(op['data']) <= 8:
            raise SystemExit(f'slot {slot:#x}: bad burst length {op}')
        if op['reg'] in (0x0100, 0x0103, 0x0107):
            # mode_select / software_reset / CCI address change are driven explicitly
            # by the stream test, never implicitly from a table.
            raise SystemExit(f'slot {slot:#x}: table touches control register {op["reg"]:#06x}')
    return ops


def emit(name, ops):
    lines = [f'static const LUMIA_DCC_WRITE {name}[] = {{']
    for op in ops:
        data = ', '.join(f'0x{b:02X}' for b in op['data'])
        lines.append(f"    {{ 0x{op['reg']:04X}, {len(op['data'])}, {{ {data} }} }},")
    lines.append('};')
    return '\n'.join(lines)


# v0.5.4b: every DCC mode block the W10M mode builder can publish. Block 18 (RAW14, 0x0E0E) is
# left out: FUN_00406b20 skips it for its data format, so it never reaches the mode table [V].
BLOCK_FIRST, BLOCK_LAST = 1, 17


def emit_blocks(container, lists):
    """Emit DCC mode blocks 1-17 as burst lists plus a summary per block.

    modes.c derives the W10M descriptor itself by scanning each block's bursts, as FUN_00411f7c
    scans the mode register list. The summary fields are decoded here independently, so the PC
    parity test and the verifier can cross-check the two derivations."""
    # W10M CDCC index = position of the block among the mode blocks (tag 0xFF00 + n), in file order.
    cdcc = {}
    for block in container['blocks']:
        slot, _ = dcc.slot_for(block['tag'])
        if slot is not None and slot >= 0x1C:
            cdcc[slot] = len(cdcc)
    parts, rows = [], []
    for number in range(BLOCK_FIRST, BLOCK_LAST + 1):
        slot = 0x1C + number - 1
        if slot not in lists:
            raise SystemExit(f'DCC mode block {number} missing')
        ops = plain_writes(slot, lists)
        r = dict(lists[slot])   # last write wins, as in the register-list scan
        w16 = lambda a: (r.get(a, 0) << 8) | r.get(a + 1, 0)
        if (r.get(0x0822, 0), r.get(0x0823, 0)) != (0, 0):
            raise SystemExit(f'block {number}: link bit rate has a fractional part')
        for reg in (0x0112, 0x0342, 0x0344, 0x0346, 0x0348, 0x034A, 0x034C, 0x034E, 0x0820):
            if reg not in r or reg + 1 not in r:
                raise SystemExit(f'block {number}: register {reg:#06x} missing')
        name = f'g_LumiaDccBlock{number:02d}'
        parts.append(emit(name, ops))
        binning = r.get(0x0901, 0x11) if r.get(0x0900, 0) == 1 else 0x11
        fields = [
            number, cdcc[slot], f'(USHORT)ARRAYSIZE({name})', name, sum(len(o['data']) for o in ops),
            f'0x{w16(0x0112):04X}', w16(0x0344), w16(0x0346), w16(0x0348), w16(0x034A),
            w16(0x034C), w16(0x034E), w16(0x0342), w16(0x0820),
            w16(0x0304), w16(0x0306), w16(0x0302), w16(0x0300),
            w16(0x030A), w16(0x0308), w16(0x030C), w16(0x030E),
            f'0x{binning:02X}', r.get(0x0383, 1), r.get(0x0387, 1), r.get(0x0114, 0xFF),
        ]
        fmt = {0x0A0A: 'RAW10', 0x0808: 'RAW8', 0x0A08: 'DPCM 10-8'}.get(w16(0x0112), f'{w16(0x0112):#06x}')
        rows.append('    { ' + ', '.join(str(f) for f in fields) + ' },'
                    f' /* {w16(0x0348) - w16(0x0344) + 1}x{w16(0x034A) - w16(0x0346) + 1}'
                    f' -> {w16(0x034C)}x{w16(0x034E)} {fmt} */')
    return '\n'.join([
        '/* v0.5.4b: DCC mode blocks 1-17 (block 18, RAW14, is skipped by W10M for its format). */',
        *(p + '\n' for p in parts),
        'typedef struct _LUMIA_DCC_BLOCK {',
        '    UCHAR DccMode;            /* 1-based DCC mode number (slot 0x1B + n) */',
        '    UCHAR CdccIndex;          /* W10M CDCC index: position among the mode blocks */',
        '    USHORT WriteCount;',
        '    const LUMIA_DCC_WRITE *Writes;',
        '    USHORT ByteCount;',
        '    /* Generator summary, for cross-checks only; modes.c scans Writes itself. */',
        '    USHORT CsiFormat;         /* 0x0112 */',
        '    USHORT XStart, YStart, XEnd, YEnd;   /* 0x0344/0x0346/0x0348/0x034A */',
        '    USHORT OutWidth, OutHeight;          /* 0x034C/0x034E */',
        '    USHORT LineLength;        /* 0x0342 */',
        '    USHORT LinkMbps;          /* 0x0820 (U16.16 Mbps; fraction 0x0822 checked zero) */',
        '    USHORT PrePllDiv, PllMult, VtSysDiv, VtPixDiv;   /* 0x0304/0x0306/0x0302/0x0300 */',
        '    USHORT OpSysDiv, OpPixDiv, OpPreDiv, OpPllMult;  /* 0x030A/0x0308/0x030C/0x030E */',
        '    UCHAR Binning;            /* 0x0901 if 0x0900 = 1, else 0x11 */',
        '    UCHAR XOddInc, YOddInc;   /* 0x0383/0x0387 (1 if absent) */',
        '    UCHAR LaneModeReg;        /* 0x0114 (0xFF if absent) */',
        '} LUMIA_DCC_BLOCK;',
        '',
        'static const LUMIA_DCC_BLOCK g_LumiaDccBlocks[] = {',
        *rows,
        '};',
        '',
        f'#define LUMIA_DCC_BLOCK_FIRST {BLOCK_FIRST}u',
        f'#define LUMIA_DCC_BLOCK_LAST {BLOCK_LAST}u',
        '#define LUMIA_DCC_BLOCK_COUNT ((ULONG)ARRAYSIZE(g_LumiaDccBlocks))',
    ])


def main(dcc_path, out_path, mode_number):
    raw = Path(dcc_path).read_bytes()
    container = dcc.parse_container(raw)
    lists, summaries = {}, {}
    for block in container['blocks']:
        slot, _ = dcc.slot_for(block['tag'])
        if slot is None or slot in dcc.BINARY_SLOTS:
            continue
        entries, terminated = dcc.register_list(block['raw'])
        if not terminated:
            raise SystemExit(f"tag {block['tag']:#06x}: register list not terminated")
        lists[slot] = entries
        if slot >= 0x1C:
            summaries[slot] = dcc.mode_summary(entries)
    mode_slot = 0x1C + mode_number - 1
    if 0 not in lists or mode_slot not in lists:
        raise SystemExit('IDLE or requested mode block missing')
    idle = plain_writes(0, lists)
    mode = plain_writes(mode_slot, lists)
    s = summaries[mode_slot]
    # v0.4.1: AVStream mode-list descriptors (cmd 0x1C), derived from the DCC mode
    # blocks. Only RAW10 (0x0A0A) modes are published (max 7 entries per the AVStream
    # consumer layout, reverse-engineering/reports/AVS_MODE_LIST_LAYOUT.md).
    # Pixel rate = EXTCLK / pre_pll_div * pll_mult / (vt_sys_div * vt_pix_div) * 4.
    # The x4 (four pixel pipes) factor is [H], cross-checked on hardware: mode 4 predicts
    # 18.6 fps at the frame length read back (4106 lines), measured ~18-20 fps.
    idle_regs = dict(lists[0])
    extclk_mhz = ((idle_regs[0x0136] << 8) | idle_regs[0x0137]) / 256.0
    frame_lines = 4106   # 0x0340 read back after mode 4 on hardware (v0.3.0); [H] same default for all
    avs_modes = []
    for slot in sorted(summaries):
        sm = summaries[slot]
        if sm['csi_data_format'] != 0x0A0A or len(avs_modes) == 7:
            continue
        r = dict(lists[slot])
        w16 = lambda a: (r[a] << 8) | r[a + 1]
        vt_mhz = extclk_mhz / w16(0x0304) * w16(0x0306) / (w16(0x0302) * w16(0x0300))
        pix_rate_khz = int(round(vt_mhz * 4 * 1000))
        fps = pix_rate_khz * 1000.0 / (sm['line_length_pck'] * frame_lines)
        fps_bits = struct.unpack('<I', struct.pack('<f', fps))[0]
        avs_modes.append((slot - 0x1B, sm['output_width'], sm['output_height'], frame_lines,
                          sm['line_length_pck'], pix_rate_khz, fps_bits, fps))
    # v0.4.17: per-channel CSI table (sensor cmd 0x11) pixel data rate for the streamed mode,
    # W10M ConfigResolution formula nPIDataRatePPS = (DDR / bpp) * lanes * 2 = link_bit_rate / bpp
    # (reverse-engineering/reports/VFE_PIX_FREQUENCY_SENSOR_CHANNELS.md). requested_link_bit_rate
    # (0x0820) is U16.16 Mbps over all lanes; the fraction must be zero. Cross-checked against the
    # PLL-derived pixel rate of the same mode, and bounded by the top VFE0 clock P-state (600 MHz,
    # DSDT) that the ISP's PIX-frequency check is expected to enforce [H].
    mr = dict(lists[mode_slot])
    if (mr.get(0x0822, 0), mr.get(0x0823, 0)) != (0, 0):
        raise SystemExit('mode link bit rate has a fractional part')
    fmt = s['csi_data_format']
    bpp = fmt & 0xFF
    if fmt >> 8 != bpp or bpp not in (8, 10, 12):
        raise SystemExit(f'mode CSI format {fmt:#06x} is compressed or unsupported')
    link_mbps = s['link_bit_rate_mbps']
    if not link_mbps or (link_mbps * 1000000) % bpp:
        raise SystemExit(f'mode link bit rate {link_mbps} Mbps unusable')
    pix_rate_pps = link_mbps * 1000000 // bpp
    mw16 = lambda a: (mr[a] << 8) | mr[a + 1]
    pll_pps = extclk_mhz / mw16(0x0304) * mw16(0x0306) / (mw16(0x0302) * mw16(0x0300)) * 4 * 1e6
    if abs(pix_rate_pps - pll_pps) > pix_rate_pps / 100:
        raise SystemExit(f'link pixel rate {pix_rate_pps} disagrees with PLL rate {pll_pps:.0f}')
    if pix_rate_pps > 600000000:
        raise SystemExit(f'pixel rate {pix_rate_pps} above the VFE0 600 MHz P-state')
    # v0.4.19: sensor cmd 0x16 +0x2C/+0x30 crop and +0x3C/+0x40 scale, as the W10M mode record
    # (FUN_00411f7c: crop = addr_end - addr_start + 1 from the mode list; ConfigResolution: float
    # crop / output) - reverse-engineering/reports/VFE_OUTPUT_SIZE_CLAMP.md section 3.
    crop_w = mw16(0x0348) - mw16(0x0344) + 1
    crop_h = mw16(0x034A) - mw16(0x0346) + 1
    if not (s['output_width'] <= crop_w and s['output_height'] <= crop_h):
        raise SystemExit(f'crop {crop_w}x{crop_h} smaller than the output')
    scale_x_bits = struct.unpack('<I', struct.pack('<f', crop_w / s['output_width']))[0]
    scale_y_bits = struct.unpack('<I', struct.pack('<f', crop_h / s['output_height']))[0]
    # v0.4.19: sensor cmd 0x15 +0x00/+0x04 frame interval of the stream as actually configured
    # (0x0340 not programmed: read-back frame length x line length / PLL pixel rate).
    frame_interval_us = int(round(frame_lines * s['line_length_pck'] / pll_pps * 1e6))
    if not 1000 <= frame_interval_us <= 1000000:
        raise SystemExit(f'frame interval {frame_interval_us} us implausible')
    avs_lines = ['static const LUMIA_AVS_MODE_DESC g_LumiaAvsModes[] = {']
    for m in avs_modes:
        avs_lines.append(f"    {{ {m[0]}, {m[1]}, {m[2]}, {m[3]}, {m[4]}, {m[5]}, 0x{m[6]:08X} }}, /* {m[7]:.2f} fps */")
    avs_lines.append('};')
    avs_text = chr(10).join(avs_lines)
    blocks_text = emit_blocks(container, lists)
    digest = hashlib.sha256(raw).hexdigest().upper()
    header = f"""/* GENERATED by drivers/camera/tools/gen_dcc_tables.py -- DO NOT EDIT, DO NOT DISTRIBUTE.
 * Source: {Path(dcc_path).name} (CDCC name {container['name']}, format {container['format']:#x})
 * Source SHA-256: {digest}
 * Slot 0 (IDLE) and slot {mode_slot:#x} (mode {mode_number}) expanded with the original
 * cam_drv_SMIApp_apply_register_settings rules (bursts of <= 8 consecutive registers),
 * plus DCC mode blocks 1-17 for the v0.5.4b mode table (g_LumiaDccBlocks).
 */
#pragma once

#define LUMIA_DCC_SOURCE_NAME "{container['name']}"
#define LUMIA_DCC_MODE_NUMBER {mode_number}u
#define LUMIA_DCC_MODE_WIDTH {s['output_width']}u
#define LUMIA_DCC_MODE_HEIGHT {s['output_height']}u
#define LUMIA_DCC_MODE_CSI_FORMAT 0x{s['csi_data_format']:04X}u
#define LUMIA_DCC_MODE_LANES {s['csi_lanes']}u
#define LUMIA_DCC_MODE_BITS_PER_PIXEL {bpp}u
#define LUMIA_DCC_MODE_LINK_MBPS {link_mbps}u
#define LUMIA_DCC_MODE_PIX_RATE_PPS {pix_rate_pps}u   /* link / bpp; PLL cross-check {pll_pps:.0f} */
#define LUMIA_DCC_MODE_LINE_LENGTH_PCK {s['line_length_pck']}u   /* 0x0342 of the mode list */
#define LUMIA_DCC_MODE_FRAME_LENGTH_LINES {frame_lines}u   /* 0x0340 read back on hardware (v0.3.0); not in the DCC */
#define LUMIA_DCC_MODE_CROP_WIDTH {crop_w}u    /* 0x0348 - 0x0344 + 1 */
#define LUMIA_DCC_MODE_CROP_HEIGHT {crop_h}u   /* 0x034A - 0x0346 + 1 */
#define LUMIA_DCC_MODE_SCALE_X_BITS 0x{scale_x_bits:08X}u   /* float crop/output {crop_w / s['output_width']:.4f} */
#define LUMIA_DCC_MODE_SCALE_Y_BITS 0x{scale_y_bits:08X}u   /* float crop/output {crop_h / s['output_height']:.4f} */
#define LUMIA_DCC_MODE_FRAME_INTERVAL_US {frame_interval_us}u   /* frame lines x line length / PLL rate */
#define LUMIA_DCC_MODE_VT_PIX_RATE_HZ {int(round(pll_pps))}u   /* PLL-derived pixel rate (x4 pipes [H], matches measured fps) */

typedef struct _LUMIA_DCC_WRITE {{
    USHORT Register;
    UCHAR Length;
    UCHAR Data[8];
}} LUMIA_DCC_WRITE;

{emit('g_LumiaDccIdle', idle)}

{emit('g_LumiaDccMode', mode)}

#define LUMIA_DCC_IDLE_COUNT (sizeof(g_LumiaDccIdle) / sizeof(g_LumiaDccIdle[0]))
#define LUMIA_DCC_MODE_COUNT (sizeof(g_LumiaDccMode) / sizeof(g_LumiaDccMode[0]))
#define LUMIA_DCC_IDLE_BYTES {sum(len(o['data']) for o in idle)}u
#define LUMIA_DCC_MODE_BYTES {sum(len(o['data']) for o in mode)}u

typedef struct _LUMIA_AVS_MODE_DESC {{
    ULONG DccModeNumber;   /* 1-based DCC mode (slot 0x1B + n) */
    ULONG Width;
    ULONG Height;
    ULONG FrameLines;
    ULONG LineLength;
    ULONG PixelRateKhz;
    ULONG FpsFloatBits;    /* IEEE-754 single, precomputed (no FP in the driver) */
}} LUMIA_AVS_MODE_DESC;

{avs_text}

#define LUMIA_AVS_MODE_COUNT (sizeof(g_LumiaAvsModes) / sizeof(g_LumiaAvsModes[0]))

{blocks_text}
"""
    out = Path(out_path)
    out.parent.mkdir(parents=True, exist_ok=True)
    out.write_text(header, encoding='ascii')
    print(f'generated {out}: idle {len(idle)} bursts, mode {mode_number} '
          f"{s['output_width']}x{s['output_height']} {len(mode)} bursts")


if __name__ == '__main__':
    if len(sys.argv) != 4:
        raise SystemExit(__doc__)
    main(sys.argv[1], sys.argv[2], int(sys.argv[3]))
