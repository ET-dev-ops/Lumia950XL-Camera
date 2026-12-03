"""Static Stage 2 sensor-package checks; no hardware test is performed."""
import hashlib
import json
import re
import struct
import sys
from pathlib import Path


def sha256(path):
    digest = hashlib.sha256()
    with path.open("rb") as handle:
        for block in iter(lambda: handle.read(1024 * 1024), b""):
            digest.update(block)
    return digest.hexdigest().upper()


def _body(text, signature):
    start = text.index(signature)
    return text[start:text.index("\n}\n", start)]


def _enclosing_function(code, pos):
    """Name and text (up to pos) of the function that contains pos; functions start at column 0."""
    chunk = code[code.rfind("\n}\n", 0, pos) + 3:pos]
    names = re.findall(r"^([A-Za-z_]\w*)\(\n", chunk, flags=re.M)
    return (names[-1] if names else ""), chunk


def _under_avs_lock(code, pattern):
    """Every call matching pattern is in a *Locked helper or after an AvsLock acquire with no release."""
    calls = list(re.finditer(pattern, code))
    for m in calls:
        name, chunk = _enclosing_function(code, m.start())
        if name.endswith("Locked"):
            continue
        acq = [x.start() for x in re.finditer(r"WdfSpinLockAcquire\([cC]ontext->AvsLock\)", chunk)]
        rel = [x.start() for x in re.finditer(r"WdfSpinLockRelease\([cC]ontext->AvsLock\)", chunk)]
        assert acq and acq[-1] > (rel[-1] if rel else -1), f"{m.group(0)} outside AvsLock in {name}"
    return len(calls)


def verify_csi_v050(sources):
    """v0.5.0: CSID0/CSIPHY0 writes exactly as CSI_RECEIVER_REGISTER_SPEC.md (W10M FUN_0041ddd4,
    FUN_0041e8b4, FUN_0041ee08, FUN_0041ed44), only through LumiaCsiW, only from the gated session."""
    csi = sources["csi.c"]
    assert csi.count("WRITE_REGISTER_ULONG(") == 1, "csi.c: one write helper only"
    assert "MmUnmapIoSpace" in csi and "MmMapIoSpace" in csi
    for value in ("C_ASSERT(LUMIA_CSID_CORE_CTRL0 == 0x00043203u);",
                  "C_ASSERT(LUMIA_CSID_CORE_CTRL1 == 0x0001000Fu);",
                  "C_ASSERT(LUMIA_CSID_CID0_CFG == 0x21u);",
                  "C_ASSERT(LUMIA_CSI_SETTLE == 21u);",
                  "C_ASSERT(LUMIA_CSI_DDR_MHZ == 576u);",
                  "C_ASSERT(LUMIA_CSI_LANES == 4u);",
                  "#define LUMIA_CSI_IMAGE_DT     0x2Bu",
                  "#define LUMIA_CSIPHY_LANE_EN   0x3Fu",
                  "static const ULONG g_LumiaCsiphyLaneFlags[4] = { 0x04u, 0x28u, 0x18u, 0x08u };"):
        assert value in csi, f"csi.c value changed: {value}"
    start = _body(csi, "LumiaCsiStart(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context")
    calls = re.findall(r"LumiaCsiW\(Context, (csid|phy), ([^,]+), ([^)]+)\);|LumiaCsiWaitUs\((\d+)\);|for \(", start)
    seq = [("wait",) if c[3] else ("loop",) if not c[0] else (c[0], c[1].strip(), c[2].strip()) for c in calls]
    expected = [
        ("csid", "0x0C", "0xFFFFFFFFu"), ("wait",), ("csid", "0x0C", "1u"),
        ("csid", "0x04", "LUMIA_CSID_CORE_CTRL0"), ("csid", "0x08", "LUMIA_CSID_CORE_CTRL1"),
        ("csid", "0x10", "LUMIA_CSI_IMAGE_DT"), ("csid", "0x14", "0u"), ("csid", "0x18", "0u"),
        ("csid", "0x1C", "0u"), ("csid", "0x20", "LUMIA_CSID_CID0_CFG"), ("loop",),
        ("csid", "offset", "0u"),
        ("phy", "0x140", "1u"), ("wait",), ("phy", "0x140", "0u"), ("phy", "0x028", "0u"),
        ("phy", "0x068", "g_LumiaCsiphyLaneFlags[0]"), ("phy", "0x0A8", "g_LumiaCsiphyLaneFlags[1]"),
        ("phy", "0x0E8", "g_LumiaCsiphyLaneFlags[2]"), ("phy", "0x128", "g_LumiaCsiphyLaneFlags[3]"),
        ("loop",), ("phy", "base + 0x00", "0u"), ("phy", "base + 0x04", "0x3Fu"),
        ("phy", "base + 0x08", "settle"), ("phy", "base + 0x0C", "0xFFu"),
        ("phy", "base + 0x10", "0x22u"),
        ("phy", "0x144", "LUMIA_CSIPHY_LANE_EN"), ("phy", "0x1EC", "1u"),
        ("loop",), ("phy", "group * 0x40u + 0x1C", "0x17u")]
    assert seq == expected, f"CSI start sequence differs from the spec: {seq}"
    # v0.5.4b: the settle count is the selected mode's (LumiaModesConfigure, W10M ConfigResolution
    # formula); 0 = the fixed v0.5.0 value. Lanes, data type and lane flags stay fixed.
    assert "ULONG settle = SettleCount != 0 ? SettleCount : LUMIA_CSI_SETTLE;" in start
    assert start.rstrip().endswith("return settle;"), "LumiaCsiStart must return the settle it wrote"
    assert "for (offset = 0x24; offset <= 0x5C; offset += 4)" in start
    assert start.count("for (group = 0; group < 5; ++group)") == 2
    post = _body(csi, "LumiaCsiPostStart(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context")
    assert re.findall(r"LumiaCsiW\([^;]+;", post) == [
        "LumiaCsiW(Context, Context->CsidBase, 0x60, 0xFFFFFFFFu);",
        "LumiaCsiW(Context, Context->CsiphyBase, 0x164, 1u);"], "post-start writes changed"
    stop = _body(csi, "LumiaCsiStop(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context")
    assert re.findall(r"LumiaCsiW\([^;]+;|LumiaCsiWaitUs\(\d+\);", stop) == [
        "LumiaCsiW(Context, Context->CsiphyBase, 0x140, 1u);", "LumiaCsiWaitUs(10);",
        "LumiaCsiW(Context, Context->CsiphyBase, 0x140, 0u);",
        "LumiaCsiW(Context, Context->CsiphyBase, 0x144, 0u);"], "CSI stop writes changed"
    # LumiaCsiW is used only by those three functions.
    assert csi.count("LumiaCsiW(Context,") == len(re.findall(r"LumiaCsiW\(Context,", start + post + stop))
    assert "Context->Role != LumiaSensorRear" in _body(csi, "LumiaCsiMapResources(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context")
    # Start/post/stop only from the session (stream.c); never from the probe or detection directly.
    for name, text in sources.items():
        for fn in ("LumiaCsiStart(", "LumiaCsiPostStart(", "LumiaCsiStop("):
            uses = text.count(fn) - (1 if name == "csi.c" else 0)
            if name != "stream.c":
                assert uses <= 0, f"{fn} called from {name}"
    stream = sources["stream.c"]
    s = _body(stream, "LumiaSensorSessionStreamStart(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context")
    order = [s.index(x) for x in ("LumiaStreamGate(Context) != 0", "if (!Configured)", "Context->CsidBase == NULL",
                                  "g_LumiaDccIdle", "LumiaCsiStart(Context, block != NULL ? Mode->SettleCount : 0);",
                                  "LumiaStreamApplyTable(Context, LUMIA_TABLE_MODE, modeWrites, modeCount)",
                                  "0x0100, 1, &one", "0x0138, 1, &one", "LumiaCsiPostStart(Context);")]
    assert order == sorted(order), "session start order differs from W10M (gate, IDLE, CSI, mode, unpause, post)"
    assert s.index("if (Context->SessionGate != LUMIA_SESSION_GATE_OK)") < s.index("g_LumiaDccIdle")
    # v0.5.4b (V054B_MODE_SWITCH_PLAN.md section 4 steps 5-6): the selected mode's generated DCC block
    # (LumiaModesDccBlock) and update_configs 0x0342 line length then 0x0340 frame length (FUN_00411064),
    # after 0x0101 and before stream-on; without a valid selection exactly the v0.5.4a1 fixed mode 4
    # (g_LumiaDccMode, no length write).
    sel = s.index("block = LumiaModesDccBlock(Mode->DccMode);")
    assert s.index("if (Context->SessionGate != LUMIA_SESSION_GATE_OK)") < sel < s.index("g_LumiaDccIdle")
    for needle in ("if (Mode != NULL && Mode->Status == LUMIA_CONFIG_OK) {",
                   "Mode->LineLength != 0 && Mode->LineLength <= 0xFFFFu &&",
                   "Mode->FrameLength != 0 && Mode->FrameLength <= 0xFFFFu) {",
                   "const LUMIA_DCC_WRITE *modeWrites = g_LumiaDccMode;",
                   "ULONG modeCount = (ULONG)LUMIA_DCC_MODE_COUNT;",
                   "    } else {\n        block = NULL;\n        Context->SessionDccMode = LUMIA_DCC_MODE_NUMBER;",
                   "lineLength[0] = (UCHAR)(Mode->LineLength >> 8);", "lineLength[1] = (UCHAR)Mode->LineLength;",
                   "frameLength[0] = (UCHAR)(Mode->FrameLength >> 8);", "frameLength[1] = (UCHAR)Mode->FrameLength;"):
        assert needle in s, f"session start mode selection changed ({needle})"
    ll_write = "LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 6, 0x0342, 2, lineLength)"
    fl_write = "LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 7, 0x0340, 2, frameLength)"
    assert s.count(ll_write) == 1 and s.count(fl_write) == 1
    gate = s.index("    if (block != NULL) {\n        UCHAR lineLength[2];")
    assert s.index("0x0101, 1, &orientation") < gate < s.index(ll_write) < s.index(fl_write) \
        < s.index("LumiaStreamRead16(Context, 0x0340)") < s.index("0x0100, 1, &one"), "0x0342/0x0340 order changed"
    stream_code = re.sub(r"/\*.*?\*/", "", stream, flags=re.S)
    assert re.findall(r"LumiaStreamWrite\([^;]*?(0x034[02])", stream_code, flags=re.S) == ["0x0342", "0x0340"], \
        "0x0342/0x0340 are written only by the session start"
    assert stream_code.count("LumiaModesDccBlock(") == 1
    e = _body(stream, "LumiaSensorSessionStreamStop(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context")
    assert e.index("LumiaSessionPause(Context);") < e.index("interval.QuadPart = -1000 * 10;") < e.index("LumiaCsiStop(Context);")
    pause = _body(stream, "LumiaSessionPause(\n    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context")
    assert [m for m in re.findall(r"0x0[0-9A-F]{3}", pause)] == ["0x0138", "0x0106", "0x0100"]
    probe = sources["avsprobe.c"]
    assert "status = LumiaSensorSessionStreamStart(context, configured, selected ? &mode : NULL);" in probe
    start02 = probe[probe.index("    case 0x02: {"):probe.index("    case 0x03:")]
    assert start02.index("WdfSpinLockAcquire(context->AvsLock);") < start02.index("mode = context->ModeConfig;") \
        < start02.index("WdfSpinLockRelease(context->AvsLock);") < start02.index("WdfWaitLockAcquire(context->SessionLock"), \
        "cmd 0x02 must snapshot the selection under AvsLock before the session lock"
    close = probe[probe.index("} else if (Command == 0x01) {"):]
    close = close[:close.index("LumiaCsiMuxOnClose(context);")]
    assert close.index("LumiaSensorSessionStreamStop(context);") < close.index("LumiaSensorSessionPowerDown(context);")
    opn = probe[probe.index("if (Command == 0x00) {"):probe.index("} else if (Command == 0x01) {")]
    assert opn.index("LumiaCsiMuxOnOpen(context);") < opn.index("LumiaSensorSessionPowerUp(context);")
    sensor = sources["sensor.c"]
    up = _body(sensor, "LumiaSensorSessionPowerUp(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context")
    assert "if (Context->Role != LumiaSensorRear || Context->SessionPowered)" in up
    assert "for (gpio = 0; gpio <= Context->ResetGpioIndex; ++gpio)" in up
    down = _body(sensor, "LumiaSensorSessionPowerDown(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context")
    assert down.index("LumiaSensorGpioWrite(Context, gpio, 0)") < down.index("LUMIA_CAMERA_COMMAND_CCI_CLOSE")
    release = _body(sensor, "LumiaSensorEvtReleaseHardware(\n    WDFDEVICE Device")
    assert release.index("LumiaSensorSessionStreamStop(context);") < release.index("LumiaCsiUnmapResources(context);")
    d0exit = _body(sensor, "LumiaSensorEvtD0Exit(\n    WDFDEVICE Device")
    assert d0exit.index("LumiaSensorSessionStreamStop(context);") < d0exit.index("LumiaSensorSessionPowerDown(context);") \
        < d0exit.index("LumiaCsiMuxRelease(context);"), "D0Exit must stop the session before the mux release"



