"""Decode the clock/ISPIF/CSI-mux samples from a Dump-AvsProbe.cmd log.

IspifSamples is an array of records (lumia_sensor.h LUMIA_ISPIF_SAMPLE):
  v0.4.6-v0.4.10: 156 bytes = Window, Index, TimeMs, Ispif[7], Mmcc[29]
  v0.4.11:        196 bytes = the same + Mux[10] (CAMSS top +0x20..+0x44)
Ispif[7] = status0, status1, status2, irq mask0, +0x0, rst_cmd0, rst_cmd1.
Window 0 = boot baseline; windows 1.. start at AVS sensor open (+50 ms, every 100 ms).

CBCR (clk_branch2): bit0 CLK_ENABLE, bit31 CLK_OFF  -> shown as "on" / "OFF" / "en,off".
GDSCR: bit31 PWR_ON -> shown as "pwr" / "nopwr".
0xDEADC10C in the ISPIF/mux columns = not read (a CAMSS AHB clock was off; safety gate).

CSI clock-mux (reverse-engineering/reports/CSI_CLOCK_MUX_CONFIG.md section 4): select
registers +0x20/+0x28/+0x30/+0x38/+0x40 hold 2-bit owner-CSID fields at nibble spacing; enable
registers +0x24/+0x2C/+0x34/+0x3C/+0x44. Expected W10M state after open with {0,0}:
selects 0, enables 0xF / 0x3F / 0x3 / 0x3 / 0x3. After our detection teardown: all 0.

Usage: python -I decode_probe_dump.py "avs-probe-dump.log"
"""
import re
import struct
import sys
from pathlib import Path

MMCC = [  # order = g_LumiaMmccProbeOffsets in ispifprobe.c
    ("ispif_ahb", "cbcr"), ("csi_vfe0", "cbcr"), ("csi_vfe1", "cbcr"), ("csi0", "cbcr"),
    ("csi0_ahb", "cbcr"), ("csi0phy", "cbcr"), ("csi0rdi", "cbcr"), ("csi0pix", "cbcr"),
    ("csi0phytmr", "cbcr"), ("mclk0", "cbcr"), ("top_ahb", "cbcr"), ("camss_ahb", "cbcr"),
    ("vfe0", "cbcr"), ("vfe_ahb", "cbcr"), ("vfe_axi", "cbcr"),
    ("top_gdsc", "gdsc"), ("vfe_gdsc", "gdsc"),
    # v0.4.6
    ("csi1", "cbcr"), ("csi1_ahb", "cbcr"), ("csi1rdi", "cbcr"), ("csi1pix", "cbcr"),
    ("csi2", "cbcr"), ("csi2rdi", "cbcr"), ("csi2pix", "cbcr"),
    ("csi3", "cbcr"), ("csi3rdi", "cbcr"), ("csi3pix", "cbcr"),
    ("vfe1", "cbcr"), ("cpp", "cbcr"),
]
ISPIF = ["st0", "st1", "st2", "mask", "word0", "rst0", "rst1"]
MUX = ["s20", "e24", "s28", "e2C", "s30", "e34", "s38", "e3C", "s40", "e44"]  # g_LumiaCamssMuxOffsets
W10M_OPEN_MUX = [0, 0xF, 0, 0x3F, 0, 0x3, 0, 0x3, 0, 0x3]
SKIPPED = 0xDEADC10C
BASE_WORDS = 3 + len(ISPIF) + len(MMCC)
RECORD_V046 = BASE_WORDS * 4               # 156 bytes (v0.4.6-v0.4.10)
RECORD_V0411 = (BASE_WORDS + len(MUX)) * 4  # 196 bytes (v0.4.11)


def state(value, kind):
    if value == 0xFFFFFFFF:
        return "unmap"
    if kind == "gdsc":
        return "pwr" if value & 0x80000000 else "nopwr"
    enabled, off = value & 1, value >> 31
    if off:
        return "en,off" if enabled else "OFF"
    return "on"


def word(value):
    if value == SKIPPED:
        return "skipped "
    if value == 0xFFFFFFFF:
        return "unmap   "
    return f"{value:08X}"


def mux_text(values):
    return " ".join(word(v) for v in values)


def mux_verdict(values):
    if any(v in (SKIPPED, 0xFFFFFFFF) for v in values):
        return "not read"
    if list(values) == W10M_OPEN_MUX:
        return "= W10M open state (all selects CSID0, all enables on)"
    if all(values[i] == 0 for i in (1, 3, 5, 7, 9)):
        return "all enables 0"
    return "other"


