"""Rebuild the W10M sensor-mode table from a CDCC (.dcc) file, the way qccamrearsensor_primarySMIApp8994.arm.sys does.

Sources ([V] = verified in the shipped ARM32 binary, sha256 14230b5b...6a99):
  FUN_00411f7c  cam_drv_SMIApp_compute_output_modes   -> 0xA4-byte mode descriptor per CDCC mode
  FUN_004128cc  cam_drv_SMIApp_calculate_frame_rate_parameters -> max frame rate x100 (desc+0x94)
  FUN_0040f93c  read_static_information (clock caps)  -> frame/line-length limits from SMIA++ 0x1140.. / 0x1700..
  FUN_00406b20  SMIApp_InitializeSensorMode           -> wrapper SupportedOperationalModes (ctx mode +0x94)
  FUN_00406a58  wrapper ordering (aspect, then pixel count, ascending)
  FUN_0040b9a8  cam_drv_SMIApp_get_details            -> supported output formats (bit 4 = RAW10->8 DPCM)

Sensor limit registers (0x1140..0x114A, binned 0x1700..0x1708) are read from the sensor at runtime by W10M.
They are NOT in the DCC, so this script takes them as arguments. Without them it falls back to each mode's own
0x0340 frame_length_lines from the DCC, which is labelled [H] in the output.

Usage:  python -I dcc_mode_descriptors.py <file.dcc> [--min-fll N --min-fblank N --dpcm 0|1 ...]
Output contains values derived from proprietary DCC data: keep it inside this workspace.
"""
import argparse
import struct
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parent))
from dcc_blocks import blocks  # noqa: E402

# W10M register slots the mode builder captures (FUN_00411f7c, DAT_0083a438 list) [V]
CAPTURED = {
    0x0300, 0x0301, 0x0302, 0x0303, 0x0304, 0x0305, 0x0306, 0x0307, 0x0308, 0x0309, 0x030A, 0x030B,
    0x030C, 0x030D, 0x030E, 0x030F, 0x0342, 0x0343, 0x0404, 0x0405, 0x0900, 0x0901, 0x0383, 0x0387,
    0x0344, 0x0345, 0x0346, 0x0347, 0x0348, 0x0349, 0x034A, 0x034B, 0x034C, 0x034D, 0x034E, 0x034F,
    0x0112, 0x0113, 0x0136, 0x0137, 0x0114, 0x3123,
}
DEFAULTS = {0x0405: 0x10, 0x0901: 0x11, 0x0383: 1, 0x0387: 1}  # FUN_00411f7c initial values [V]
FMT = {0x0A0A: (0, "RAW10"), 0x0808: (1, "RAW8"), 0x0A08: (2, "RAW10->8 DPCM")}
FMT_CODE = {0: (2, 10), 1: (1, 8), 2: (7, 8), 3: (4, 6)}  # FUN_00406b20: format -> (code, bpp) [V]

# Usage-restriction bits (desc+0x60) and the op-mode bits W10M derives from them [V]
OP_PREVIEW, OP_STILL, OP_VIDEO_ANY, OP_HS_STILL = 0x1, 0x2, 0x4, 0x8
OP_VIDEO, OP_HS_VIDEO, OP_HQ_VIDEO = 0x20000000, 0x40000000, 0x80000000


def triples(raw):
    out = []
    for i in range(0, len(raw) - len(raw) % 3, 3):
        reg = struct.unpack(">H", raw[i:i + 2])[0]
        if reg == 0 and raw[i + 2] == 0:
            break
        out.append((reg, raw[i + 2]))
    return out


def u16(regs, hi):
    return (regs.get(hi, 0) << 8) | regs.get(hi + 1, 0)


