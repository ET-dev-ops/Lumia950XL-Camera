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


def f32(x):
    """Round a Python float to IEEE single (round to nearest even), as the W10M ARM32 VFP code computes.
    One f64 +,-,*,/ of two f32 values followed by this rounding is the correctly rounded f32 result
    (53 >= 2*24 + 2), so f32(a / b) and f32(a * b) are exact f32 operations for f32 inputs."""
    return struct.unpack("<f", struct.pack("<f", x))[0]


def s32(v):
    """A u32 request field read as the signed int the W10M compares (cmp/blt) and vcvt.f32.s32 use."""
    v &= 0xFFFFFFFF
    return v - (1 << 32) if v & 0x80000000 else v


def u32_of_f32(x):
    """vcvt.u32.f32: round toward zero, saturating at 0 and 0xFFFFFFFF."""
    if x != x or x <= 0.0:
        return 0
    return min(int(x), 0xFFFFFFFF)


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
            d["op_ll"] = op_ll
            # float32 as in the binary (0x406e26..0x406e44): vcvt.f32.s32 (W+32), vcvt.f32.s32 op_ll,
            # vcvt.f32.u32 op_khz, vdiv.f32, vmul.f32, vcvt.u32.f32 (toward zero) [V]
            q = f32(float(f32(d["out"][0] + 0x20)) / f32(op_ll))
            pix = u32_of_f32(f32(q * f32(d["op_khz"])))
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
        # mode +0x8CC = descriptor +0x74: op line time (ns) from the build-time FUN_004128cc run
        # (mode line length, no pixel-rate limit) [V]; updated by every configure() (feedback FUN_00407bc8)
        if d["vt_khz"] // 100 and d["op_khz"] // 100:
            op_ll = ((d["line_length"] * (d["op_khz"] // 100)) // (d["vt_khz"] // 100)) & 0xFFFF
            d["line_ns"] = (op_ll * 10000) // (d["op_khz"] // 100)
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
    zoom_initial(order)
    return pub, order


def _set_zoom(d, ref_w, ref_h):
    d["zoom_x"] = f32(f32(d["woi"][0]) / f32(ref_w))   # mode +0x8E0
    d["zoom_y"] = f32(f32(d["woi"][1]) / f32(ref_h))   # mode +0x8E4
    d["zoom"] = f32(1.0 / d["zoom_x"])                  # mode +0x8E8 (logged as "Zoom" x100)


def zoom_initial(order):
    """FUN_004068bc (end of FUN_00408f64, after the sort) [V]: field-of-view ratios per sorted entry.
    A group starts at an entry whose WOI aspect differs by >= 7 from the current group start; the
    group's max WOI width/height are taken over the following entries with |aspect diff| < 7.
    +0x8E0 = W / maxW, +0x8E4 = H / maxH, +0x8E8 = 1.0f / +0x8E0 (float32)."""
    group_aspect, gw, gh = 0, 1, 1
    for i, d in enumerate(order):
        a = d["aspect"]
        if abs(group_aspect - a) > 6:
            group_aspect, (gw, gh) = a, d["woi"]
            for e in order[i + 1:]:
                if abs(a - e["aspect"]) > 6:
                    break
                gw, gh = max(gw, e["woi"][0]), max(gh, e["woi"][1])
        _set_zoom(d, gw, gh)


def zoom_rebase(order, cur):
    """FUN_00404de4 [V]: ConfigResolution step 8, only while the sensor is not streaming (ctx+0x2E736 = 0).
    Rebases the ratios on the current mode (DAT_0043f034) for every entry whose WOI aspect is within
    |diff| < 8 of the current mode's; the current mode itself gets exactly 1.0."""
    cw, ch = cur["woi"]
    a = cw * 100 // ch
    for e in order:
        if abs(a - e["aspect"]) < 8:
            _set_zoom(e, cw, ch)
    cur["zoom_x"] = cur["zoom_y"] = cur["zoom"] = 1.0


F32_1E9 = f32(1e9)


def find_sensor_mode(order, w, h, op_mode, interval_us, min_w=0, min_h=0, hq_supported=False,
                     zoom=0.0, flags=0, ctx74=0, keep_streaming=False, info=None):
    """FindSensorMode (FUN_004049a4), instruction for instruction (asm 0x4049a4..0x404d72) [V].

    Inputs as ConfigResolution (FUN_00403a10) passes them: r0 op mode (+0x08), r1/r2 W/H (+0x00/+0x04),
    r3 min W (+0x28), stack min H (+0x2C), interval (+0x1C), flags = ctx+0x2E500, s0 zoom (cmd 0x3D: 0.0f,
    literal at 0x402628; cmd 0x5B: the request's zoom). ctx74 = ctx+0x74, keep_streaming = ctx+0x2B778,
    hq_supported = ctx+0x2E738.
    Returns (mode or None, note, upscale factor x1000 as logged, or None); `info` (a dict) receives
    the searched mask, the interval used and whether the pixel-rate criterion applied."""
    note = []
    z = f32(zoom)
    aspect = ((w * 100) & 0xFFFFFFFF) // h   # uVar5, from the ORIGINAL request size [V]
    rw, rh = s32(w), s32(h)                  # local_8 / local_4
    mask = op_mode                     # uVar4
    rate = False                       # local_90 = 0xFFFFFFFF ("lower pixel rate preferred")
    if keep_streaming:
        mask = OP_HS_STILL
        note.append("keep streaming: HS still")
        if interval_us < 0x1046A:
            interval_us = 0x1046A      # "faster than 15 fps HS_STILL, cap at 15fps"; then LAB_00404b1a with 8
            note.append("capped at 15 fps")
    elif op_mode == 4:
        if (w, h) == (800, 448):
            rw, rh = 1280, 720
        mask = OP_VIDEO
        hq_ok = rh > 720 and (ctx74 >= 720 or ctx74 == 0)
        if interval_us <= 0x7A11:
            mask = OP_HS_VIDEO
            note.append("HS video (faster than 32 fps)")
        elif flags & 0x10:
            rate = True
            note.append("video")
        elif interval_us < 0x963D:
            if hq_supported and aspect > 169 and hq_ok:
                mask = OP_HQ_VIDEO
                note.append("HQ video (> 26 fps, 16:9, > 720 lines)")
            else:
                rate = True
                note.append("video")
        elif hq_ok:
            mask = OP_HQ_VIDEO
            note.append("HQ video (26 fps or slower, > 720 lines)")
        else:
            rate = True
            note.append("video")
    else:
        rate = mask in (OP_VIDEO, OP_PREVIEW)
    if info is not None:
        info.update(mask=mask, interval=interval_us, rate=rate)
    min_w, min_h = s32(min_w), s32(min_h)
    l90 = 0xFFFFFFFF if rate else 0    # pixel clock of the current pick (shared by both branches)
    f20, f21, f22 = 0.0, F32_1E9, 0.0  # covering zoom, upscale factor, upscale zoom (s16, s17, s19)
    l88 = l8c = None                   # covering pick, upscale pick
    fw, fh = f32(rw), f32(rh)
    for d in order:
        if abs(s32(aspect - d["out_aspect"])) > 7:
            continue
        if not (d["min_interval_us"] <= interval_us or mask == OP_STILL):
            continue
        if not (d["ops"] & mask):
            continue
        ow, oh = d["out"]
        f = d["zoom"]
        clk = (d["op_khz"] * 1000) & 0xFFFFFFFF    # mode +0x7C = descriptor +0x70 * 1000
        if ow >= rw and oh >= rh:
            if f20 == 0.0 and (z == 0.0 or z == f):
                l88 = d
                if l90 == 0:
                    break
                l90, f20 = clk, f
            if (z >= f and f20 < f) or (f20 == f and clk < l90):
                l90, l88, f20 = clk, d, f
        elif ow >= min_w and oh >= min_h:
            fx, fy = f32(fw / ow), f32(fh / oh)
            fac = fx if fx > fy else fy     # vcmpe s2, s0; bgt keeps s2
            if fac < f21 or (fac == f21 and clk < l90):
                if f22 == 0.0 and (z == 0.0 or z == f):
                    l8c, f22, l90, f21 = d, f, clk, fac
                if z >= f and f22 < f:
                    l90, l8c, f21, f22 = clk, d, fac, f
    if l88 is not None:
        return l88, " ".join(note), None
    if l8c is not None:
        x1000 = u32_of_f32(f32(f21 * 1000.0))
        return l8c, " ".join(note + [f"upscaled x{x1000 / 1000:.3f}"]), x1000
    return None, " ".join(note + ["not found"]), None


USAGE_VF, USAGE_STILL, USAGE_VIDEO, USAGE_HQ_VIDEO, USAGE_HS_VIDEO, USAGE_HS_STILL = 0, 2, 5, 7, 8, 9
CFG_OK, CFG_BAD_MODE, CFG_BAD_OP, CFG_TRAP = 0, 1, 2, 3
CF_PIXEL_RATE, CF_LL_STRETCHED, CF_FASTEST, CF_MAX_FLL, CF_FLL_CLAMPED, CF_HFR, CF_CLIENT_BLANK = (
    0x1, 0x2, 0x4, 0x8, 0x10, 0x20, 0x40)
M32 = 0xFFFFFFFF


def _fps_request(interval_us):
    """FUN_00407544: (ushort)(short)(longlong)(100000000.0 / (double)(uint)interval) [V]."""
    q = 100000000.0 / float(interval_us & M32)
    return (int(q) & 0xFFFF) if q > 0.0 else 0


def configure(d, args, op_mode, interval_us, keep_streaming=False):
    """ConfigResolution after FindSensorMode, for one published mode d [V]:
      FUN_0040ae9c  usage mode and pixel-rate limit
      FUN_00407544  SetSensorModeOffLine real call: the frame_rate request
      FUN_0040c5b0  cam_drv_SMIApp_config: line length, wanted frame rate (the exposure clause is NOT modelled)
      FUN_004128cc  frame length, actual frame rate, op line length, line time
      FUN_00407bc8  feedback: frame interval, DDR clock (and mode +0x8CC = the new line time)
      FUN_00403a10  MIPI settle count (chip class 0x15), channel rate before the derate
    args needs: hq_limit_mhz, op_lanes and the limit sets (min_fll, max_fll, max_ll, min_fblank, bin_*,
    extra_columns, extra_rows). Returns a dict; on success d['line_ns'] is updated like W10M's feedback."""
    c = dict(status=CFG_OK, wrapper=d["wrapper"], dcc_mode=d["dcc_mode"], op_mode=op_mode, interval_us=interval_us,
             usage=0, limit=0, req_fps=0, fixed_fps=0, blank_us=0, user_ll=0, wanted=0, ll=0, fll=0, min_fll=0,
             req_fll=0, max_llpck=0, fps=0, op_ll=0, line_ns=0, frame_interval=0, vt_hz=0, op_hz=0, ddr_hz=0,
             settle=0, channel_pps=0, flags=0)

    def trap():
        c["status"] = CFG_TRAP  # NOT W10M guard: W10M executes udf (divide by zero)
        return c

    ops, vt, op = d["ops"], d["vt_khz"], d["op_khz"]
    if op_mode == 1:
        c["usage"], c["limit"] = (USAGE_HS_STILL if keep_streaming else USAGE_VF), 0x1D1
    elif op_mode == 2:
        c["usage"], c["limit"] = USAGE_STILL, 0x1FC
    elif op_mode == 4:
        if interval_us < 0x7A12 and ops & OP_HS_VIDEO:
            c["usage"], c["limit"] = USAGE_HS_VIDEO, 0x1D1
        elif not ops & OP_HQ_VIDEO:
            c["usage"], c["limit"] = USAGE_VIDEO, 0x1D1
        else:
            c["usage"], c["limit"] = USAGE_HQ_VIDEO, args.hq_limit_mhz  # DAT_00449ca4
    else:
        c["status"] = CFG_BAD_OP
        return c
    if c["usage"] == USAGE_STILL:
        if not d["min_interval_us"]:
            return trap()
        c["req_fps"] = _fps_request(d["min_interval_us"])
    elif interval_us == 0:
        c["req_fps"] = 1500
    else:
        c["req_fps"] = _fps_request(interval_us)
    if c["usage"] == USAGE_HS_VIDEO:
        c["fixed_fps"] = c["req_fps"]
        c["flags"] |= CF_HFR
    t = d.get("line_ns", 0)
    c["blank_us"] = (((t >> 1) + t * 32) & M32) // 1000
    c["user_ll"] = (d["out"][0] + 0x20) & 0xFFFF
    if d["binning"] == 0x11:
        min_fll, max_fll, max_ll, min_fblank = args.min_fll, args.max_fll, args.max_ll, args.min_fblank
    else:
        min_fll, max_fll, max_ll, min_fblank = args.bin_min_fll, args.bin_max_fll, args.bin_max_ll, args.bin_min_fblank
    ll = d["line_length"]
    if ll < c["user_ll"]:
        ll = c["user_ll"]
    if ll & 1:
        ll = (ll + 1) & 0xFFFF
    ll = min(ll, max_ll)
    if c["fixed_fps"]:
        wanted = c["fixed_fps"]
    else:
        wanted = M32  # exposure clause not modelled (NOT W10M)
        if c["req_fps"] and c["req_fps"] < wanted:
            wanted = c["req_fps"]
        wanted = min(wanted, d["fps100"] & 0xFFFF)
    wanted &= 0xFFFF
    c["wanted"] = wanted
    if c["limit"] and c["limit"] < op // 1000:
        c["flags"] |= CF_PIXEL_RATE
        dd = (d["subsample"] >> 4) * (d["binning"] >> 4) * d["scale_m"]
        if not dd or not op:
            return trap()
        active = (args.extra_columns + ((d["woi"][0] << 4) // dd)) & 0xFFFF
        x = ((((op // c["limit"]) * 0x66) & M32) // 1000 * active) & M32
        x = ((x // 100) * (vt // op)) & M32
        if x & 1:
            x += 1
        x = min(x, max_ll)
        if ll < x:
            ll = x
            c["flags"] |= CF_LL_STRETCHED
    mhz = vt // 1000
    if not mhz:
        return trap()
    fblank = min_fblank
    if ((min_fblank * ll) & M32) // mhz < c["blank_us"]:
        # client limit (model ID 0x0298 is not 0x21AC/0x022F): descriptor +0x9C = sensor info +0x16A [V]
        if not ll:
            return trap()
        fblank = (args.extra_rows + ((mhz * c["blank_us"]) & M32) // ll + 1) & 0xFFFF
        c["flags"] |= CF_CLIENT_BLANK
    cc = ((d["subsample"] & 0xF) * (d["binning"] & 0xF)) & 0xFF
    if not cc:
        return trap()
    minf = (d["woi"][1] // cc + fblank) & 0xFFFF
    minf = max(minf, min_fll)
    c["min_fll"] = minf
    if not wanted or not ll:
        return trap()
    t1 = ((vt * 1000) & M32) // wanted
    req = ((t1 * 100) & M32) // ll
    c["req_fll"] = req
    if req < minf:
        fll = minf
        c["flags"] |= CF_FASTEST
    elif req > max_fll:
        c["flags"] |= CF_MAX_FLL
        ll = max_ll
        if not ll:
            return trap()
        req = ((t1 * 100) & M32) // ll
        if req > max_fll:
            fll = max_fll
            c["flags"] |= CF_FLL_CLAMPED
        else:
            fll = req
    else:
        fll = req
    fll &= 0xFFFF
    if minf < fll:
        if not minf:
            return trap()
        x = ((t1 * 100) & M32) // minf
        c["max_llpck"] = (x if x <= max_ll else max_ll) & 0xFFFF
    else:
        c["max_llpck"] = d["line_length"]
    if not fll or not vt // 100 or not op // 100:
        return trap()
    fps = ((((((vt * 1000) & M32) // fll) * 100) & M32) // ll) & 0xFFFF
    op_ll = (((ll * (op // 100)) & M32) // (vt // 100)) & 0xFFFF
    c.update(ll=ll, fll=fll, fps=fps, op_ll=op_ll, line_ns=((op_ll * 10000) & M32) // (op // 100))
    code, bpp = FMT_CODE[d["fmt"]]
    if not fps or not args.op_lanes or not bpp:
        return trap()
    c["frame_interval"] = 100000000 // fps
    c["vt_hz"], c["op_hz"] = (vt * 1000) & M32, (op * 1000) & M32
    bits = 8 if code in (1, 7) else 6 if code == 4 else 10
    c["ddr_hz"] = ((((op * bits) & M32) // args.op_lanes >> 1) * 1000) & M32
    if not c["ddr_hz"]:
        return trap()
    # (int)(((4e9 / DDR + 100) * 2e8) / 1e9 + 0.5) in double, as ConfigResolution computes it [V]
    c["settle"] = int(((4e9 / c["ddr_hz"] + 100.0) * 2e8) / 1e9 + 0.5)
    c["channel_pps"] = ((c["ddr_hz"] // bpp) * args.op_lanes * 2) & M32
    d["line_ns"] = c["line_ns"]
    return c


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
    # [HW] v0.5.4a Detection 2026-12-02: 0x1142 = 65535, 0x1146 = 32752, 0x1702 = 65535, 0x1706 = 32752
    ap.add_argument("--max-fll", type=int, default=65535, help="sensor 0x1142 [HW] (configure only)")
    ap.add_argument("--max-ll", type=int, default=32752, help="sensor 0x1146 [HW] (configure only)")
    ap.add_argument("--bin-max-fll", type=int, default=65535, help="sensor 0x1702 [HW] (configure only)")
    ap.add_argument("--bin-max-ll", type=int, default=32752, help="sensor 0x1706 [HW] (configure only)")
    ap.add_argument("--extra-columns", type=int, default=0,
                    help="sensor info +0x168 frame-format extra columns (0 on the phone [HW], configure only)")
    ap.add_argument("--extra-rows", type=int, default=4,
                    help="sensor info +0x16A frame-format extra rows (4 on the phone [HW], configure only)")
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
        f"w{d['wrapper']}(DCC {d['dcc_mode']} {d['woi'][0]}x{d['woi'][1]} a{d['aspect']} z{d['zoom']:.4f})"
        for d in order))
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
        d, note, _ = find_sensor_mode(order, w, h, op, iv, hq_supported=hq)
        res = (f"w{d['wrapper']} = DCC mode {d['dcc_mode']} {d['out'][0]}x{d['out'][1]} {d['fmt_name']} "
               f"{d['fps100'] / 100:.2f} fps max") if d else "-"
        print(f"  {label:44} -> {res} {note}")
        if d:
            c = configure(d, args, op, iv)
            if c["status"] == CFG_OK:
                print(f"      configure: usage {c['usage']} limit {c['limit']} MHz wanted {c['wanted']} -> "
                      f"0x0342 {c['ll']} 0x0340 {c['fll']} fps x100 {c['fps']} interval {c['frame_interval']} us "
                      f"line {c['line_ns']} ns DDR {c['ddr_hz']} settle {c['settle']} rate {c['channel_pps']} "
                      f"flags 0x{c['flags']:02X}")
            else:
                print(f"      configure: status {c['status']}")


if __name__ == "__main__":
    main()