def regs(text, names):
    for name in names:
        m = re.search(r"\b" + name + r"\s+REG_DWORD\s+(0x[0-9a-fA-F]+)", text)
        print(f"{name:20} {m.group(1) if m else '-'}")


def binary(text, name):
    m = re.search(r"\b" + name + r"\s+REG_BINARY\s+([0-9A-Fa-f]*)", text)
    return bytes.fromhex(m.group(1)) if m else None


SESSION_GATES = {0: "ran (hardware touched)", 1: "not rear", 2: "session not powered",
                 3: "identity gate", 4: "not configured (no 0x3C SET)", 5: "CSI not mapped",
                 6: "already streaming", 7: "sensor busy (0x0100 != 0 or CCI read failed)"}
SESSION_STAGES = {0: "none", 1: "IDLE written", 2: "CSI started", 3: "mode written",
                  4: "STREAMING", 5: "FAILED", 6: "stopped"}
POWER_STAGES = {0: "not powered", 1: "PS0", 2: "CCI open", 3: "CCI init", 4: "GPIOs high",
                5: "identity OK", 0xE: "identity MISMATCH"}
CSI_READBACK = (("CSID+0x04", 0x00043203), ("CSID+0x08", 0x0001000F), ("CSID+0x10", 0x2B),
                ("CSID+0x20", 0x21), ("PHY+0x008", 21), ("PHY+0x144", 0x3F),
                ("PHY+0x1EC", 1), ("PHY+0x01C", 0x17))


def dword(text, name):
    m = re.search(r"\b" + name + r"\s+REG_DWORD\s+(0x[0-9a-fA-F]+)", text)
    return int(m.group(1), 16) if m else None


def decode_session(text):
    """v0.5.0 CSI receiver + AVS session streaming (csi.c / stream.c / sensor.c); v0.5.1 AEC sensor info."""
    if dword(text, "SessionStartCount") is None and dword(text, "CsiMapStatus") is None:
        return
    print()
    print("v0.5.0 CSI receiver + session streaming:")
    hist = binary(text, "AvsCmdCounts")
    if hist and len(hist) >= 4 * 0x17:
        h = struct.unpack(f"<{len(hist) // 4}I", hist)
        # v0.5.1: cmd 0x12 (W10M sensor-info block) and 0x15 (+0x0C/+0x10 pixel clocks) feed
        # CAECProperty::SetSensorInformationForPreview (CPP_TEMPORAL_BF_AEC_SENSORINFO.md section 2).
        print(f"  AEC sensor info: cmd 0x12 x{h[0x12]}, cmd 0x15 x{h[0x15]} (served {dword(text, 'AvsRateServed')}, "
              f"gated {dword(text, 'AvsRateGated')}), cmd 0x16 x{h[0x16]}")
    mem = binary(text, "CsiMem")
    length = binary(text, "CsiMemLength")
    if mem and len(mem) == 16 and length and len(length) == 8:
        s0, s1 = struct.unpack("<2Q", mem)
        l0, l1 = struct.unpack("<2I", length)
        print(f"  CSI MEM: CSID {s0:#x}/{l0:#x}  CSIPHY {s1:#x}/{l1:#x}  map status {dword(text, 'CsiMapStatus') or 0:#x}")
    ps = dword(text, "SessionPowerStage")
    print(f"  power: stage {ps} = {POWER_STAGES.get(ps, '?')}, model {dword(text, 'SessionModelId') or 0:#x}, "
          f"gpios {dword(text, 'SessionGpioCount')}, PS0 {dword(text, 'SessionPs0Status') or 0:#x}, "
          f"CCI open {dword(text, 'SessionCciOpenStatus') or 0:#x}, init {dword(text, 'SessionCciInitStatus') or 0:#x}, "
          f"ups/downs {dword(text, 'SessionPowerCount')}/{dword(text, 'SessionPowerDownCount')}, "
          f"held now {dword(text, 'SessionPowered')}")
    gate = dword(text, "SessionGate")
    stage = dword(text, "SessionStartStage")
    print(f"  cmd 0x02 x{dword(text, 'SessionStartCount')}  cmd 0x03 x{dword(text, 'SessionStopCount')}  "
          f"last gate {gate} = {SESSION_GATES.get(gate, '?')}  stage {stage} = {SESSION_STAGES.get(stage, '?')}  "
          f"streaming now {dword(text, 'SessionStreaming')}")
    print(f"  start {dword(text, 'SessionStartMs')} ms, stop {dword(text, 'SessionStopMs')} ms; sensor bursts "
          f"{dword(text, 'SessionBursts')}; fail index {dword(text, 'SessionFailIndex') or 0:#x} reg "
          f"{dword(text, 'SessionFailRegister') or 0:#x} cci {dword(text, 'SessionFailCciStatus') or 0:#x}; "
          f"0x0100 before/on {dword(text, 'SessionModeSelectBefore')}/{dword(text, 'SessionModeSelectOn')}")
    fc = binary(text, "SessionFrameCount")
    if fc:
        frames = struct.unpack(f"<{len(fc) // 4}I", fc)
        print(f"  sensor frame_count 0x0005 after unpause: {', '.join(hex(x) for x in frames)}; at stop "
              f"{dword(text, 'SessionFrameCountAtStop') or 0:#x}")
    print(f"  CSI MMIO writes (last start/stop): {dword(text, 'CsiWrites')}")
    rb = binary(text, "CsiReadback")
    if rb and len(rb) == 4 * len(CSI_READBACK):
        values = struct.unpack(f"<{len(CSI_READBACK)}I", rb)
        print("  readback: " + "  ".join(
            f"{n}={v:#x}{'' if v == e else ' (wrote ' + hex(e) + ')'}" for (n, e), v in zip(CSI_READBACK, values)))
    for when in ("Start", "Stop"):
        csid = binary(text, f"CsiCsidStatus{when}")
        phy = binary(text, f"CsiPhyStatus{when}")
        if csid and phy:
            cv = struct.unpack(f"<{len(csid) // 4}I", csid)
            pv = struct.unpack(f"<{len(phy) // 4}I", phy)
            print(f"  {when:5} CSID +0x68..+0x98: " + " ".join(f"{v:08x}" for v in cv))
            print(f"  {when:5} PHY  +0x18C..+0x1A8: " + " ".join(f"{v:02x}" for v in pv))
    a, b = binary(text, "CsiCsidStatusStart"), binary(text, "CsiCsidStatusStop")
    if a and b and len(a) == len(b):
        av = struct.unpack(f"<{len(a) // 4}I", a)
        bv = struct.unpack(f"<{len(b) // 4}I", b)
        changed = [f"+{0x68 + 4 * i:#x}" for i, (x, y) in enumerate(zip(av, bv)) if x != y]
        print("  CSID status words that changed between start and stop: " + (", ".join(changed) or "none"))