def build(args):
    _, bl, _ = blocks(args.dcc)
    modes = [(tag, b) for tag, _, _, b in bl if tag > 0xFEFF and tag <= 0xFFFF and (tag & 0xFF00) == 0xFF00]
    rows = []
    for cdcc, (tag, raw) in enumerate(modes):
        allregs = dict(triples(raw))
        regs = dict(DEFAULTS)
        regs.update({r: v for r, v in allregs.items() if r in CAPTURED})
        d = {"cdcc": cdcc, "dcc_mode": (tag & 0xFF) + 1}
        x0, y0, x1, y1 = u16(regs, 0x0344), u16(regs, 0x0346), u16(regs, 0x0348), u16(regs, 0x034A)
        d["woi"] = (x1 - x0 + 1, y1 - y0 + 1)
        d["out"] = (u16(regs, 0x034C), u16(regs, 0x034E))
        fmt_reg = u16(regs, 0x0112)
        d["fmt_reg"] = fmt_reg
        d["fmt"], d["fmt_name"] = FMT.get(fmt_reg, (0xFF, f"unsupported 0x{fmt_reg:04X}"))
        ext = u16(regs, 0x0136)
        d["extclk_x100"] = (ext * 100) >> 8 if ext else args.extclk_x100
        d["lane_mode"] = regs.get(0x0114, args.lane_mode)
        pre, mult = u16(regs, 0x0304), u16(regs, 0x0306)
        vt_pix, vt_sys = u16(regs, 0x0300), u16(regs, 0x0302)
        op_pix, op_sys = u16(regs, 0x0308), u16(regs, 0x030A)
        op_pre, op_mult = u16(regs, 0x030C), u16(regs, 0x030E)
        # vt: pll_mult * extclk(x100) * 10 / (pre * vt_sys * vt_pix)  (DAT_0083b380 = default extclk x100) [V]
        d["vt_khz"] = (mult * args.extclk_x100 * 10) // (pre * vt_sys * vt_pix)
        omult = op_mult if op_mult else mult
        opre = op_pre if op_pre else pre
        d["op_khz"] = (omult * args.extclk_x100 * 10) // (op_sys * op_pix * opre)
        if args.lane_clock_tree:  # 0x1138 == 1 -> multiply by VT/OP lane counts (DAT_0083b3ac+0xa8/+0xc8) [V]
            d["vt_khz"] *= args.vt_lanes
            d["op_khz"] *= args.op_lanes
        d["pll"] = dict(pre=pre, mult=mult, vt_sys=vt_sys, vt_pix=vt_pix, op_sys=op_sys, op_pix=op_pix,
                        op_pre=op_pre, op_mult=op_mult)
        d["line_length"] = u16(regs, 0x0342)
        d["scale_m"] = u16(regs, 0x0404)
        d["binning"] = regs.get(0x0901, 0x11) if regs.get(0x0900, 0) == 1 else 0x11
        d["subsample"] = ((regs.get(0x0387, 1) + 1) // 2) | (((regs.get(0x0383, 1) + 1) // 2) << 4)
        d["stats_3123"] = allregs.get(0x3123)
        d["dcc_fll"] = u16(allregs, 0x0340)
        binned = d["binning"] != 0x11
        # Frame timing limits: full-res set unless binning_type != 0x11 (FUN_00411f7c) [V]
        if binned and args.bin_min_fll is not None:
            min_fll, min_fblank, src = args.bin_min_fll, args.bin_min_fblank, "sensor (binned 0x1700..)"
        elif not binned and args.min_fll is not None:
            min_fll, min_fblank, src = args.min_fll, args.min_fblank, "sensor (0x1140..)"
        else:
            min_fll, min_fblank, src = None, None, None
        ysub = (d["subsample"] & 0xF) * (d["binning"] & 0xF)
        active = d["woi"][1] // ysub
        if min_fll is not None:
            fll = max(active + min_fblank, min_fll)
        elif d["dcc_fll"]:
            fll, src = d["dcc_fll"], "DCC 0x0340"
        else:
            # The DCC has no 0x0340 and the sensor limits (0x1140/0x114A, binned 0x1700..) are unknown:
            # estimate with active lines + --est-fblank. With 0 this is an fps UPPER BOUND [H]
            fll, src = active + args.est_fblank, f"est active+{args.est_fblank} [H]"
        d["fll"], d["fll_src"] = fll, src
        # fps x100 = (vt_khz*1000 / fll) * 100 / line_length  (FUN_004128cc, integer math) [V]
        d["fps100"] = ((d["vt_khz"] * 1000) // fll * 100) // d["line_length"] if fll else 0
        # usage restriction bitmask (desc+0x60) [V]
        usage = 0x200 if d["fps100"] < 1200 else 0
        if d["subsample"] != 0x11 or d["binning"] != 0x11:
            usage |= 0x9C
        d["usage"] = usage
        rows.append(d)
    return rows


def wrapper(rows, args):
    """SMIApp_InitializeSensorMode (FUN_00406b20) per CDCC index [V]."""
    pub = []
    for d in rows:
        d["skip"] = None
        if d["fmt"] not in FMT_CODE:
            d["skip"] = "unsupported data format"
            continue
        if args.raw10_only and d["fmt"] != 0:
            # NOT W10M: v0.5.4b interim set, as if the DCC had no DPCM blocks (our CSI path is RAW10-only so far)
            d["skip"] = "excluded (interim RAW10-only set)"
            continue
        code, bpp = FMT_CODE[d["fmt"]]
        lane_mbps = (bpp * d["op_khz"]) // (d["lane_mode"] + 1) // 1000
        d["lane_mbps"] = lane_mbps
        if d["lane_mode"] != args.lane_mode:
            d["skip"] = f"lane mode {d['lane_mode']} != {args.lane_mode}"
        elif d["extclk_x100"] != args.expected_extclk_x100:
            d["skip"] = f"extclk {d['extclk_x100']} != {args.expected_extclk_x100}"
        elif lane_mbps > args.max_lane_mbps:
            d["skip"] = f"lane rate {lane_mbps} > {args.max_lane_mbps} Mbps"
        if d["skip"]:
            continue
        pix = d["op_khz"]
        if args.derate:  # SoC id != 0x10/0x17 class -> derated by (W+32)/op_line_length [V]
            # op line length = line_length*(op/100)/(vt/100) (FUN_004128cc, param_1[0x41]) [V]
            op_ll = (d["line_length"] * (d["op_khz"] // 100)) // (d["vt_khz"] // 100)
            pix = int((d["out"][0] + 0x20) / op_ll * d["op_khz"])
        d["pix_derated"] = pix
        nu = ~d["usage"] & 0xFFFFFFFF
        ops = 0
        if code == 2:
            if (nu & (4 | 8 | 0x10)) and pix < 0x7C061:
                ops |= OP_STILL
            if (nu & 0x200) and pix < 0x71869:
                ops |= OP_HS_STILL
        if code == 7 or not args.dpcm:
            if (nu & 0x200) and pix < 0x71869:
                ops |= OP_HS_STILL
            if (nu & 1) and pix < 0x71869:
                ops |= OP_PREVIEW
            if ((nu & 0x20) or (nu & 0x40)) and pix < 0x71869:
                ops |= OP_VIDEO | OP_VIDEO_ANY
            if (nu & 0x100) and pix < 0x71869:
                ops |= OP_HS_VIDEO | OP_VIDEO_ANY
            if (nu & 0x80) and pix <= args.hq_limit_mhz * 1000:
                ops |= OP_HQ_VIDEO | OP_VIDEO_ANY
        d["ops"] = ops
        d["min_interval_us"] = 100000000 // d["fps100"] if d["fps100"] else 0
        if ops:
            pub.append(d)
    # FUN_00406a58: insertion sort on WOI aspect (x100, |diff| < 7 = same) then WOI pixel count.
    # A new entry stops behind an entry with a larger aspect, or the same aspect and >= pixels, so the list is
    # DESCENDING: widest aspect first, largest mode first within an aspect [V]
    for i, d in enumerate(pub):
        d["wrapper"] = i
        d["aspect"] = d["woi"][0] * 100 // d["woi"][1]
        d["out_aspect"] = d["out"][0] * 100 // d["out"][1]  # ctx mode +0x8dc, used by FindSensorMode [V]
    order = []
    for d in pub:
        k = len(order)
        px = d["woi"][0] * d["woi"][1]
        while k > 0:
            p = order[k - 1]
            if abs(d["aspect"] - p["aspect"]) < 7:
                if px <= p["woi"][0] * p["woi"][1]:
                    break
            elif d["aspect"] < p["aspect"]:
                break
            k -= 1
        order.insert(k, d)
    return pub, order


USAGE = {1: OP_PREVIEW, 2: OP_STILL}


def find_sensor_mode(order, w, h, op_mode, interval_us, min_w=0, min_h=0, hq_supported=False):
    """FindSensorMode (FUN_004049a4) with zoom 0.0 (cmd 0x3D passes s0 = 0.0f, literal at 0x402628) [V]."""
    note = ""
    if op_mode == 4:
        if (w, h) == (800, 448):
            w, h = 1280, 720
        aspect = w * 100 // h
        if interval_us < 0x7A12:
            mask, note = OP_HS_VIDEO, "HS video (< 32 fps)"
        elif interval_us >= 0x963D and h > 720:
            mask, note = OP_HQ_VIDEO, "HQ video (<= 26 fps, > 720 lines)"
        elif hq_supported and aspect > 169 and h > 720:
            mask, note = OP_HQ_VIDEO, "HQ video (> 26 fps 16:9 > 720 lines)"
        else:
            mask, note = OP_VIDEO, "video"
    else:
        mask = USAGE[op_mode]
    aspect = w * 100 // h
    # Only plain video (0x20000000) and preview (1) set local_90 = 0xFFFFFFFF ("lower pixel rate preferred").
    # HS video, HQ video and still jump to the loop with local_90 = 0 and take the first covering mode [V]
    pixel_rate_criterion = mask in (OP_VIDEO, OP_PREVIEW)
    best, best_pix = None, None
    up, up_factor, up_pix = None, 1e9, None
    for d in order:
        if abs(aspect - d["out_aspect"]) >= 8:
            continue
        if not (d["min_interval_us"] <= interval_us or mask == OP_STILL):
            continue
        if not (d["ops"] & mask):
            continue
        ow, oh = d["out"]
        if ow >= w and oh >= h:
            if best is None:
                best, best_pix = d, d["op_khz"]
                if not pixel_rate_criterion:
                    break
            elif d["op_khz"] < best_pix:
                best, best_pix = d, d["op_khz"]
        elif ow >= min_w and oh >= min_h:
            f = max(w / ow, h / oh)
            if f < up_factor or (f == up_factor and up_pix is not None and d["op_khz"] < up_pix):
                up, up_factor, up_pix = d, f, d["op_khz"]
    if best:
        return best, note
    if up:
        return up, note + f" upscaled x{up_factor:.3f}"
    return None, note + " not found"


def opname(ops):
    n = []
    for bit, s in ((OP_PREVIEW, "VF"), (OP_STILL, "STILL"), (OP_HS_STILL, "HS_STILL"), (OP_VIDEO, "VIDEO"),
                   (OP_HS_VIDEO, "HS_VIDEO"), (OP_HQ_VIDEO, "HQ_VIDEO")):
        if ops & bit:
            n.append(s)
    return "|".join(n) or "-"


def main():
    ap = argparse.ArgumentParser()
    ap.add_argument("dcc")
    ap.add_argument("--extclk-x100", type=int, default=960, help="DAT_0083b380 (default extclk x100)")
    ap.add_argument("--expected-extclk-x100", type=int, default=960, help="DAT_00460d80 (init 0x3C0) [V]")
    ap.add_argument("--lane-mode", type=int, default=3, help="DAT_004524f4 (init 3) [V]")
    ap.add_argument("--max-lane-mbps", type=int, default=1300, help="DAT_00460d84 (init 0x514) [V]")
    ap.add_argument("--hq-limit-mhz", type=int, default=320, help="DAT_00449ca4 (0x140) [V]")
    ap.add_argument("--dpcm", type=int, default=1, help="camera details formats bit 4 (sensor 0x00C0.. caps)")
    ap.add_argument("--derate", type=int, default=1, help="MSM8994 SoC -> FUN_0041fb14 class 0x15 -> derate")
    ap.add_argument("--lane-clock-tree", type=int, default=1,
                    help="sensor 0x1138 = 1 [HW] (v0.5.4a Detection LaneClockTree, 2026-12-02)")
    ap.add_argument("--vt-lanes", type=int, default=4,
                    help="sensor 0x1139 = 4 [HW] (v0.5.4a Detection VtLanes; matches v0.5.3 53.7 ms/frame)")
    ap.add_argument("--op-lanes", type=int, default=4, help="lane_mode + 1 (FUN_0041658c) [V]")
    ap.add_argument("--raw10-only", type=int, default=0,
                    help="interim (NOT W10M): drop non-RAW10 DCC modes; use with --dpcm 0")
    ap.add_argument("--est-fblank", type=int, default=0,
                    help="frame blanking lines used only when no sensor limits are given (0 = fps upper bound)")
    # [HW] v0.5.4a Detection 2026-12-02: 0x1140 = 234, 0x114A = 86, 0x1700 = 234. W10M FUN_0040f93c copies the
    # full-res min frame blank (0x114A) into the binned set; 0x1708 is the binned min LINE blank [V]
    ap.add_argument("--min-fll", type=int, default=234, help="sensor 0x1140 [HW]")
    ap.add_argument("--min-fblank", type=int, default=86, help="sensor 0x114A [HW]")
    ap.add_argument("--bin-min-fll", type=int, default=234, help="sensor 0x1700 [HW]")
    ap.add_argument("--bin-min-fblank", type=int, default=86, help="= sensor 0x114A (W10M copy) [HW]")
    args = ap.parse_args()
    rows = build(args)
    pub, order = wrapper(rows, args)
    print("| CDCC | DCC mode | WOI | Output | Format | Bin/Sub | vt/op kHz | Line len | FLL (src) | fps x100 | "
          "Lane Mbps | Usage | Derated kHz | SupportedOperationalModes | Wrapper |")
    print("|---|---|---|---|---|---|---|---|---|---|---|---|---|---|---|")
    for d in rows:
        print(f"| {d['cdcc']} | {d['dcc_mode']} | {d['woi'][0]}x{d['woi'][1]} | {d['out'][0]}x{d['out'][1]} | "
              f"{d['fmt_name']} | 0x{d['binning']:02X}/0x{d['subsample']:02X} | {d['vt_khz']}/{d['op_khz']} | "
              f"{d['line_length']} | {d['fll']} ({d['fll_src']}) | {d['fps100']} | {d.get('lane_mbps', '-')} | "
              f"0x{d['usage']:03X} | {d.get('pix_derated', '-')} | "
              f"{('skipped: ' + d['skip']) if d['skip'] else ('0x%08X %s' % (d['ops'], opname(d['ops'])))} | "
              f"{d.get('wrapper', '-')} |")
    print()
    print("FindSensorMode search order (ctx+0x2b3b8):", ", ".join(
        f"w{d['wrapper']}(DCC {d['dcc_mode']} {d['woi'][0]}x{d['woi'][1]} a{d['aspect']})" for d in order))
    print("PLL per mode:")
    for d in rows:
        print(f"  DCC {d['dcc_mode']:2}: {d['pll']} 3123={d['stats_3123']} dcc_fll={d['dcc_fll']} scale_m={d['scale_m']}")
    hq = any((d["ops"] & OP_HQ_VIDEO) and d["fps100"] >= 3000 for d in pub)
    print(f"\nbHqVideoSupported (ctx+0x2e738) = {hq}")
    print("\nFindSensorMode for typical requests (cmd 0x3D, zoom 0):")
    reqs = [
        ("preview 800x600 @30 (seen from ARM64 AVS)", 800, 600, 1, 33333),
        ("preview 1920x1080 @30", 1920, 1080, 1, 33333),
        ("preview 1440x1080 @30", 1440, 1080, 1, 33333),
        ("still 5344x3008 (16:9 max)", 5344, 3008, 2, 33333),
        ("still 4992x3744 (4:3 max)", 4992, 3744, 2, 33333),
        ("still 4160x3120 (4:3 13 MP)", 4160, 3120, 2, 33333),
        ("still 1920x1080", 1920, 1080, 2, 33333),
        ("video 1280x720 @30", 1280, 720, 4, 33333),
        ("video 1920x1080 @30", 1920, 1080, 4, 33333),
        ("video 1920x1080 @60", 1920, 1080, 4, 16666),
        ("video 3840x2160 @30", 3840, 2160, 4, 33333),
        ("video 3840x2160 @24", 3840, 2160, 4, 41666),
    ]
    for label, w, h, op, iv in reqs:
        d, note = find_sensor_mode(order, w, h, op, iv, hq_supported=hq)
        res = (f"w{d['wrapper']} = DCC mode {d['dcc_mode']} {d['out'][0]}x{d['out'][1]} {d['fmt_name']} "
               f"{d['fps100'] / 100:.2f} fps max") if d else "-"
        print(f"  {label:44} -> {res} {note}")


if __name__ == "__main__":
    main()