def main(package_arg):
    package = Path(package_arg).resolve()
    project = package.parents[1]
    for name in (
        "Lumia950XLSensor.sys", "Lumia950XLSensor.pdb",
        "Lumia950XLSensor.inf", "Lumia950XLSensor.cat", "manifest.json",
        "Install-Stage2-Sensor.cmd", "tools/devcon.exe"):
        assert (package / name).is_file(), f"Missing {name}"

    manifest = json.loads((package / "manifest.json").read_text(encoding="utf-8-sig"))
    for entry in manifest:
        path = package / entry["Name"]
        assert path.stat().st_size == entry["Bytes"], f"Size mismatch: {path.name}"
        assert sha256(path) == entry["SHA256"].upper(), f"Hash mismatch: {path.name}"

    data = (package / "Lumia950XLSensor.sys").read_bytes()
    pe_offset = struct.unpack_from("<I", data, 0x3C)[0]
    assert data[pe_offset:pe_offset + 4] == b"PE\0\0"
    assert struct.unpack_from("<H", data, pe_offset + 4)[0] == 0xAA64
    optional = pe_offset + 24
    assert struct.unpack_from("<H", data, optional + 68)[0] == 1
    certificate_rva, certificate_size = struct.unpack_from("<II", data, optional + 112 + 4 * 8)
    devcon = (package / "tools" / "devcon.exe").read_bytes()
    devcon_pe = struct.unpack_from("<I", devcon, 0x3C)[0]
    assert devcon[devcon_pe:devcon_pe + 4] == b"PE\0\0"
    assert struct.unpack_from("<H", devcon, devcon_pe + 4)[0] == 0xAA64

    signed = (package / "Lumia950XLCamera-Test.cer").is_file()
    if signed:
        assert certificate_rva and certificate_size, "Signed package has no SYS signature"
    else:
        assert not certificate_rva and not certificate_size, "Unexpected SYS signature"
        # 2026-12-02: an unsigned v0.5.3 package passed here and pnputil then refused it on the phone.
        print("WARNING: UNSIGNED package (no -TestSign): pnputil will refuse it on the phone.")

    inf = (package / "Lumia950XLSensor.inf").read_text(encoding="utf-8-sig").lower()
    for hardware_id in ("qcom2434", "qcom2436", "qcom2439"):
        assert hardware_id in inf, f"Missing sensor ID {hardware_id}"
    assert "root\\lumia950xlcamera" not in inf

    sources = {
        path.name: path.read_text(encoding="utf-8")
        for path in (project / "source" / "sensor").glob("*.c")}
    source = "\n".join(sources.values())
    assert "LUMIA_CAMERA_COMMAND_CCI_READ" in source
    # v0.3.0: sensor register writes are allowed ONLY through LumiaSensorCciWrite
    # (platform.c) and ONLY from the identity-gated stream test (stream.c), whose
    # data comes from the generated DCC tables.
    for name, text in sources.items():
        uses = text.count("LUMIA_CAMERA_COMMAND_CCI_WRITE")
        assert uses == (1 if name == "platform.c" else 0), f"CCI write command used in {name}"
        calls = len(re.findall(r"\bLumiaSensorCciWrite\s*\(", text))
        if name == "stream.c":
            assert calls >= 1
        elif name == "platform.c":
            assert calls == 1, "LumiaSensorCciWrite must only be defined in platform.c"
        else:
            assert calls == 0, f"LumiaSensorCciWrite called from {name}"
        assert "LumiaStreamWrite(" not in text or name == "stream.c"
    stream = sources["stream.c"]
    for gate in ("LUMIA_STREAM_EXPECTED_MODULE_MODEL", "LUMIA_STREAM_EXPECTED_MODULE_MFR",
                 "LUMIA_STREAM_EXPECTED_MODULE_REV", "LUMIA_STREAM_EXPECTED_SENSOR_MODEL",
                 "LUMIA_STREAM_EXPECTED_SLAVE", "LumiaSensorRear", '#include "lumia_dcc_tables.h"'):
        assert gate in stream, f"stream.c missing gate/provenance {gate}"
    # v0.4.0 AVStream contract probe safety constraints.
    assert (package / "Dump-AvsProbe.cmd").is_file(), "Missing Dump-AvsProbe.cmd"
    for script in ("Enable-CamTrace.cmd", "Collect-CamTrace.cmd", "Disable-CamTrace.cmd"):
        assert (package / script).is_file(), f"Missing {script}"
    enable_text = (package / "Enable-CamTrace.cmd").read_text(encoding="ascii")
    # Provider GUIDs read from the shipped binaries (McGen EventRegister arguments).
    assert "{E0141511-4523-463E-9709-B1A6FADBCBFB}" in enable_text, "AVS ETW provider GUID missing"
    assert "{62774A98-5C63-43E1-8B13-3C5E8958E414}" in enable_text, "ISP ETW provider GUID missing"
    assert "bcdedit" not in enable_text.lower(), "Trace setup must not touch boot configuration"
    probe = sources["avsprobe.c"]
    driver = sources["driver.c"]
    assert "0xB6, 0xFC, 0xE2, 0x44, 0x3E, 0x45, 0xBE, 0x67" in driver, "rear GUID not the verified value"
    assert "GUID_LUMIA_SENSOR_FRONT" not in driver and "GUID_LUMIA_SENSOR_TERTIARY" not in driver
    consume = probe[probe.index("LumiaAvsProbeConsumeArm(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context"):]
    consume = consume[:consume.index("\n}\n")]
    arm = consume.index("WdfRegistryAssignULong(key, &name, 0)")
    flush = consume.index("ZwFlushKey(")
    assert arm < flush, "arm flag must be cleared before the flush"
    sensor = sources["sensor.c"]
    assert sensor.index("LumiaAvsProbeConsumeArm(context)") < sensor.index("context->AvsProbeActive = TRUE")
    # v0.4.2 hold-power test: power is held only when the one-shot arm was consumed,
    # the arm is consumed before the power-up, and D0Exit always releases held power.
    assert sensor.index("LumiaAvsProbeConsumeArm(context)") < sensor.index("status = LumiaSensorProbeWithPower(context)")
    # v0.4.3: the hold-power test is removed (it lit the flash LED): never hold the sweep state.
    assert "if (Context->AvsHoldPower)" not in sensor, "power hold must not return (flash LED)"
    assert "LumiaSensorReleasePower(Context);" in sensor
    # v0.4.3 ISP clock test: only the two documented ISP internal IOCTLs, via the verified
    # NonExclusive interface GUID, released in D0Exit; no other hardware access.
    isp = sources["ispclock.c"]
    assert "0x10421065, 0xB92D, 0x4993, { 0x8F, 0xD7, 0x9A, 0x98, 0xAA, 0xDC, 0xF9, 0x96 }" in isp
    assert "LUMIA_ISP_IOCTL_ACTIVATE_CLOCKS" in isp and "LUMIA_ISP_IOCTL_DEACTIVATE_CLOCKS" in isp
    assert isp.count("WdfIoTargetSendInternalIoctlSynchronously(") == 1
    for forbidden in ("LumiaSensorCciWrite", "LumiaSensorCciRead", "MmMapIoSpace", "PlatformCommand",
                      "LumiaSensorGpioWrite", "WdfIoTargetSendIoctlSynchronously"):
        assert forbidden not in isp, f"ispclock.c must not use {forbidden}"
    d0exit_body = sensor[sensor.index("LumiaSensorEvtD0Exit("):sensor.index("LumiaSensorEvtReleaseHardware(")]
    assert "LumiaIspClockRelease(context);" in d0exit_body, "D0Exit must deactivate ISP clocks"
    header_text = (project / "include" / "lumia_sensor.h").read_text(encoding="ascii")
    # v0.4.4 ISPIF status probe: READ-ONLY. Only the four documented registers, only via
    # READ_REGISTER_ULONG, never written, gated to the armed rear node, released in D0Exit
    # (sampling stopped and page unmapped BEFORE the ISP clocks are released).
    ispif = sources["ispifprobe.c"]
    # v0.4.9 (CSI1 enable) and v0.4.10 (ISPIF write-landing) MMIO-write tests are done and
    # RETIRED in v0.4.11. The only direct MMIO write left is the no-op CSI1 restore guard
    # (writes the recorded originals only if Csi1ClkApplied, which nothing sets any more).
    for name, text in sources.items():
        if name not in ("ispifprobe.c", "csi.c"):
            assert "WRITE_REGISTER" not in text, f"MMIO write in {name}"
    verify_csi_v050(sources)
    # v0.4.15 (user-approved): + exactly two FD power-up write sites (GDSC un-collapse, FD CBCR enable).
    assert ispif.count("WRITE_REGISTER_ULONG(") == 3, "CSI1 restore guard + two FD power-up writes only"
    fd = ispif[ispif.index("LumiaFdDomainPowerUp(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context"):]
    fd = fd[:fd.index("\n}\n")]
    assert fd.count("WRITE_REGISTER_ULONG(") == 2, "FD power-up: exactly two write sites"
    assert "WRITE_REGISTER_ULONG(gdsc, Context->FdGdscBefore & ~LUMIA_GDSC_SW_COLLAPSE_BIT);" in fd, \
        "GDSC write may only clear SW_COLLAPSE"
    assert ("WRITE_REGISTER_ULONG((PULONG)(mmcc + g_LumiaFdClkOffsets[i] / sizeof(ULONG)),\n"
            "                             Context->FdClkBefore[i] | LUMIA_MMCC_CBCR_ENABLE_BIT);") in fd, \
        "FD CBCR write may only set CLK_ENABLE"
    assert "gdsc = (PULONG)(mmcc + LUMIA_FD_GDSC_OFF / sizeof(ULONG));" in fd
    assert fd.index("LUMIA_FD_STAGE_GDSC_TIMEOUT;") < fd.index("Context->FdClkBefore[i] | LUMIA_MMCC_CBCR_ENABLE_BIT"), \
        "FD clocks may only be enabled after the GDSC reports PWR_ON"
    assert fd.index('LumiaAvsBreadcrumb(Context, L"FdPowerStage", Context->FdPowerStage);') < fd.index("WRITE_REGISTER_ULONG(gdsc"), \
        "breadcrumb before the GDSC write"
    assert fd.index("LUMIA_FD_STAGE_BEFORE_CLOCKS;") < fd.index("Context->FdClkBefore[i] | LUMIA_MMCC_CBCR_ENABLE_BIT")
    assert "Context->FdPowerStage != LUMIA_FD_STAGE_NONE" in fd and "KeGetCurrentIrql() != PASSIVE_LEVEL" in fd
    assert "!Context->AvsProbeActive" in fd and "Context->Role != LumiaSensorRear" in fd
    fd_table = ispif[ispif.index("g_LumiaFdClkOffsets[LUMIA_FD_CLK_COUNT] = {"):]
    fd_table = fd_table[:fd_table.index("};")]
    assert [int(x, 16) for x in re.findall(r"^\s*(0x[0-9A-Fa-f]+),", fd_table, re.M)] == [0xB74, 0xB70, 0xB68, 0xB6C], \
        "FD clock table changed"
    for define in ("#define LUMIA_FD_GDSC_OFF                0xB64", "#define LUMIA_FD_CLK_COUNT               4",
                   "#define LUMIA_GDSC_SW_COLLAPSE_BIT       0x00000001", "#define LUMIA_FD_POLL_MS                 50"):
        assert define in header_text, f"header changed: {define}"
    assert "LumiaFdDomainPowerUp(" not in "".join(text for name, text in sources.items()
                                                    if name not in ("ispifprobe.c", "avsprobe.c")), "FD power-up called elsewhere"
    assert "LumiaCsi1ClockEnable(" not in ispif, "CSI1 enable must stay retired"
    assert "LumiaIspifWriteLandingTest" not in source and "WTEST" not in header_text, \
        "ISPIF write-landing test must stay retired"
    assert not re.search(r"Csi1ClkApplied\s*=\s*TRUE", source), "nothing may arm the CSI1 restore"
    assert "g_LumiaCsi1ClkOffsets[LUMIA_CSI1_CLK_COUNT] = { 0x124, 0x128, 0x144, 0x154 };" in ispif
    assert "                             Context->Csi1ClkOrig[i]);" in ispif, "restore must write originals"
    assert "#define LUMIA_CSI1_RCG_CMD_OFF           0x100" in header_text
    assert "#define LUMIA_CSI1_RCG_CFG_OFF           0x104" in header_text
    assert "LumiaCsi1ClockRestore(Context);" in ispif and "#define LUMIA_CSI1_CLK_COUNT             4" in header_text
    # v0.4.5: reads only through documented offset tables (one READ per table).
    # v0.4.8: the v0.4.7 full-window ISPIF snapshot hung the bus on hardware (2026-12-01,
    # Kernel-Power 41, no bugcheck) and must never return.
    # v0.4.11: a third table, the ten CAMSS-top CSI clock-mux registers; the retired CSI1
    # code reads nothing.
    csi1_start = ispif.index("static const ULONG g_LumiaCsi1ClkOffsets")
    csi1_end = ispif.index("static EVT_WDF_TIMER LumiaIspifTimer;")
    csi1_code = ispif[csi1_start:csi1_end]
    rest = ispif[:csi1_start] + ispif[csi1_end:]
    assert "READ_REGISTER_ULONG(" not in csi1_code, "retired CSI1 code must not read"
    # v0.4.13: + the VFE-domain table (MMCC page) and exactly two MMU1 probe reads.
    assert rest.count("READ_REGISTER_ULONG(") == 10, "reads: four tables + two MMU1 reads + four FD power-up reads"
    for line in rest.splitlines():
        if "READ_REGISTER_ULONG(" in line:
            assert any(table in line for table in (
                "g_LumiaMmccProbeOffsets[i]", "g_LumiaIspifProbeOffsets[i]",
                "g_LumiaCamssMuxOffsets[i]", "g_LumiaVfeDomainOffsets[i]",
                "mmu1 + LUMIA_MMU1_IDR0_OFF", "mmu1 + LUMIA_MMU1_PAGE2_OFF",
                "READ_REGISTER_ULONG(gdsc)", "g_LumiaFdClkOffsets[i]")), f"unexpected read: {line.strip()}"
    # v0.4.13 VFE-domain table: only offsets already read since v0.4.5 (MMCC page, always readable).
    vfe_table = ispif[ispif.index("g_LumiaVfeDomainOffsets[LUMIA_VFE_DOMAIN_REGS] = {"):]
    vfe_table = vfe_table[:vfe_table.index("};")]
    assert [int(x, 16) for x in re.findall(r"^\s*(0x[0-9A-Fa-f]+),", vfe_table, re.M)] == \
        [0x484, 0x48C, 0x6B8, 0x6BC, 0x6A8, 0x6A4,
         # v0.4.14 read-only FD domain (powers MMU6): fd_gdsc, fd_core, fd_core_uar, fd_axi, fd_ahb, fd RCG
         0xB64, 0xB68, 0xB6C, 0xB70, 0xB74, 0xB00], "VFE-domain table changed"
    assert "LumiaVfeDomainSnapshot(Context, Context->VfeDomainBoot);" in ispif
    assert "#define LUMIA_VFE_DOMAIN_REGS            12" in header_text
    # v0.4.13 MMU1 probe: read-only, one-shot, behind the full VFE-domain gate, a flushed
    # breadcrumb before each read, unmapped afterwards; nothing in MMU1 is ever written.
    mmu1 = ispif[ispif.index("LumiaMmu1ReadProbe(\n"):]
    mmu1 = mmu1[:mmu1.index("\n}\n")]
    assert "WRITE_REGISTER" not in mmu1 and not re.search(r"mmu1\s*\[[^\]]*\]\s*=[^=]", mmu1)
    for gate in ("LUMIA_MMCC_IDX_TOP_AHB", "LUMIA_MMCC_IDX_CAMSS_AHB", "LUMIA_MMCC_IDX_VFE_AHB",
                 "LUMIA_MMCC_IDX_VFE_AXI", "LUMIA_MMCC_IDX_VFE_GDSC", "LUMIA_MMCC_GDSC_PWR_ON_BIT"):
        assert gate in mmu1, f"MMU1 gate missing {gate}"
    assert mmu1.index("if (!powered) {") < mmu1.index("MmMapIoSpace(")
    assert mmu1.index("LUMIA_MMU1_STAGE_BEFORE_IDR0;") < mmu1.index("LumiaAvsBreadcrumb(Context, L\"Mmu1ProbeStage\", Context->Mmu1ProbeStage);\n    Context->Mmu1Idr0")
    assert mmu1.index("LUMIA_MMU1_STAGE_BEFORE_PAGE2;") < mmu1.index("Context->Mmu1Page2Word0 = READ_REGISTER_ULONG")
    assert "MmUnmapIoSpace((PVOID)mmu1, LUMIA_MMU1_MAP_SIZE);" in mmu1
    assert "if (Context->Mmu1ProbeStage == LUMIA_MMU1_STAGE_NONE) {" in ispif, "MMU1 probe must be one-shot"
    for define in ("#define LUMIA_MMU1_BASE_PA               0xFDA44000ULL",
                   "#define LUMIA_MMU1_MAP_SIZE              0x3000",
                   "#define LUMIA_MMU1_IDR0_OFF              0x0020",
                   "#define LUMIA_MMU1_PAGE2_OFF             0x2000",
                   "#define LUMIA_MMCC_IDX_VFE_AHB           13",
                   "#define LUMIA_MMCC_IDX_VFE_AXI           14",
                   "#define LUMIA_MMCC_IDX_VFE_GDSC          16"):
        assert define in header_text, f"header changed: {define}"
    # v0.4.13 crash-proof telemetry: every flush and breadcrumb ends with ZwFlushKey; mappings
    # are detached under AvsLock before unmapping (AVS calls read the MMCC page under it).
    flush_body = probe[probe.index("LumiaAvsFlushWorkItem(\n    _In_ WDFWORKITEM WorkItem"):]
    flush_body = flush_body[:flush_body.index("\n}\n")]
    assert "ZwFlushKey(WdfRegistryWdmGetHandle(detectionKey));" in flush_body
    writer = probe[probe.index("LumiaAvsWriteFlushed(\n"):]
    writer = writer[:writer.index("\n}\n")]
    assert "ZwFlushKey(WdfRegistryWdmGetHandle(detectionKey));" in writer
    assert "LumiaVfeDomainSnapshot(Context, Context->AvsVfe[" in probe
    log_body = probe[probe.index("WdfSpinLockAcquire(Context->AvsLock);\n    {\n        /* v0.4.13"):]
    assert log_body.index("LumiaVfeDomainSnapshot(") < log_body.index("WdfSpinLockRelease(Context->AvsLock);")
    release = ispif[ispif.index("LumiaIspifProbeRelease(\n"):]
    release = release[:release.index("\n}\n")]
    assert release.index("Context->MmccCamPage = NULL;") < release.index("MmUnmapIoSpace((PVOID)mmcc")
    assert "context->AvsSyncCrumbs < LUMIA_AVS_SYNC_CRUMB_MAX" in probe
    assert "KeGetCurrentIrql() == PASSIVE_LEVEL) {\n        ++context->AvsSyncCrumbs;" in probe
    # v0.4.11 CAMSS-top mux table: exactly select/enable +0x20..+0x44 inside the mapped
    # 0x48 bytes of CAMP memory resource 2, read only behind the CAMSS AHB clock gate.
    mux_table = ispif[ispif.index("g_LumiaCamssMuxOffsets[LUMIA_CAMSS_MUX_REGS] = {"):]
    mux_table = mux_table[:mux_table.index("};")]
    mux_offsets = [int(x, 16) for x in re.findall(r"0x[0-9A-Fa-f]+", mux_table)]
    assert mux_offsets == list(range(0x20, 0x48, 4)), f"mux table changed: {mux_offsets}"
    assert "#define LUMIA_CAMSS_TOP_BASE_PA          0xFDA00000ULL" in header_text
    assert "#define LUMIA_CAMSS_TOP_MAP_SIZE         0x48" in header_text
    assert ispif.index("ispifClocked = (mmcc != NULL)") < ispif.index("mux + g_LumiaCamssMuxOffsets"), \
        "mux read must follow the clock gate"
    assert "Sample->Mux[i] = LUMIA_ISPIF_SKIPPED_UNCLOCKED;" in ispif
    assert "MmUnmapIoSpace((PVOID)camss, LUMIA_CAMSS_TOP_MAP_SIZE);" in ispif
    assert not re.search(r"CamssTop\s*\[[^\]]*\]\s*=[^=]", source), "CAMSS top is written"
    # v0.4.11 CSI clock-mux at AVS open/close: exactly the W10M rear sensor's calls
    # (open: 0x23201B then 0x232027 {0,0}; close: 0x23202B {0} then 0x23201F), via the
    # platform driver; csimux.c itself touches no register and no other platform command.
    mux = sources["csimux.c"]
    for forbidden in ("READ_REGISTER", "WRITE_REGISTER", "MmMapIoSpace", "LumiaSensorCciWrite",
                      "LumiaSensorCciRead", "LumiaSensorCciOpen", "LumiaSensorGpioWrite",
                      "Invoke(", "WdfIoTargetSend"):
        assert forbidden not in mux, f"csimux.c must not use {forbidden}"
    assert set(re.findall(r"LUMIA_CAMERA_COMMAND_[A-Z_]+", mux)) == {
        "LUMIA_CAMERA_COMMAND_DEVICE_ACTIVATE", "LUMIA_CAMERA_COMMAND_DEVICE_DEACTIVATE",
        "LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_RELEASE"}, "csimux.c platform commands changed"
    assert mux.count("LumiaSensorCsiClkMuxConfig(") == 1
    assert "Context, LUMIA_CSI_MUX_REAR_CSID, LUMIA_CSI_MUX_OPEN_MASK);" in mux
    assert "LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_RELEASE, LUMIA_CSI_MUX_REAR_CSID, TRUE);" in mux
    assert "#define LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_CONFIG           0x00232027" in header_text
    assert "#define LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_RELEASE          0x0023202B" in header_text
    assert "#define LUMIA_CSI_MUX_REAR_CSID                           0" in header_text
    assert "#define LUMIA_CSI_MUX_OPEN_MASK                           0" in header_text
    assert "POWER_ENABLE" not in source + header_text and "POWER_DISABLE" not in source + header_text, \
        "0x232027/0x23202B must not be described as power enable/disable"
    open_body = mux[mux.index("LumiaCsiMuxOnOpen(\n"):]
    open_body = open_body[:open_body.index("\n}\n")]
    assert "KeGetCurrentIrql() != PASSIVE_LEVEL" in open_body and "!Context->AvsProbeActive" in open_body
    assert "Context->MuxShutdown" in open_body and "Context->MuxHeld" in open_body
    assert open_body.index("LUMIA_CAMERA_COMMAND_DEVICE_ACTIVATE") < open_body.index(
        "LumiaSensorCsiClkMuxConfig("), "W10M open order: activate, then mux config"
    release_body = mux[mux.index("LumiaCsiMuxSendRelease(\n"):]
    release_body = release_body[:release_body.index("\n}\n")]
    assert release_body.index("LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_RELEASE") < release_body.index(
        "LUMIA_CAMERA_COMMAND_DEVICE_DEACTIVATE"), "W10M close order: mux release, then deactivate"
    assert "Context->MuxShutdown = TRUE;" in mux and "if (Context->MuxLock == NULL)" in mux
    platform = sources["platform.c"]
    config = platform[platform.index("LumiaSensorCsiClkMuxConfig(\n"):]
    config = config[:config.index("\n}\n")]
    assert "ULONG input[2];" in config and "sizeof(input)," in config, "mux config must send 8 bytes"
    assert "LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_CONFIG," in config
    hooks = probe[probe.index("if (Command == 0x00) {"):probe.index("switch (Command) {")]
    assert hooks.index("LumiaCsiMuxOnOpen(context);") < hooks.index("LumiaIspifProbeOnOpen(context);")
    assert hooks.index("LumiaIspifProbeMap(context);") < hooks.index("LumiaFdDomainPowerUp(context);") < \
        hooks.index("LumiaCsiMuxOnOpen(context);"), "FD power-up must run at open, after the map, before the mux"
    assert "} else if (Command == 0x01) {" in hooks and "LumiaCsiMuxOnClose(context);" in hooks
    assert d0exit_body.index("LumiaCsiMuxRelease(context);") < d0exit_body.index(
        "LumiaIspifProbeRelease(context);"), "D0Exit must release the mux before unmapping"
    # v0.4.11: one flush at a time, snapshot taken inside the lock (v0.4.10 overlap bug).
    assert probe.count("WdfWaitLockAcquire(context->AvsFlushLock, NULL);") == 1
    assert probe.count("WdfWaitLockRelease(context->AvsFlushLock);") == 4   # v0.4.13: + vfeCopy failure path
    assert probe.index("WdfWaitLockAcquire(context->AvsFlushLock") < probe.index(
        "RtlCopyMemory(ispifCopy, context->IspifSamples"), "flush snapshot must be inside the lock"
    assert "LumiaIspifDumpWindow" not in source and "IspifDump" not in source, "window snapshot must not return"
    assert "READ_REGISTER_ULONG((PULONG)(ispif + i))" not in ispif, "no unbounded ISPIF window walk"
    for off in ("LUMIA_ISPIF_STATUS0_OFF", "LUMIA_ISPIF_STATUS1_OFF",
                "LUMIA_ISPIF_STATUS2_OFF", "LUMIA_ISPIF_IRQ_MASK0_OFF"):
        assert off in ispif, f"ispifprobe.c missing {off}"
    # MMCC table: exactly the sourced offsets (ISPIF_CLOCK_REQUIREMENTS.md), in telemetry order;
    # gate indexes 0/10/11 = ispif_ahb 0x224, top_ahb 0x484, camss_ahb 0x48C.
    table = ispif[ispif.index("g_LumiaMmccProbeOffsets[LUMIA_MMCC_PROBE_REGS] = {"):]
    table = table[:table.index("};")]
    offsets = [int(x, 16) for x in re.findall(r"^\s*(0x[0-9A-Fa-f]+),", table, re.M)]
    assert offsets == [0x224, 0x704, 0x714, 0x0B4, 0x0BC, 0x0C4, 0x0D4, 0x0E4, 0x024, 0x384,
                       0x484, 0x48C, 0x6A8, 0x6B8, 0x6BC, 0x4A0, 0x6A4,
                       # v0.4.6: CSI1-3 core/RDI/pix, VFE1 core, CPP
                       0x124, 0x128, 0x144, 0x154, 0x184, 0x1A4, 0x1B4, 0x1E4, 0x204, 0x214,
                       0x6AC, 0x6B0], f"MMCC table changed: {offsets}"
    assert max(offsets) < 0x1000, "MMCC offset outside the mapped page"
    for off in ("LUMIA_ISPIF_WORD0_OFF", "LUMIA_ISPIF_RST_CMD0_OFF", "LUMIA_ISPIF_RST_CMD1_OFF"):
        assert off in ispif, f"ispifprobe.c missing {off}"
    assert "#define LUMIA_ISPIF_RST_CMD0_OFF         0x008" in header_text
    assert "#define LUMIA_ISPIF_RST_CMD1_OFF         0x00C" in header_text
    assert "#define LUMIA_MMCC_IDX_ISPIF_AHB         0" in header_text
    assert "#define LUMIA_MMCC_IDX_TOP_AHB           10" in header_text
    assert "#define LUMIA_MMCC_IDX_CAMSS_AHB         11" in header_text
    assert "#define LUMIA_MMCC_CAM_PAGE_PA           (LUMIA_MMCC_BASE_PA + 0x3000)" in header_text
    # ISPIF is only read behind the clock gate.
    gate = ispif.index("ispifClocked = (mmcc != NULL)")
    assert gate < ispif.index("ispif + g_LumiaIspifProbeOffsets"), "ISPIF read must follow the clock gate"
    assert "} else if (!ispifClocked) {" in ispif
    assert "MmUnmapIoSpace((PVOID)mmcc, LUMIA_MMCC_CAM_PAGE_SIZE);" in ispif
    assert not re.search(r"\bbase\s*\[[^\]]*\]\s*=[^=]", ispif), "ISPIF page is written"
    assert not re.search(r"IspifBase\s*\[[^\]]*\]\s*=[^=]", source), "ISPIF page is written"
    assert "Context->Role != LumiaSensorRear || !Context->AvsProbeActive" in ispif
    assert "MmUnmapIoSpace" in ispif and "WdfTimerStop(Context->IspifTimer, TRUE)" in ispif
    for forbidden in ("LumiaSensorCciWrite", "LumiaSensorCciRead", "PlatformCommand",
                      "LumiaSensorGpioWrite", "WdfIoTargetSend"):
        assert forbidden not in ispif, f"ispifprobe.c must not use {forbidden}"
    assert d0exit_body.index("LumiaIspifProbeRelease(context);") < d0exit_body.index(
        "LumiaIspClockRelease(context);"), "ISPIF sampling must stop before ISP clocks are released"
    # D0Exit runs on all three nodes but AvsLock exists only on the rear node.
    assert "if (Context->AvsLock != NULL)" in isp, "ispclock.c release must guard AvsLock"
    assert "if (Context->AvsLock != NULL)" in ispif, "ispifprobe.c release must guard AvsLock"
    header = (project / "include" / "lumia_sensor.h").read_text(encoding="ascii")
    assert "#define LUMIA_ISPIF_BASE_PA              0xFDA0A000ULL" in header
    assert "#define LUMIA_ISPIF_MAP_SIZE             0xC00" in header
    assert "#define LUMIA_ISPIF_STATUS0_OFF          0x21C" in header
    assert "#define LUMIA_ISPIF_IRQ_MASK0_OFF        0x208" in header
    assert "#define LUMIA_ISP_IOCTL_ACTIVATE_CLOCKS    0x00232007" in header
    assert "#define LUMIA_ISP_IOCTL_DEACTIVATE_CLOCKS  0x0023200B" in header
    d0exit = sensor[sensor.index("LumiaSensorEvtD0Exit("):sensor.index("LumiaSensorEvtReleaseHardware(")]
    assert "LumiaSensorReleasePower(context);" in d0exit, "D0Exit must release held power"
    assert "Context->PowerHeld = FALSE;" in sensor
    for forbidden in ("LumiaSensorCciWrite", "LumiaSensorCciRead", "MmMapIoSpace", "PlatformCommand",
                      "LumiaSensorGpioWrite"):
        assert forbidden not in probe, f"probe must not touch hardware ({forbidden})"
    assert "Context->Role != LumiaSensorRear" in probe
    generated = project / "build" / "generated" / "lumia_dcc_tables.h"
    assert generated.is_file(), "generated DCC tables missing"
    assert "GENERATED by drivers/camera/tools/gen_dcc_tables.py" in generated.read_text(encoding="ascii")
    # v0.4.12 chromatix: byte-exact W10M tables, produced only by the hash-verifying generator,
    # included only by avsprobe.c, served only through LumiaAvsChromatix with the W10M checks.
    chromatix = project / "build" / "generated" / "lumia_chromatix_tables.h"
    assert chromatix.is_file(), "generated chromatix tables missing"
    chromatix_text = chromatix.read_text(encoding="ascii")
    assert "GENERATED by drivers/camera/tools/gen_chromatix_tables.py" in chromatix_text
    assert "Source SHA-256: 14230B5B876DC486E7424912C0D7B3ECE6F59EDF67B5E84F8C51C5F99E786A99" in chromatix_text
    for macro, size in (("LUMIA_CHROMATIX_MAIN_SIZE", 0xE854), ("LUMIA_CHROMATIX_VFE_COMMON_SIZE", 0xAC6C),
                        ("LUMIA_CHROMATIX_CPP_SIZE", 0x884C)):
        assert f"#define {macro} 0x{size:X}u" in chromatix_text, f"{macro} changed"
    generator = (project / "tools" / "gen_chromatix_tables.py").read_text(encoding="utf-8")
    for digest in ("3872F6FA69432FCBAA0A551A3A3E67ACDE17FFDBB0B2208C03ED2D2987148D1A",
                   "2BF5A9492AC44B53C0CD9A7A05DB5CB34B33E03F06C40A68816F2D8B915ACDA2",
                   "C1A677823E8CBDCCB9590272239A989F1558807C87111135D6AF93C2F338A722"):
        assert digest in generator and digest in chromatix_text, "chromatix table hash not verified"
    for name, text in sources.items():
        includes = text.count('#include "lumia_chromatix_tables.h"')
        assert includes == (1 if name == "avsprobe.c" else 0), f"chromatix tables included in {name}"
    assert probe.count("LumiaAvsChromatix(In, InLen, Out, OutLen,") == 4
    for case, in_len, table, check in (
            ("0x09", "0x10", "g_LumiaChromatixMain, LUMIA_CHROMATIX_MAIN_SIZE, TRUE", True),
            ("0x06", "0x0C", "g_LumiaChromatixMain, LUMIA_CHROMATIX_MAIN_SIZE, TRUE", True),
            ("0x08", "0x10", "g_LumiaChromatixVfeCommon, LUMIA_CHROMATIX_VFE_COMMON_SIZE, FALSE", False),
            ("0x4D", "0x10", "g_LumiaChromatixCpp, LUMIA_CHROMATIX_CPP_SIZE, FALSE", False)):
        block = probe[probe.index(f"    case {case}:\n"):]
        block = block[:block.index("break;")]
        assert f"OutLen, {in_len},\n            {table}, &ret);" in block, f"chromatix case {case} changed"
    assert "    case 0x07:" not in probe and "    case 0x21:" not in probe, "0x07/0x21 must stay 0x14 like W10M"
    # v0.4.16 cmd 0x3C preview request: canned GET (0x28 zero bytes) and recorded SET, no hardware.
    assert "#define LUMIA_AVS_PREVIEW_REQ_SIZE 0x28" in header_text
    assert "    case 0x3C:\n        status = LumiaAvsPreviewRequest(context, In, InLen, Out, OutLen, &ret);" in probe
    preview = probe[probe.index("LumiaAvsPreviewRequest(\n"):]
    preview = preview[:preview.index("\n}\n")]
    assert "OutLen == LUMIA_AVS_PREVIEW_REQ_SIZE" in preview and "InLen == LUMIA_AVS_PREVIEW_REQ_SIZE" in preview
    assert "RtlZeroMemory(Out, LUMIA_AVS_PREVIEW_REQ_SIZE);" in preview
    for forbidden in ("REGISTER", "PlatformCommand", "Cci", "MmMapIoSpace"):
        assert forbidden not in preview, f"0x3C reply must be canned ({forbidden})"
    # v0.4.17 cmd 0x11 per-channel CSI table: one canned PIXEL record whose data rate comes from the
    # generated DCC header (link bit rate / bpp), exact 0x240 output, no input; 0x22 stays 0x14.
    dcc_text = generated.read_text(encoding="ascii")
    for macro in ("LUMIA_DCC_MODE_BITS_PER_PIXEL 10u", "LUMIA_DCC_MODE_LINK_MBPS ",
                  "LUMIA_DCC_MODE_PIX_RATE_PPS "):
        assert f"#define {macro}" in dcc_text, f"generated DCC header lacks {macro}"
    rate = int(re.search(r"#define LUMIA_DCC_MODE_PIX_RATE_PPS (\d+)u", dcc_text).group(1))
    link = int(re.search(r"#define LUMIA_DCC_MODE_LINK_MBPS (\d+)u", dcc_text).group(1))
    assert rate == link * 1000000 // 10 and 0 < rate <= 600000000, "cmd 0x11 pixel rate inconsistent"
    dcc_generator = (project / "tools" / "gen_dcc_tables.py").read_text(encoding="utf-8")
    assert "disagrees with PLL rate" in dcc_generator and "above the VFE0 600 MHz P-state" in dcc_generator
    assert "    case 0x11:\n        status = LumiaAvsChannelTable(context, In, InLen, Out, OutLen, &ret);" in probe
    assert "    case 0x22:" not in probe, "0x22 must stay 0x14 like W10M"
    channel = probe[probe.index("LumiaAvsChannelTable(\n"):]
    channel = channel[:channel.index("\n}\n")]
    assert "In != NULL || InLen != 0 || entry == NULL || OutLen != LUMIA_AVS_CHANNEL_TABLE_SIZE" in channel
    assert "RtlZeroMemory(entry, LUMIA_AVS_CHANNEL_TABLE_SIZE);" in channel
    # v0.5.4b: rate (link rate / bpp, no derate - NOT W10M as in v0.4.17) and size of the selected mode,
    # else the v0.5.4a1 fixed mode 4.
    for line in ("entry[0] = LUMIA_CSI_MUX_REAR_CSID;",
                 "entry[2] = selected ? config.ChannelRatePps : LUMIA_DCC_MODE_PIX_RATE_PPS;",
                 "entry[3] = LUMIA_AVS_CHANNEL_TYPE_PIXEL;", "entry[5] = selected ? mode.OutWidth : LUMIA_DCC_MODE_WIDTH;",
                 "entry[6] = selected ? mode.OutHeight : LUMIA_DCC_MODE_HEIGHT;"):
        assert line in channel, f"cmd 0x11 record field changed ({line})"
    assert not re.search(r"entry\[(9|[1-9]\d+)\]", channel), "cmd 0x11 must fill only entry 0"
    assert "#define LUMIA_AVS_CHANNEL_TABLE_SIZE  0x240u" in probe
    for forbidden in ("REGISTER", "PlatformCommand", "Cci", "MmMapIoSpace"):
        assert forbidden not in channel, f"0x11 reply must be canned ({forbidden})"
    assert re.findall(r"\bContext\b", channel) == ["Context", "Context"] and \
        "selected = LumiaAvsSelectedMode(Context, &mode, &config);" in channel, "0x11 reads only the selection"
    # v0.4.18: pixel csiDT = W10M 3; cmd 0x10 = {3, CSID}; cmd 0x17 = W10M {1,1,2,2}; cmd 0x16 =
    # W10M CAMIF window from the read-only SMIA++ frame format (frameformat.c).
    assert "entry[7] = LUMIA_AVS_CHANNEL_CSIDT_PIXEL;" in channel and "#define LUMIA_AVS_CHANNEL_CSIDT_PIXEL 3u" in probe
    for case, call in (("0x10", "LumiaAvsSensorInterface(Out, OutLen, &ret);"),
                       ("0x16", "LumiaAvsGeometry(context, Out, OutLen, &ret);"),
                       ("0x17", "LumiaAvsSync(Out, OutLen, &ret);")):
        dispatch = probe[probe.index("    switch (Command) {"):]   # v0.5.4b: capture-type switch has case 0x10
        block = dispatch[dispatch.index(f"    case {case}:"):]
        block = block[:block.index("break;")]
        assert f"status = {call}" in block, f"cmd {case} handler changed"
    for macro in ("LUMIA_AVS_SENSOR_IF_SIZE      0x08", "LUMIA_AVS_SENSOR_IF_MIPI      3u",
                  "LUMIA_AVS_GEOMETRY_SIZE       0x44", "LUMIA_AVS_SYNC_SIZE           0x38"):
        assert f"#define {macro}" in header_text, f"{macro} changed"
    sif = probe[probe.index("LumiaAvsSensorInterface(\n"):]
    sif = sif[:sif.index("\n}\n")]
    assert "fields[0] = LUMIA_AVS_SENSOR_IF_MIPI;" in sif and "fields[1] = LUMIA_CSI_MUX_REAR_CSID;" in sif
    sync = probe[probe.index("LumiaAvsSync(\n"):]
    sync = sync[:sync.index("\n}\n")]
    for line in ("fields[0] = 1;", "fields[1] = 1;", "fields[2] = 2;", "fields[3] = 2;"):
        assert line in sync, f"cmd 0x17 field changed ({line})"
    geometry = probe[probe.index("LumiaAvsGeometry(\n"):]
    geometry = geometry[:geometry.index("\n}\n")]
    assert "LumiaAvsZeroReply(Out, OutLen, LUMIA_AVS_GEOMETRY_SIZE, Ret)" in geometry
    win_sel = "haveWindow = LumiaFrameFormatWindow(Context, mode.OutWidth, mode.OutHeight, config.FrameLength,\n" \
              "            config.OpLineLength, window);"
    win_fix = "haveWindow = LumiaFrameFormatWindow(Context, LUMIA_DCC_MODE_WIDTH, LUMIA_DCC_MODE_HEIGHT,\n" \
              "            LUMIA_DCC_MODE_FRAME_LENGTH_LINES, LUMIA_DCC_MODE_LINE_LENGTH_PCK, window);"
    assert geometry.count(win_sel) == 1 and geometry.count(win_fix) == 1, "cmd 0x16 window sources changed"
    for forbidden in ("REGISTER", "PlatformCommand", "Cci", "MmMapIoSpace"):
        assert forbidden not in sif + sync + geometry, f"0x10/0x16/0x17 replies must be canned ({forbidden})"
    ff = sources["frameformat.c"]
    ff_code = re.sub(r"/\*.*?\*/", "", ff, flags=re.S)   # rules apply to code, not comments
    for forbidden in ("LumiaSensorCciWrite", "PlatformCommand", "WRITE_REGISTER", "READ_REGISTER",
                      "MmMapIoSpace", "LumiaSensorGpioWrite", "LumiaSensorCciOpen", "0x0101"):
        assert forbidden not in ff_code, f"frame-format read must stay read-only ({forbidden})"
    assert len(re.findall(r"\bLumiaSensorCciRead\s*\(", ff)) == 1, "frame format reads through one CCI read helper"
    for needle in ("LumiaFfRead(Context, SlaveAddress, 0x0041, 1, &subtype)",
                   "LumiaFfRead(Context, SlaveAddress, 0x0040, 1, &modelType)",
                   "(USHORT)((Index + 0x21) * 2)", "count == 4", "LumiaFfAdd(info, 0x18, count);                   /* W10M: +0x18 */",
                   "Window[6] = OutHeight + top;", "Window[7] = OutWidth + left;",
                   "Window[0] = FrameLength;", "Window[1] = LineLength;"):
        assert needle in ff, f"frame-format port changed ({needle})"
    assert "LumiaFrameFormatRead(Context, Context->Identity.ScanAddress);" in sensor
    assert "Context->Identity.Detected = TRUE;\n    /* v0.4.18" in sensor, "frame format must be read after detection"
    for macro in ("LUMIA_DCC_MODE_LINE_LENGTH_PCK 6024u", "LUMIA_DCC_MODE_FRAME_LENGTH_LINES 4106u"):
        assert f"#define {macro}" in dcc_text, f"generated DCC header lacks {macro}"
    # v0.4.19: cmd 0x16 tail (+0x20..+0x40: output, crop = VFE output clamp, scale) and cmd 0x15
    # frame interval, from the generated DCC mode values (VFE_OUTPUT_SIZE_CLAMP.md).
    for macro in ("LUMIA_DCC_MODE_CROP_WIDTH 5344u", "LUMIA_DCC_MODE_CROP_HEIGHT 3008u",
                  "LUMIA_DCC_MODE_SCALE_X_BITS 0x40000000u", "LUMIA_DCC_MODE_SCALE_Y_BITS 0x40000000u",
                  "LUMIA_DCC_MODE_FRAME_INTERVAL_US "):
        assert f"#define {macro}" in dcc_text, f"generated DCC header lacks {macro}"
    interval = int(re.search(r"#define LUMIA_DCC_MODE_FRAME_INTERVAL_US (\d+)u", dcc_text).group(1))
    assert abs(interval - round(4106 * 6024 / (rate / 1000.0 * 1000.0) * 1e6)) < 100, "frame interval inconsistent"
    tail = probe[probe.index("static const ULONG g_LumiaAvsGeometryTail[] = {"):]
    tail = tail[:tail.index("};")]
    # v0.4.21: ARM64 drops W10M +0x34/+0x38; scale floats at +0x34/+0x38 (rolloff FUN_1400dcca0),
    # sensor crop ratio 0 at +0x3C/+0x40 (FUN_14008e368) - VFE_OUTPUT_SIZE_CLAMP.md section 12.
    order = ["LUMIA_DCC_MODE_WIDTH,", "LUMIA_DCC_MODE_HEIGHT,", "0,", "LUMIA_DCC_MODE_CROP_WIDTH,",
             "LUMIA_DCC_MODE_CROP_HEIGHT,", "LUMIA_DCC_MODE_SCALE_X_BITS,", "LUMIA_DCC_MODE_SCALE_Y_BITS,", "0,", "0,"]
    entries = re.findall(r"^\s+([A-Z_0-9]+,|0,)", tail, flags=re.M)
    assert entries == order, f"cmd 0x16 tail changed: {entries}"
    assert "C_ASSERT(LUMIA_AVS_GEOMETRY_TAIL_OFFSET + sizeof(g_LumiaAvsGeometryTail) == LUMIA_AVS_GEOMETRY_SIZE);" in probe
    assert "RtlCopyMemory((PUCHAR)Out + LUMIA_AVS_GEOMETRY_TAIL_OFFSET, g_LumiaAvsGeometryTail," in geometry
    block = probe[probe.index("    case 0x15:"):]
    block = block[:block.index("break;")]
    assert "status = LumiaAvsOutputRate(context, Out, OutLen, &ret);" in block, "cmd 0x15 handler changed"
    rate15 = probe[probe.index("LumiaAvsOutputRate(\n"):]
    rate15 = rate15[:rate15.index("\n}\n")]
    assert "LumiaAvsZeroReply(Out, OutLen, LUMIA_AVS_OUTPUT_RATE_SIZE, Ret)" in rate15
    assert rate15.count("= LUMIA_DCC_MODE_FRAME_INTERVAL_US;") == 2 and "fields[2]" not in rate15
    # v0.5.1 (CPP_TEMPORAL_BF_AEC_SENSORINFO.md section 2.2): W10M ConfigResolution +0x0C = vt_pix_clk,
    # +0x10 = op_pix_clk (AEC PClk); +0x08 stays 0; filled only after the configured gate.
    assert rate15.count("fields[3] = LUMIA_DCC_MODE_VT_PIX_RATE_HZ;") == 1, "cmd 0x15 +0x0C must be vt_pix_clk"
    assert rate15.count("fields[4] = LUMIA_DCC_MODE_PIX_RATE_PPS;") == 1, "cmd 0x15 +0x10 must be op_pix_clk"
    assert len(re.findall(r"fields\[\d\]\s*=", rate15)) == 8, "cmd 0x15 writes changed"
    # v0.5.4b: selected mode = W10M +0x8D0 interval (the request; NOT W10M: the configured interval when
    # the request is 0), vt_pix_clk, op_pix_clk; else the fixed mode 4 lines below.
    sel15 = rate15[rate15.index("if (LumiaAvsSelectedMode(Context, &mode, &config)) {"):
                   rate15.index("fields[0] = LUMIA_DCC_MODE_FRAME_INTERVAL_US;")]
    assert re.findall(r"fields\[\d\] = [^;]+;", sel15) == [
        "fields[0] = LumiaAvsModeInterval(&config);", "fields[1] = fields[0];", "fields[3] = config.VtHz;",
        "fields[4] = config.OpHz;"], "selected 0x15 fields changed"
    assert rate15.index("if (!configured) {\n        return") < rate15.index("if (LumiaAvsSelectedMode(")
    assert "#define LUMIA_DCC_MODE_PIX_RATE_PPS 460800000u" in dcc_text, "op_pix_clk changed"
    assert "#define LUMIA_DCC_MODE_VT_PIX_RATE_HZ 460687500u" in dcc_text, "vt_pix_clk changed"
    assert "#define LUMIA_AVS_OUTPUT_RATE_SIZE    0x14" in header_text
    for forbidden in ("REGISTER", "PlatformCommand", "Cci", "MmMapIoSpace"):
        assert forbidden not in rate15, f"0x15 reply must be canned ({forbidden})"
    # v0.4.20: cmd 0x15/0x16 = W10M open-state zeros until the session's first cmd 0x3C SET; the
    # configured state is set ONLY by a successful 0x3C SET and cleared at cmd 0x00 open.
    assert probe.count("AvsSensorConfigured = TRUE;") == 1, "configured state set outside 0x3C SET"
    preview = probe[probe.index("LumiaAvsPreviewRequest(\n"):]
    preview = preview[:preview.index("\n}\n")]
    set_branch = preview[preview.index("InLen == LUMIA_AVS_PREVIEW_REQ_SIZE"):]
    assert "Context->AvsSensorConfigured = TRUE;" in set_branch, "0x3C SET must arm the configured state"
    assert "Context->AvsSensorConfigured = TRUE;" not in preview[:preview.index("InLen == LUMIA_AVS_PREVIEW_REQ_SIZE")]
    open_hook = probe[probe.index("    if (Command == 0x00) {"):]
    open_hook = open_hook[:open_hook.index("LumiaIspClockActivate(")]
    assert "context->AvsSensorConfigured = FALSE;" in open_hook, "cmd 0x00 open must clear the configured state"
    for name, text in (("0x16", geometry), ("0x15", rate15)):
        gate = text.index("configured = Context->AvsSensorConfigured;")
        assert text.index("LumiaAvsZeroReply(") < gate, f"cmd {name} must zero before the gate"
    assert "if (!configured) {\n        return LUMIA_AVS_STATUS_OK;\n    }" in rate15, "cmd 0x15 gate changed"
    # v0.5.4a1 (SENSOR_MODE_SELECTION.md 11.6): inside a session cmd 0x16 keeps the v0.4.20 zeros; outside
    # a session (boot detection) the gated reply adds ONLY the max still size (+0x2C/+0x30 = the crop size).
    g16 = "    if (!configured) {\n        if (detection) {\n            RtlCopyMemory((PUCHAR)Out + " \
          "LUMIA_AVS_GEOMETRY_MAX_STILL_OFFSET, g_LumiaAvsGeometryMaxStill,\n" \
          "                sizeof(g_LumiaAvsGeometryMaxStill));\n        }\n        return LUMIA_AVS_STATUS_OK;\n    }\n"
    assert geometry.count(g16) == 1, "cmd 0x16 gate changed"
    gated16 = geometry.index(g16)
    assert geometry.index("configured = Context->AvsSensorConfigured;") < gated16
    assert geometry.index("detection = (BOOLEAN)!Context->AvsSessionOpen;") < gated16
    assert geometry.count("RtlCopyMemory(") == 4, "cmd 0x16 copy sites changed"   # max still, tail, window x2
    assert gated16 < geometry.index("RtlCopyMemory((PUCHAR)Out + LUMIA_AVS_GEOMETRY_TAIL_OFFSET")
    assert gated16 < geometry.index("LumiaFrameFormatWindow(Context,")
    # v0.5.4b: with a selected mode the tail is that mode's (output, 0, sensor window, woi/out ratios, 0, 0).
    assert gated16 < geometry.index("selected = LumiaAvsSelectedMode(Context, &mode, &config);")
    tail_sel = geometry[geometry.index("if (selected) {"):geometry.index(win_sel)]
    assert re.findall(r"tail\[(\d)\] = ([^;]+);", tail_sel) == [
        ("0", "mode.OutWidth"), ("1", "mode.OutHeight"), ("2", "0"), ("3", "mode.WoiWidth"), ("4", "mode.WoiHeight"),
        ("5", "LumiaModesRatioBits(mode.WoiWidth, mode.OutWidth)"),
        ("6", "LumiaModesRatioBits(mode.WoiHeight, mode.OutHeight)"), ("7", "0"), ("8", "0")], "selected 0x16 tail changed"
    assert "#define LUMIA_AVS_GEOMETRY_MAX_STILL_OFFSET 0x2Cu" in probe
    ms = probe[probe.index("static const ULONG g_LumiaAvsGeometryMaxStill[] = {"):]
    ms = ms[:ms.index("};")]
    assert re.findall(r"^\s+([A-Z_0-9]+),", ms, flags=re.M) == ["LUMIA_DCC_MODE_CROP_WIDTH", "LUMIA_DCC_MODE_CROP_HEIGHT"], \
        "max still size must be the configured-state crop size"
    assert "C_ASSERT(LUMIA_AVS_GEOMETRY_MAX_STILL_OFFSET == LUMIA_AVS_GEOMETRY_TAIL_OFFSET + 3u * sizeof(ULONG));" in probe
    assert entries[3:5] == ["LUMIA_DCC_MODE_CROP_WIDTH,", "LUMIA_DCC_MODE_CROP_HEIGHT,"], "tail +0x2C/+0x30 changed"
    assert probe.count("AvsSessionOpen = TRUE;") == 1 and "context->AvsSessionOpen = TRUE;" in open_hook, \
        "session-open state must be set only at cmd 0x00 open"
    close_hook = probe[probe.index("    } else if (Command == 0x01) {"):]
    close_hook = close_hook[:close_hook.index("LumiaSensorSessionStreamStop(")]
    assert probe.count("AvsSessionOpen = FALSE;") == 1 and "context->AvsSessionOpen = FALSE;" in close_hook, \
        "session-open state must be cleared only at cmd 0x01 close"
    assert 'L"AvsGeometryDetectionServed"' in probe, "AvsGeometryDetectionServed not flushed to the registry"
    assert rate15.index("if (!configured) {\n        return") < rate15.index("fields[0] = LUMIA_DCC_MODE_FRAME_INTERVAL_US;")
    assert rate15.index("if (!configured) {\n        return") < rate15.index("fields[3] = LUMIA_DCC_MODE_VT_PIX_RATE_HZ;")
    assert rate15.index("if (!configured) {\n        return") < rate15.index("fields[4] = LUMIA_DCC_MODE_PIX_RATE_PPS;")
    # v0.4.22: cmd 0x1A = W10M open-state zeros, exactly 0x18 B, canned (SENSOR_CMD_1A_CHANNEL_GAIN.md).
    assert "#define LUMIA_AVS_CMD1A_SIZE          0x18" in header_text
    block = probe[probe.index("    case 0x1A:"):]
    block = block[:block.index("break;")]
    assert "status = LumiaAvsZeroReply(Out, OutLen, LUMIA_AVS_CMD1A_SIZE, &ret);" in block, "cmd 0x1A handler changed"
    assert probe.count("    case 0x1A:") == 1
    # v0.5.1: cmd 0x12 = W10M handle+0x2FC block from open (FUN_00402138 / FUN_00404790), exactly 0x24 B,
    # {1, 0, 0.0f x3, 0 [H], 0 x3}, not gated, canned (CPP_TEMPORAL_BF_AEC_SENSORINFO.md section 2).
    assert "#define LUMIA_AVS_CMD12_SIZE          0x24" in header_text
    assert probe.count("    case 0x12:") == 1
    block = probe[probe.index("    case 0x12:"):]
    block = block[:block.index("break;")]
    assert "status = LumiaAvsCmd12Reply(Out, OutLen, &ret);" in block, "cmd 0x12 handler changed"
    t12 = probe[probe.index("static const ULONG g_LumiaAvsCmd12[] = {"):]
    t12 = t12[:t12.index("};")]
    e12 = re.findall(r"^\s+(\d+),", t12, flags=re.M)
    assert e12 == ["1", "0", "0", "0", "0", "0", "0", "0", "0"], f"cmd 0x12 block changed: {e12}"
    assert "C_ASSERT(sizeof(g_LumiaAvsCmd12) == LUMIA_AVS_CMD12_SIZE);" in probe
    r12 = probe[probe.index("LumiaAvsCmd12Reply(\n"):]
    r12 = r12[:r12.index("\n}\n")]
    assert "LumiaAvsZeroReply(Out, OutLen, LUMIA_AVS_CMD12_SIZE, Ret)" in r12
    assert r12.index("LumiaAvsZeroReply(") < r12.index("RtlCopyMemory(Out, g_LumiaAvsCmd12, sizeof(g_LumiaAvsCmd12));")
    for forbidden in ("REGISTER", "PlatformCommand", "Cci", "MmMapIoSpace", "AvsSensorConfigured"):
        assert forbidden not in r12, f"0x12 reply must be canned and ungated ({forbidden})"
    # v0.4.23: cmd 0x0E future sensor resolution = W10M FUN_004038a8 current-mode record (mode 4), exact
    # 0x14/0x38 sizes, canned (SENSOR_CMD_0E_ZOOM.md). v0.5.2: served FROM OPEN, not gated on the 0x3C SET
    # (W10M open fills the mode table; CAECBracketing::Config needs it at AEC init - AEC_SENSOR_CONFIG_CHECK.md).
    for macro in ("LUMIA_AVS_FUTURE_RES_IN_SIZE  0x14", "LUMIA_AVS_FUTURE_RES_OUT_SIZE 0x38"):
        assert f"#define {macro}" in header_text, f"{macro} changed"
    assert "#define LUMIA_DCC_MODE_VT_PIX_RATE_HZ " in dcc_text, "generated DCC header lacks VT_PIX_RATE_HZ"
    block = probe[probe.index("    case 0x0E:"):]
    block = block[:block.index("break;")]
    assert "status = LumiaAvsFutureResolution(context, In, InLen, Out, OutLen, &ret);" in block, "cmd 0x0E handler changed"
    fut = probe[probe.index("static const ULONG g_LumiaAvsFutureResolution[] = {"):]
    fut = fut[:fut.index("};")]
    fut_entries = re.findall(r"^\s+([A-Z_0-9]+,|0,)", fut, flags=re.M)
    assert fut_entries == ["0,", "0,", "LUMIA_DCC_MODE_FRAME_LENGTH_LINES,", "LUMIA_DCC_MODE_LINE_LENGTH_PCK,",
                           "LUMIA_DCC_MODE_WIDTH,", "LUMIA_DCC_MODE_HEIGHT,", "LUMIA_DCC_MODE_SCALE_X_BITS,",
                           "LUMIA_DCC_MODE_SCALE_Y_BITS,", "LUMIA_DCC_MODE_VT_PIX_RATE_HZ,",
                           "LUMIA_DCC_MODE_FRAME_INTERVAL_US,", "LUMIA_DCC_MODE_FRAME_INTERVAL_US,", "0,", "0,", "0,"], \
        f"cmd 0x0E record changed: {fut_entries}"
    assert "C_ASSERT(sizeof(g_LumiaAvsFutureResolution) == LUMIA_AVS_FUTURE_RES_OUT_SIZE);" in probe
    futfn = probe[probe.index("LumiaAvsFutureResolution(\n"):]
    futfn = futfn[:futfn.index("\n}\n")]
    assert "InLen != LUMIA_AVS_FUTURE_RES_IN_SIZE || OutLen != LUMIA_AVS_FUTURE_RES_OUT_SIZE" in futfn
    # v0.5.4b: the record is the selected mode's, else the fixed mode 4 table above; never gated on the
    # configured state (v0.5.2); a pending 0x3C SET is completed here only while the sensor is stopped.
    fut_copy = "            RtlCopyMemory(Out, g_LumiaAvsFutureResolution, LUMIA_AVS_FUTURE_RES_OUT_SIZE);\n"
    assert futfn.count(fut_copy) == 1, "cmd 0x0E must copy the fixed record exactly once"
    assert "        if (!LumiaAvsSelectedMode(Context, &mode, &config)) {\n" + fut_copy + \
        "            return LUMIA_AVS_STATUS_OK;\n        }\n" in futfn, "0x0E fixed record only without a selection"
    assert futfn.index("return LUMIA_AVS_STATUS_BAD_SIZE;") < futfn.index(fut_copy), "0x0E copy before the size check"
    fut_body = futfn.split("return LUMIA_AVS_STATUS_BAD_SIZE;", 1)[1]
    assert fut_body.count("AvsSensorConfigured") == 1 and \
        "if (Context->AvsSensorConfigured) {\n            ++Context->AvsFutureResAfterSet;" in fut_body, \
        "0x0E reads the configured state for telemetry only"
    assert "RtlCopyMemory(Context->AvsFutureResRequest, In, LUMIA_AVS_FUTURE_RES_IN_SIZE);" in fut_body
    assert "++Context->AvsFutureResBeforeSet;" in fut_body and "++Context->AvsFutureResAfterSet;" in fut_body
    assert fut_body.count("return ") == 2 and fut_body.rstrip().endswith("return LUMIA_AVS_STATUS_OK;"), \
        "0x0E returns OK after the fixed or the selected record"
    assert fut_body.index("RtlZeroMemory(record, LUMIA_AVS_FUTURE_RES_OUT_SIZE);") < fut_body.index("record[2] =")
    assert re.findall(r"record\[(\d+)\] = ([^;]+);", fut_body) == [
        ("2", "config.FrameLength"), ("3", "config.OpLineLength"), ("4", "mode.OutWidth"), ("5", "mode.OutHeight"),
        ("6", "LumiaModesRatioBits(mode.WoiWidth, mode.OutWidth)"),
        ("7", "LumiaModesRatioBits(mode.WoiHeight, mode.OutHeight)"), ("8", "config.VtHz"),
        ("9", "LumiaAvsModeInterval(&config)"), ("10", "record[9]")], "selected 0x0E record changed"
    pend = fut_body[fut_body.index("if (Context->ModePending && request[0] != 0 && request[1] != 0) {"):
                    fut_body.index("WdfSpinLockRelease(Context->AvsLock);")]
    assert pend.index("if (streaming) {\n                ++Context->ModePendingWhileStreaming;") < \
        pend.index("(void)LumiaAvsSelectModeLocked(Context, Context->ModePendingOpMode, request[0], request[1],\n"
                   "                    request[4], FALSE);"), "0x0E completes a pending SET only while stopped"
    assert "LumiaSensorSessionStream" not in futfn, "a stream is never started or stopped from cmd 0x0E"
    for forbidden in ("REGISTER", "PlatformCommand", "Cci", "MmMapIoSpace", "AvsFutureResGated", "AvsFutureResServed"):
        assert forbidden not in futfn, f"0x0E reply must be canned and ungated ({forbidden})"
    for name in ("AvsFutureResBeforeSet", "AvsFutureResAfterSet"):
        assert f'L"{name}"' in probe, f"{name} not flushed to the registry"
    helper = probe[probe.index("LumiaAvsChromatix(\n"):]
    helper = helper[:helper.index("\n}\n")]
    assert "InLen != ExpectedInLen || OutLen != Size" in helper and "request[8] != Table[0]" in helper
    assert helper.index("return LUMIA_AVS_STATUS_BAD_SIZE;") < helper.index("RtlCopyMemory(Out, Table, Size);")
    # v0.5.3 image orientation (CAMERA_ORIENTATION.md): W10M FlipMirror == 1 -> rotation 3, bits swapped
    # into 0x0101 (FUN_00408528 / FUN_00407554 / FUN_00411064); written once per session start, after the
    # mode block and before stream-on; cmd 0x14 Bayer format = W10M FUN_00406b20 table.
    start = stream[stream.index("LumiaSensorSessionStreamStart(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context"):]
    start = start[:start.index("\n}\n")]
    orient = "LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 5, 0x0101, 1, &orientation)"
    assert start.count(orient) == 1, "0x0101 must be written exactly once per session start"
    assert start.index("LumiaStreamApplyTable(Context, LUMIA_TABLE_MODE, modeWrites, modeCount)") < \
        start.index(orient) < start.index("0x0100, 1, &one)"), \
        "0x0101 must follow the mode block and precede stream-on"
    assert "UCHAR orientation = (UCHAR)(Context->ImageOrientation & 3u);" in start
    stream_code = re.sub(r"/\*.*?\*/", "", stream, flags=re.S)
    start_code = re.sub(r"/\*.*?\*/", "", start, flags=re.S)
    assert stream_code.count("0x0101") == start_code.count("0x0101") == 2, \
        "0x0101 may only be written (and read back) in the session start"
    cfg = stream[stream.index("LumiaSensorReadOrientationConfig(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context"):]
    cfg = cfg[:cfg.index("\n}\n")]
    for needle in ("ULONG flipMirror = 1;", 'RtlInitUnicodeString(&name, L"FlipMirror");',
                   "rotation = (flipMirror == 1) ? 3u : 0u;",
                   "Context->ImageOrientation = ((rotation & 1u) << 1) | ((rotation & 2u) >> 1);"):
        assert needle in cfg, f"orientation config changed ({needle})"
    for forbidden in ("WdfRegistryAssign", "KEY_WRITE", "LumiaStreamWrite", "Cci"):
        assert forbidden not in cfg, f"orientation config must only read the registry ({forbidden})"
    bayer = stream[stream.index("LumiaSensorBayerFormat(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context"):]
    bayer = bayer[:bayer.index("\n}\n")]
    assert "static const ULONG map[4] = { 3, 4, 2, 1 };" in bayer
    assert "map[((ULONG)Context->Identity.PixelOrder ^ Context->ImageOrientation) & 3u]" in bayer
    fmt = probe[probe.index("LumiaAvsOutputFormat(\n"):]
    fmt = fmt[:fmt.index("\n}\n")]
    assert "fields[0] = LumiaSensorBayerFormat(Context);" in fmt and "PixelOrder & 3) + 1" not in fmt
    assert sensor.index("LumiaSensorReadOrientationConfig(context);") < sensor.index("LumiaAvsProbeConsumeArm(context)")
    for name in ("FlipMirror", "ImageOrientation", "SessionOrientationReadback", "BayerFormat"):
        assert f'L"{name}"' in sources["csi.c"], f"{name} not flushed to the registry"
    # v0.5.3 flash fix (CAMERA_ORIENTATION.md): the W10M flash drivers own platform GPIO indices 6/7
    # (qccamflash8994 FUN_0040e6e8, qccamflashtertiary8994 FUN_0040dae8 -> 0x232017). The AVS session
    # must skip them by default; the boot detection sweep is unchanged.
    assert "#define LUMIA_SENSOR_FLASH_GPIO_MASK                      ((1u << 6) | (1u << 7))" in header_text
    assert "(((1u << LUMIA_SENSOR_GPIO_COUNT) - 1u) & ~LUMIA_SENSOR_FLASH_GPIO_MASK)" in header_text
    power_up = sensor[sensor.index("LumiaSensorSessionPowerUp(\n    PLUMIA_SENSOR_DEVICE_CONTEXT Context"):]
    power_up = power_up[:power_up.index("\n}\n")]
    power_up_code = re.sub(r"/\*.*?\*/", "", power_up, flags=re.S)
    assert power_up_code.count("LumiaSensorGpioWrite(") == 1, "session power-up must have one GPIO write site"
    assert power_up_code.index("(Context->SessionGpioMask & (1u << gpio)) == 0") < \
        power_up_code.index("LumiaSensorGpioWrite(Context, gpio, 1)"), "session GPIO writes must be masked"
    mask_reader = sensor[sensor.index("LumiaSensorReadSessionGpioMask(\n    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context"):]
    mask_reader = mask_reader[:mask_reader.index("\n}\n")]
    assert "ULONG mask = LUMIA_SENSOR_SESSION_GPIO_MASK_DEFAULT;" in mask_reader
    assert 'RtlInitUnicodeString(&name, L"SessionGpioMask");' in mask_reader
    for forbidden in ("WdfRegistryAssign", "KEY_WRITE", "GpioWrite", "Cci"):
        assert forbidden not in mask_reader, f"GPIO mask reader must only read the registry ({forbidden})"
    assert sensor.index("LumiaSensorReadSessionGpioMask(context);") < sensor.index("LumiaAvsProbeConsumeArm(context)")
    for name in ("SessionGpioMask", "SessionGpioMaskReadStatus"):
        assert f'L"{name}"' in sources["csi.c"], f"{name} not flushed to the registry"
    # v0.5.4a READ-ONLY static information (SENSOR_MODE_SELECTION.md Q1/Q2): the W10M
    # read_static_information register set (FUN_0040f1a8 -> FUN_0040f93c) + 0x00C0.. descriptors.
    # Detection only: one CCI read site, no write, rear only, called after the frame-format read.
    static_rd = sensor[sensor.index("LumiaSensorStaticRead(\n    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context"):]
    static_rd = static_rd[:static_rd.index("\n}\n")]
    static_fn = sensor[sensor.index("LumiaSensorReadStaticInfo(\n    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context"):]
    static_fn = static_fn[:static_fn.index("\n}\n")]
    assert len(re.findall(r"\bLumiaSensorCciRead\s*\(", static_rd)) == 1
    for forbidden in ("LumiaSensorCciWrite", "PlatformCommand", "GpioWrite", "WRITE_REGISTER", "KeDelay"):
        assert forbidden not in static_rd + static_fn, f"static-info read must be read-only ({forbidden})"
    assert "Context->Role != LumiaSensorRear || !Context->Identity.Detected" in static_fn
    table = sensor[sensor.index("g_StaticInfoReads[] = {"):]
    table = table[:table.index("};")]
    regs = [int(r, 16) for r in re.findall(r"\{ (0x[0-9A-F]{4}), [12] \}", table)]
    w10m = {0x1120, 0x1122, 0x1124, 0x1128, 0x112C, 0x1130, 0x1134, 0x1136, 0x1138, 0x1139, 0x1140, 0x1142,
            0x1144, 0x1146, 0x1148, 0x114A, 0x1160, 0x1162, 0x1164, 0x1168, 0x116C, 0x116E, 0x1170, 0x1174,
            0x1180, 0x1182, 0x1184, 0x1186, 0x1188, 0x118A, 0x118C, 0x118E, 0x1700, 0x1702, 0x1704, 0x1706,
            0x1708, 0x1B04, 0x1A00}
    assert w10m <= set(regs), f"missing W10M static registers: {sorted(hex(r) for r in w10m - set(regs))}"
    assert set(regs) - w10m == {0x1126, 0x112A, 0x112E, 0x1132, 0x1166, 0x116A, 0x1172, 0x1176}, "only u32 low halves extra"
    assert sensor.index("LumiaFrameFormatRead(Context, Context->Identity.ScanAddress);") < sensor.index("LumiaSensorReadStaticInfo(Context, Context->Identity.ScanAddress);")
    for name in ("StaticInfoStatus", "StaticInfo1120", "StaticInfo1700", "DataFormat00C0", "VtLanes", "MinFll",
                 "MinFrameBlank", "BinMinFll", "BinMinLineBlank"):
        assert f'L"{name}"' in sensor, f"{name} not published under Detection"
    # v0.5.4b Phase 1 mode table (modes.c, V054B_MODE_SWITCH_PLAN.md section 4 steps 1-3): pure
    # computation, integer-only float32 (no FPU types), built at detection right after the static-info
    # read, rear only, with the interim RAW10-only set labelled NOT W10M. Steps 4-10 use it for requests
    # (rules after the Detection names below).
    modes = sources["modes.c"]
    for forbidden in ("LumiaSensorCciWrite", "LumiaSensorCciRead", "PlatformCommand", "WRITE_REGISTER",
                      "READ_REGISTER", "MmMapIoSpace", "KeDelay", "ExAllocatePool", "WdfRegistry"):
        assert forbidden not in modes, f"modes.c must be computation only ({forbidden})"
    hook = modes.rindex("#ifdef LUMIA_MODES_USER_TEST\n/* PC test hook only")
    modes_code = re.sub(r"/\*.*?\*/|//[^\n]*", "", modes[:hook], flags=re.S)
    assert "LumiaModesTestF32" not in modes_code, "the float test hook must stay inside the user-test #ifdef"
    assert not re.search(r"\b(float|double)\b", modes_code), "modes.c must not use FPU types in the driver build"
    for fn in ("FUN_00411f7c", "FUN_004128cc", "FUN_00406b20", "FUN_00406a58", "FUN_004068bc", "FUN_004049a4",
               "FUN_00404de4"):
        assert fn in modes or fn in (project / "include" / "lumia_modes.h").read_text(encoding="ascii"), \
            f"modes provenance {fn} missing"
    build_fn = sensor[sensor.index("LumiaSensorBuildModeTable(\n    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context"):]
    build_fn = build_fn[:build_fn.index("\n}\n")]
    assert "Context->Role != LumiaSensorRear || !Context->Identity.Detected" in build_fn
    assert "!NT_SUCCESS(Context->StaticInfoStatus)" in build_fn, "mode table needs a complete static-info read"
    assert "limits.Raw10Only = TRUE;        /* NOT W10M" in build_fn
    assert "limits.DpcmSupported = FALSE;   /* NOT W10M" in build_fn
    for forbidden in ("LumiaSensorCciWrite", "LumiaSensorCciRead", "PlatformCommand"):
        assert forbidden not in build_fn, f"mode-table build must not access hardware ({forbidden})"
    assert sensor.index("LumiaSensorReadStaticInfo(Context, Context->Identity.ScanAddress);") < \
        sensor.index("LumiaSensorBuildModeTable(Context);")
    for name in ("ModeTableStatus", "ModeTableCount", "ModeTableHqVideo", "ModeTableDcc", "ModeTableOrder",
                 "ModeTableOps", "ModeTableFps100"):
        assert f'L"{name}"' in sensor, f"{name} not published under Detection"
    assert 'L"ModeTableLimits"' in sensor, "ModeTableLimits not published under Detection"
    assert build_fn.index("limits.ExtraColumns = Context->FrameFormatSumColumns;") < \
        build_fn.index("Context->ModeTableLimits = limits;") < build_fn.index("LumiaModesBuildFromDcc("), \
        "configure limits (sensor info +0x168/+0x16A) must be saved before the build"
    assert "if (Context->FrameFormatValid == 1 && NT_SUCCESS(Context->FrameFormatStatus)) {" in build_fn
    # v0.5.4b Phase 1 steps 4-10 (V054B_MODE_SWITCH_PLAN.md section 4): the table answers requests.
    # Selection only in avsprobe.c (W10M ConfigResolution) under AvsLock; stream.c takes only the selected
    # DCC block and lengths, csi.c only the settle, frameformat.c only the sizes it is given.
    for fn in ("FUN_0040ae9c", "FUN_00407544", "FUN_0040c5b0", "FUN_00407bc8", "FUN_00403a10"):
        assert fn in modes, f"configure provenance {fn} missing"
    for label in ("NOT W10M: the exposure clause", "NOT W10M: the derate is not applied",
                  "c->Status = LUMIA_CONFIG_TRAP;   /* NOT W10M"):
        assert label in modes, f"modes.c deviation label missing ({label})"
    for name in ("stream.c", "csi.c", "frameformat.c"):
        code = re.sub(r"/\*.*?\*/", "", sources[name], flags=re.S)
        for forbidden in ("LumiaModesFind", "LumiaModesConfigure", "LumiaModesBuild", "LumiaModesSetCurrent",
                          "ModeTable", "->ModeConfig", "->ModeSelected", "->ModePending"):
            assert forbidden not in code, f"{name}: mode selection belongs to avsprobe.c ({forbidden})"
    probe_code = re.sub(r"/\*.*?\*/", "", probe, flags=re.S)
    sel_fn = _body(probe, "LumiaAvsSelectModeLocked(\n")
    for call in ("LumiaModesFind(&Context->ModeTable, &Context->ModeRequest, &Context->ModeResult);",
                 "LumiaModesConfigure(&Context->ModeTable, Context->ModeResult.Wrapper, OpMode, IntervalUs, FALSE, &config);",
                 "LumiaModesSetCurrent(&Context->ModeTable, Context->ModeResult.Wrapper, Streaming);",
                 "Context->ModeRequest.ZoomBits = LUMIA_F32_ZERO;", "Context->ModeSelected = TRUE;"):
        assert sel_fn.count(call) == 1, f"mode selection changed ({call})"
    for fn in ("LumiaModesFind(", "LumiaModesConfigure(", "LumiaModesSetCurrent(", "ModeSelected = TRUE;"):
        assert probe_code.count(fn) == 1, f"avsprobe.c: {fn} outside LumiaAvsSelectModeLocked"
    assert sel_fn.index("if (Context->ModeResult.Status != LUMIA_FIND_OK) {") < sel_fn.index("LumiaModesConfigure(")
    assert sel_fn.index("if (config.Status != LUMIA_CONFIG_OK) {") < sel_fn.index("Context->ModeConfig = config;")
    assert sel_fn.count("Context->ModeSelected = FALSE;\n        return FALSE;") == 2, \
        "a failed Find/Configure must drop the selection (fixed mode 4 fallback)"
    n_locked = _under_avs_lock(probe_code, r"\b(?:LumiaAvsSelectModeLocked|LumiaAvsConfigResolutionLocked|"
                                           r"LumiaModesBuildFromDcc)\((?!\n)")
    assert n_locked == 4, f"locked mode-selection call sites changed ({n_locked})"
    cr_fn = _body(probe, "LumiaAvsConfigResolutionLocked(\n")
    for needle in ("ULONG opMode = LumiaAvsOpModeFromCaptureType(request[2]);",
                   "if (request[0] == 0 || request[1] == 0) {\n        Context->ModePending = TRUE;",
                   "return LumiaAvsSelectModeLocked(Context, opMode, request[0], request[1], request[7], Streaming);"):
        assert needle in cr_fn, f"cmd 0x3C ConfigResolution changed ({needle})"
    assert cr_fn.index("Context->ModeTable.Count == 0") < cr_fn.index("if (opMode == 0) {") < \
        cr_fn.index("request[0] == 0 || request[1] == 0")
    cap = _body(probe, "LumiaAvsOpModeFromCaptureType(\n")
    assert re.sub(r"\s+", " ", cap[cap.index("switch"):]).strip() == (
        "switch (CaptureType) { case 1: return LUMIA_OPMODE_PREVIEW; case 2: case 4: case 8: case 0x10: "
        "return LUMIA_OPMODE_STILL; default: return 0; }"), "capture type -> op mode mapping changed"
    preview = _body(probe, "LumiaAvsPreviewRequest(\n")
    set_branch = preview[preview.index("InLen == LUMIA_AVS_PREVIEW_REQ_SIZE"):]
    order = [set_branch.index(x) for x in (
        "WdfSpinLockAcquire(Context->AvsLock);", "selected = LumiaAvsConfigResolutionLocked(Context, streaming);",
        "WdfSpinLockRelease(Context->AvsLock);", "if (selected && KeGetCurrentIrql() == PASSIVE_LEVEL) {",
        "WdfWaitLockAcquire(Context->SessionLock, NULL);", "LumiaSensorSessionStreamStop(Context);",
        "WdfWaitLockRelease(Context->SessionLock);")]
    assert order == sorted(order), "a selecting 0x3C SET stops a running stream only outside AvsLock, at PASSIVE"
    assert "LumiaSensorSessionStreamStart" not in preview, "the 0x3C SET never starts a stream"
    assert "context->ModeSelected = FALSE;\n        context->ModePending = FALSE;" in open_hook
    assert open_hook.index("if (NT_SUCCESS(context->ModeTableStatus)) {") < \
        open_hook.index("(void)LumiaModesBuildFromDcc(&context->ModeTable, &limits);"), "cmd 0x00 open rebuilds the table"
    for label in ("zoom 0.0f (cmd 0x3D)", "keep the current selection, and take W/H/interval from the next cmd 0x0E",
                  "and the answers are the v0.5.4a1 fixed mode 4 again. NOT W10M.",
                  "A 0 request would answer 0; NOT W10M", "ARM64 adaptation, NOT W10M (W10M ignores the request)."):
        assert label in probe, f"avsprobe.c deviation label missing ({label})"
    for name in ("ModeSelected", "ModeSelectedDcc", "ModeCounts", "ModeRequest", "ModeResult", "ModeConfig"):
        assert f'L"{name}"' in probe, f"{name} not flushed to the registry"
    for name in ("SessionDccMode", "SessionModeSelected", "SessionSettleCount", "SessionLineLengthWritten",
                 "SessionFrameLengthWritten", "SessionLineLengthReadback", "SessionFrameLengthReadback",
                 "SessionCoarseReadback"):
        assert f'L"{name}"' in sources["csi.c"], f"{name} not flushed to the registry"
    # The fallback is the selected path's block 4: the generated g_LumiaDccMode and g_LumiaDccBlock04 match.
    def _dcc_array(name):
        body = dcc_text[dcc_text.index(f"static const LUMIA_DCC_WRITE {name}[] = {{"):]
        return body[body.index("{\n"):body.index("};")]
    assert "#define LUMIA_DCC_MODE_NUMBER 4u" in dcc_text
    assert _dcc_array("g_LumiaDccMode") == _dcc_array("g_LumiaDccBlock04"), "fixed mode 4 differs from DCC block 4"
    # v0.2.17.0 adds a READ-ONLY MMCC mclk register probe: MMIO may be mapped, but
    # the mapping must only be read (never written) and must be unmapped. No sensor
    # register writes and no camera-clock writes are performed.
    if "MmMapIoSpace" in source:
        assert "MmUnmapIoSpace" in source, "mapped MMIO must be unmapped"
        assert not re.search(r"\bpage\s*\[[^\]]*\]\s*=[^=]", source), "MMIO page is written"
        assert not re.search(r"\*\s*page\s*=[^=]", source), "MMIO page is written"
    assert "LUMIA_CAMERA_COMMAND_CCI_READ," in source
    assert "WdfDeviceInitSetPnpPowerEventCallbacks" in source
    assert "pnpCallbacks.EvtDeviceD0Entry = LumiaSensorEvtD0Entry" in source
    assert "pnpCallbacks.EvtDevicePrepareHardware = LumiaSensorEvtPrepareHardware" in source

    print(f"PASS: {package}")
    print("Verified hashes, ARM64/Native PE, sensor IDs, and gated CCI-write source constraints.")
    print("No sensor detection or camera functionality was tested by this static check.")


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("Usage: verify_sensor_package.py PACKAGE_DIRECTORY")
    main(sys.argv[1])