def main(path):
    text = Path(path).read_text(encoding="utf-8", errors="replace")
    blob = binary(text, "IspifSamples")
    if blob is None:
        print("No IspifSamples value in this log.")
        return 1
    regs(text, ("IspifMapped", "IspifMapStatus", "IspifWindows", "IspifSampleCount",
                "IspifLastOpenMs", "IspifStatus0Or", "IspifResetDoneSeen"))
    if "IspifLastCloseMs" in text and "IspifLastOpenMs" not in text:
        print("This is a v0.4.4 dump (28-byte samples, close-triggered); not decodable here.")
        return 1
    if "v0.4.5 AVStream" in text:
        print("This is a v0.4.5 dump (96-byte samples); use the v0.4.5 decoder from that date.")
        return 1
    decode_mux(text)
    decode_mmu1(text)
    decode_fd(text)
    decode_preview(text)
    decode_frame_format(text)
    decode_vfe(text)
    decode_session(text)
    if not blob:
        print("\nIspifSamples is EMPTY (0 bytes). Before v0.4.11 two overlapping flushes could leave a")
        print("stale empty value; compare IspifSampleCount above.")
        return 1
    count = re.search(r"\bIspifSampleCount\s+REG_DWORD\s+(0x[0-9a-fA-F]+)", text)
    record = None
    if count and int(count.group(1), 16) and len(blob) % int(count.group(1), 16) == 0:
        record = len(blob) // int(count.group(1), 16)
    if record not in (RECORD_V046, RECORD_V0411):
        record = RECORD_V0411 if "v0.4.11" in text else RECORD_V046
    if len(blob) % record:
        print(f"Unexpected length {len(blob)} (not a multiple of {record}): wrong driver version?")
        return 1
    has_mux = record == RECORD_V0411
    nwords = record // 4
    print()
    print("win idx   t(s)  " + " ".join(f"{n:8}" for n in ISPIF) +
          (" | " + " ".join(f"{n:8}" for n in MUX) if has_mux else "") + " | " +
          " ".join(f"{n:>10}" for n, _ in MMCC))
    for offset in range(0, len(blob), record):
        values = struct.unpack_from(f"<{nwords}I", blob, offset)
        window, index, ms = values[0:3]
        ispif = values[3:3 + len(ISPIF)]
        mmcc = values[3 + len(ISPIF):BASE_WORDS]
        mux = values[BASE_WORDS:] if has_mux else ()
        print(f"{window:3} {index:3} {ms / 1000:8.3f} " + " ".join(word(v) for v in ispif) +
              (" | " + mux_text(mux) if has_mux else "") + " | " +
              " ".join(f"{state(v, k):>10}" for v, (_, k) in zip(mmcc, MMCC)))
    print()
    print("Raw MMCC values (and mux verdict) of the first sample in each window:")
    seen = set()
    for offset in range(0, len(blob), record):
        values = struct.unpack_from(f"<{nwords}I", blob, offset)
        if values[0] in seen:
            continue
        seen.add(values[0])
        print(f"  win {values[0]}: " + " ".join(
            f"{n}={v:08X}" for (n, _), v in zip(MMCC, values[3 + len(ISPIF):BASE_WORDS])))
        if has_mux:
            print(f"         mux: {mux_verdict(values[BASE_WORDS:])}")
    return 0


MMU1_STAGES = {0: "not attempted", 1: "ABORTED at IDR0 read (breadcrumb before IDR0 is the last thing on disk)",
               2: "ABORTED at page-2 read (IDR0 read fine)", 3: "both reads returned",
               0x10: "skipped: a VFE-domain clock/GDSC was off", 0x11: "map failed"}
VFE = [("top_ahb", "cbcr"), ("camss_ahb", "cbcr"), ("vfe_ahb", "cbcr"), ("vfe_axi", "cbcr"),
       ("vfe0", "cbcr"), ("vfe_gdsc", "gdsc"),
       # v0.4.14 FD domain (powers MMU6); [S, recalled] offsets, shape to be verified from the raw values
       ("fd_gdsc", "gdsc"), ("fd_core", "cbcr"), ("fd_uar", "cbcr"), ("fd_axi", "cbcr"),
       ("fd_ahb", "cbcr"), ("fd_rcg", "rcg")]


def vfe_state(value, kind):
    if kind == "rcg":
        return "unmap" if value == 0xFFFFFFFF else f"{value:08X}"
    return state(value, kind)


def decode_mmu1(text):
    """v0.4.13 one-shot read-only MMU1 probe."""
    m = re.search(r"\bMmu1ProbeStage\s+REG_DWORD\s+(0x[0-9a-fA-F]+)", text)
    if not m:
        return
    stage = int(m.group(1), 16)
    print()
    print(f"MMU1 probe: stage {stage:#x} = {MMU1_STAGES.get(stage, 'unknown')}")
    regs(text, ("Mmu1Idr0", "Mmu1Page2Word0"))
    gate = binary(text, "Mmu1Gate")
    if gate and len(gate) == 20:
        names = ("top_ahb", "camss_ahb", "vfe_ahb", "vfe_axi", "vfe_gdsc")
        vals = struct.unpack("<5I", gate)
        print("  gate: " + " ".join(f"{n}={v:08X}({state(v, 'gdsc' if n == 'vfe_gdsc' else 'cbcr')})"
                                    for n, v in zip(names, vals)))


FD_STAGES = {0: "not attempted", 1: "STOPPED before/at the GDSC un-collapse (breadcrumb 1 is the last thing on disk)",
             2: "GDSC on; STOPPED before/at the clock enable", 3: "done: GDSC on, all four FD clocks running",
             0x20: "GDSC never reported PWR_ON (clocks left untouched)", 0x21: "a FD clock still CLK_OFF after the poll",
             0x22: "MMCC page not mapped"}


def decode_fd(text):
    """v0.4.15 FD power-up record (clock order: ahb, axi, core, core_uar)."""
    m = re.search(r"\bFdPowerStage\s+REG_DWORD\s+(0x[0-9a-fA-F]+)", text)
    if not m:
        return
    stage = int(m.group(1), 16)
    print()
    print(f"FD power-up: stage {stage:#x} = {FD_STAGES.get(stage, 'unknown')}")
    regs(text, ("FdGdscBefore", "FdGdscAfter", "FdGdscPollMs", "FdClkPollMs", "FdPowerMs"))
    names = ("fd_ahb", "fd_axi", "fd_core", "fd_uar")
    for label in ("FdClkBefore", "FdClkAfter"):
        data = binary(text, label)
        if data and len(data) == 16:
            vals = struct.unpack("<4I", data)
            print(f"  {label:11} " + " ".join(f"{n}={v:08X}({state(v, 'cbcr')})" for n, v in zip(names, vals)))


def decode_preview(text):
    """v0.4.16 sensor cmd 0x3C preview request (CPreviewConfigurer SET payload)."""
    if "Avs3CSetCount" not in text:
        return
    print()
    print("Cmd 0x3C preview request:")
    regs(text, ("Avs3CGetCount", "Avs3CSetCount"))
    data = binary(text, "Avs3CRequest")
    if data and len(data) == 40:
        v = struct.unpack("<8I", data[:32])
        f = struct.unpack("<2f", data[32:40])
        print(f"  +00/+04 settings {v[0]:#x} {v[1]:#x} | +08 capture type {v[2]:#x} | +0C {v[3]:#x} +10 {v[4]:#x}"
              f" | +14 {v[5]:#x} | +18/+1C {v[6]:#x} {v[7]:#x} | +20/+24 {f[0]} {f[1]}")


FF_STAGES = {0: "not read (not rear / not detected)", 1: "reading 0x0040/0x0041", 2: "reading descriptors",
             3: "done", 4: "model type not 1/2 (W10M: zero counts)"}
FF_CODES = {1: "embedded", 2: "dummy", 3: "black", 4: "dark", 5: "visible"}


def decode_frame_format(text):
    """v0.4.18 SMIA++ frame-format descriptors (read-only CCI) and the cmd 0x16 window served."""
    if "FrameFormatStage" not in text:
        return
    print()
    print("SMIA++ frame format (read-only, frameformat.c = port of W10M FUN_004107d8):")
    regs(text, ("FrameFormatStatus", "FrameFormatStage", "FrameFormatModelType", "FrameFormatSubtype",
                "FrameFormatFailedRegister", "FrameFormatDescriptorCount", "FrameFormatSums"))
    m = re.search(r"\bFrameFormatStage\s+REG_DWORD\s+(0x[0-9a-fA-F]+)", text)
    if m:
        print(f"  stage: {FF_STAGES.get(int(m.group(1), 16), '?')}")
    mt = re.search(r"\bFrameFormatModelType\s+REG_DWORD\s+(0x[0-9a-fA-F]+)", text)
    st = re.search(r"\bFrameFormatSubtype\s+REG_DWORD\s+(0x[0-9a-fA-F]+)", text)
    cnt = re.search(r"\bFrameFormatDescriptorCount\s+REG_DWORD\s+(0x[0-9a-fA-F]+)", text)
    desc = binary(text, "FrameFormatDescriptors")
    if mt and st and cnt and desc:
        wide = int(mt.group(1), 16) == 2
        cols = int(st.group(1), 16) >> 4
        n = int(cnt.group(1), 16)
        vals = struct.unpack(f"<{len(desc) // 4}I", desc)[:n]
        for i, v in enumerate(vals):
            code, count = ((v >> 28), (v & 0xFFFF)) if wide else ((v >> 12), (v & 0xFFF))
            kind = "column" if i < cols else "row"
            print(f"  desc {i:2} {kind:6} 0x{v:08X}  code {code} ({FF_CODES.get(code, 'other')}) count {count}")
    info = binary(text, "FrameFormatInfo")
    if info and len(info) == 0x1C:
        b = info
        u32 = lambda o: struct.unpack_from("<I", b, o)[0]
        print(f"  embedded top/bottom {b[0]}/{b[1]} | black L/R/T/B {b[8]}/{b[9]}/{b[10]}/{b[11]}"
              f" | dummy L/R/T/B {b[0x10]}/{b[0x11]}/{b[0x12]}/{b[0x13]}"
              f" | dummy2 +18/+19/+1A/+1B {b[0x18]}/{b[0x19]}/{b[0x1a]}/{b[0x1b]}"
              f" | flags +04={u32(4)} +0C={u32(0xC)} +14={u32(0x14)}")
    regs(text, ("AvsWindowServed", "AvsWindowZeroServed", "AvsConfiguredSets", "AvsGeometryGated",
                "AvsGeometryDetectionServed", "AvsRateGated", "AvsRateServed", "AvsFutureResGated", "AvsFutureResServed",
                "AvsFutureResBeforeSet", "AvsFutureResAfterSet"))
    req = binary(text, "AvsFutureResRequest")
    if req and len(req) == 20:
        print("  cmd 0x0E last request: " + " ".join("%08X" % v for v in struct.unpack("<5I", req)))
    win = binary(text, "AvsWindow")
    if win and len(win) == 32:
        w = struct.unpack("<8I", win)
        print(f"  cmd 0x16 served: frame lines {w[0]} line pck {w[1]} | H {w[2]} W {w[3]} | first line {w[4]}"
              f" first pixel {w[5]} | end line {w[6]} end pixel {w[7]}  (CAMIF pixels {w[5]}..{w[7] - 1},"
              f" lines {w[4]}..{w[6] - 1})")


def decode_vfe(text):
    """v0.4.13 VFE-domain state on every AVS call (slot-aligned with AvsLog) + AvsLastCall."""
    log, vfe = binary(text, "AvsLog"), binary(text, "AvsVfe")
    last = binary(text, "AvsLastCall")
    boot = binary(text, "VfeDomainBoot")
    if boot and len(boot) % 4 == 0:
        vals = struct.unpack(f"<{len(boot) // 4}I", boot)
        print()
        print("VfeDomainBoot (boot baseline, raw + decoded):")
        for (n, k), x in zip(VFE, vals):
            print(f"  {n:10} {x:08X}  {vfe_state(x, k)}")
    if last and len(last) >= 40 and len(last) % 4 == 0:
        v = struct.unpack(f"<{len(last) // 4}I", last)
        print()
        print(f"AvsLastCall (synchronous, flushed): seq {v[0]} t={v[1] / 1000:.3f}s cmd {v[2]:#x} status {v[3]:#x} | " +
              " ".join(f"{n}={vfe_state(x, k)}" for (n, k), x in zip(VFE, v[4:])))
    entries = len(log) // 72 if log else 0
    if not entries or not vfe or len(vfe) % entries or (len(vfe) // entries) % 4:
        return
    nregs = len(vfe) // entries // 4          # 6 (v0.4.13) or 12 (v0.4.14)
    rows = []
    for i in range(entries):
        seq, ms, cmd = struct.unpack_from("<3I", log, i * 72)
        status = struct.unpack_from("<I", log, i * 72 + 20)[0]
        rows.append((seq, ms, cmd, status, struct.unpack_from(f"<{nregs}I", vfe, i * nregs * 4)))
    rows.sort()
    cols = VFE[:nregs]
    print()
    print("Last 40 AVS calls with the VFE/FD-domain state at each call:")
    print("   seq    t(s)   cmd  st   | " + " ".join(f"{n:>9}" for n, _ in cols))
    for seq, ms, cmd, status, vals in rows[-40:]:
        print(f"  {seq:5} {ms / 1000:8.3f} {cmd:#5x} {status:#4x} | " +
              " ".join(f"{vfe_state(v, k):>9}" for v, (_, k) in zip(vals, cols)))


def decode_mux(text):
    """v0.4.11 CSI clock-mux open/close telemetry (csimux.c)."""
    if "MuxOpenCount" not in text:
        return
    print()
    print("CSI clock-mux at AVS open/close (raw platform statuses, 0 = success):")
    regs(text, ("MuxOpenCount", "MuxCloseCount", "MuxHeld", "MuxOpenNested", "MuxCloseUnmatched",
                "MuxSkipped", "MuxActivateStatus", "MuxConfigStatus", "MuxReleaseStatus",
                "MuxDeactivateStatus", "MuxOpenMs"))
    print("snapshot        " + " ".join(f"{n:8}" for n in MUX))
    counts = {}
    for counter in ("MuxOpenCount", "MuxCloseCount"):
        m = re.search(r"\b" + counter + r"\s+REG_DWORD\s+(0x[0-9a-fA-F]+)", text)
        counts[counter] = int(m.group(1), 16) if m else 0
    for name in ("MuxBeforeOpen", "MuxAfterOpen", "MuxAfterClose"):
        data = binary(text, name)
        if not data or len(data) != 4 * len(MUX):
            print(f"{name:15} -")
            continue
        if counts["MuxCloseCount" if name == "MuxAfterClose" else "MuxOpenCount"] == 0:
            print(f"{name:15} not taken (no AVS {'close' if name == 'MuxAfterClose' else 'open'} yet)")
            continue
        values = struct.unpack(f"<{len(MUX)}I", data)
        print(f"{name:15} {mux_text(values)}  {mux_verdict(values)}")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        print(__doc__)
        sys.exit(2)
    sys.exit(main(sys.argv[1]))
