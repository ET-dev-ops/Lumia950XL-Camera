# Rear CSI receiver (CSID0 + CSIPHY0): register-level programming spec

Date: 2026-12-02. Source: W10M `qccamrearsensor_primarySMIApp8994.arm.sys` (ARM32).
- Decompile: `reports/ghidra/targeted/qccamrearsensor_primarySMIApp8994.arm.sys/camif/all-decompiled.txt`.
- Exports and assembly: `…/csi/` (`0041ddd4`, `0041e8b4`, `0041d958`, `0041da00`, `0041da98`, `0041dae8`, `0041db54`, `0041dbe8`, `0041ed44`, `0041ee08`).

This builds on `REAR_SENSOR_CSI_PROGRAMMING.md` (2026-11-30): independently re-decoded, all values agree, and gaps are closed. Labels: `[V]` decoded from the binary (assembly checked where the decompile was ambiguous). `[DCC]` from the module's DCC mode data (`drivers/camera/build/generated/lumia_dcc_tables.h`). `[H]` hypothesis. `[S]` public documentation, used only as a cross-check.

## 1. Register blocks `[V]`

`EvtDevicePrepareHardware` (`FUN_0083d220`) maps the device's translated `CmResourceTypeMemory` resources in order:

| Order | Global | Use | CAMS (`ACPI\QCOM2434`, our device) |
|---|---|---|---|
| 1st | `*(0x832060)` | **CSID** base (`FUN_0041d958`, `FUN_0041ddd4`, `FUN_0041ee08`) | **0xFDA08000**, length 0x3FF |
| 2nd | `*(0x832064)` | **CSIPHY** base (`FUN_0041dae8`, `FUN_0041e8b4`, `FUN_0041ed44`) | **0xFDA0AC00**, length 0x3FF |

All accesses are 32-bit word stores and loads. Rear = CSID instance 0, PHY index 0 (`min(csid, 2)`; no combo mode).

## 2. When the hardware is touched `[V]`

- **Not at open, not at configure.**
  - Open (cmd 0x00) only allocates the 0x1F8-byte CSI properties block and fills shadow defaults.
  - Configure (`ConfigResolution` `FUN_00403a10`) only computes the properties block: lanes, settle count, channel records.
- **Start (cmd 0x02 → `FUN_00403044`):** CSI start (`FUN_0041ddd4`) **before** the sensor stream-on.
- **Stop (cmd 0x03 → `FUN_0040323c`):** sensor stream-off, **1000 µs**, then CSI stop (`FUN_0041ed44`).
- **On ARM64 `[HW]`:** the AVS sends none of the PHY-config commands 0x4F/0x50/0x51/0x52 (probe command counts, 2026-12-02), so the W10M defaults apply: no lane map, PHY 0, default (non-combo) mode.

## 3. Start sequence, in the original's order `[V]`

### 3.1 CSID (base 0xFDA08000)

| # | Offset | Value | Origin |
|---|---|---|---|
| 1 | +0x0C | `0xFFFFFFFF` | reset (`FUN_0041d958`) |
| 2 | — | wait ≥ 1 µs (`FUN_0041fa84(1)`) | |
| 3 | +0x0C | `1` | |
| 4 | +0x04 | `(lanes-1) \| dl0<<4 \| dl1<<8 \| dl2<<12 \| dl3<<16`. No lane map: dl = 0, 2, 3, 4, so **4 lanes = `0x00043203`** | `FUN_0041da00` |
| 5 | +0x08 | `(phy << 17) \| 0x1000F` = **`0x0001000F`** | constant + PHY 0 |
| 6–9 | +0x10, +0x14, +0x18, +0x1C | VC0..VC3 CID→DT LUT: byte k = data type of channel record k in that VC group | properties `+0x44…` |
| 10–25 | +0x20 … +0x5C | CID 0..15 config: `(dec << 4) \| (mode==1\|3) << 1 \| (mode==2\|3)` | `FUN_0041da98(record)` |

### 3.2 CSIPHY (base 0xFDA0AC00), `FUN_0041e8b4`

| # | Offset | Value | Origin |
|---|---|---|---|
| 1 | +0x140 | `1` | reset (`FUN_0041dae8`, default mode) |
| 2 | — | wait ≥ 1 µs | |
| 3 | +0x140 | `0` | |
| 4 | +0x028 | `0` | lane-config inputs zeroed in default mode |
| 5 | +0x068, +0x0A8, +0x0E8, +0x128 | **`0x04`, `0x28`, `0x18`, `0x08`** | `FUN_0041db54(1..4, default)` |
| 6 | +0x000, +0x004, +0x008, +0x00C, +0x010 | `0`, `0x3F`, **settle**, `0xFF`, `0x22` | lane group 0 |
| 7 | +0x040 … +0x050 | same five values | lane group 1 |
| 8 | +0x080 … +0x090 | same | lane group 2 |
| 9 | +0x0C0 … +0x0D0 | same | lane group 3 |
| 10 | +0x100 … +0x110 | same | lane group 4 |
| 11 | +0x144 | `enable \| lane bits`, from `FUN_0041dbe8(lanes, laneMap=0, …, default, 1, 1)`. **4 lanes = `0x3F`** (2 = 0x0F, 1 = 0x07) | |
| 12 | +0x1EC | `1` | |
| 13 | +0x01C, +0x05C, +0x09C, +0x0DC, +0x11C | `0x17` | |

### 3.3 After the sensor stream-on (`FUN_0041ee08`)

| Register | Value |
|---|---|
| CSID +0x60 | `0xFFFFFFFF` (status clear) |
| CSIPHY +0x18C…+0x1A8 | read for diagnostics only |
| **CSIPHY +0x164** | **`1`** (assembly `0x41f166/0x41f168` on the PHY-0 path; base from slot 1; the decompiler's slot-4 reading is wrong) |

## 4. Stop sequence `[V]`

After the sensor stream-off and 1000 µs, in `FUN_0041ed44` (default mode, `props[500] == 0`):

| # | Register | Value |
|---|---|---|
| 1 | CSIPHY +0x140 | `1`, then wait ≥ 1 µs, then `0` (`FUN_0041dae8`) |
| 2 | CSIPHY +0x144 | `FUN_0041dbe8(…, enable=0, last=props[500]=0)` = **`0`** (lanes off) |

The CSID is not touched at stop; the next start resets it.

## 5. Inputs for our mode 4 (2672×1504 RAW10)

| Input | Value | Evidence |
|---|---|---|
| Lanes | **4** | `[DCC]` `LUMIA_DCC_MODE_LANES`, sensor reg `0x0114 = 3` |
| Data type | **0x2B** (RAW10) | `[DCC]` CSI format 0x0A0A; W10M ch0 DT `+0x11C = 0x2B` `[V]` |
| Lane rate / DDR clock | 4608 Mbps ÷ 4 = 1152 Mbps per lane, so **DDR 576 MHz** | `[DCC]` `0x0820 = 4608`; the W10M DDRClk formula gives the same `[V]` |
| **PHY settle count** | `((4e9/576e6 + 100) × 200e6)/1e9 + 0.5` → **21** | formula `[V]`. The 200 MHz PHY-timer branch is always taken in this build (`FUN_0041fb14` never returns 10/11) `[V]`. That the actual PHY-timer clock is 200 MHz on our phone is `[H]`. |
| Lane map / PHY mode | none / default | `[HW]` no 0x50/0x51 from the AVS |
| CID 0 (image) | VC0 LUT byte0 = **0x2B**; CID0 cfg = (`+0x124` = 2) << 4 \| (`+0x128` = 2 → bit0) = **`0x21`** | `[V]` (W10M ch0 record) |
| CID 1 (top embedded) | DT **0x12**; cfg = 2<<4 \| bit1 = **`0x22`** | `[V]` fields; **its VC is not set by `FUN_00407bc8`, so the record default (0) is `[H]`** |
| CID 2 (bottom embedded, module 0xEACA) | DT **0x36**; cfg **`0x22`** | same; VC `[H]` |

If all three channels are on VC0 (the `[H]` above), the original writes:
- `CSID+0x10 = 0x0036122B`;
- `+0x20 = 0x21`, `+0x24 = 0x22`, `+0x28 = 0x22`;
- `+0x14…+0x1C` and `+0x2C…+0x5C` = 0.

The pixel path uses only CID 0: our cmd 0x11 table reports one PIXEL channel with nCID 0, and the AVS configures no RDI.

## 6. Preconditions and open points

- **Clocks:** the csi0 / csi0phy / csi0_ahb / csi0rdi / csi0pix / csi0phytimer CBCRs read `0x00000001` (enabled, running) during the AVS session `[HW]` (`decoded-probe25.txt`, MMCC windows). The platform enables them through the CSI-mux and DeviceActivate calls we already make.
- **PHY-timer rate:** the settle count assumes 200 MHz `[H]`. A read-only check of the csi0phytimer RCG rate would close this.
- **Embedded-data channels:** their VC is `[H]`. Option: program CID 0 exactly as the original, and CID 1/2 only once their VC is confirmed. They do not affect the pixel path.
- **Write ordering on ARM64:** use `WRITE_REGISTER_ULONG` and keep the original's order. The original's 1 µs waits are spin delays (`FUN_0041fa84` uses `KeStallExecutionProcessor` steps).

## 7. Implementation outline (not done)

1. In our PrepareHardware: map the CAMS memory resources, 1st = CSID and 2nd = CSIPHY. Check the lengths (≥ 0x200 needed: CSIPHY up to +0x1EC).
2. On the configured 0x3C SET: compute the CSI parameters (lanes 4, settle 21, channel table) from the DCC constants.
3. On cmd 0x02: CSID §3.1, then CSIPHY §3.2, then the existing v0.3.0 sensor start (mode block, unpause `0x0100=1`, `0x0138=1`), then §3.3. Return the sensor status.
4. On cmd 0x03: the v0.3.0 sensor pause (`0x0138=0`, `0x0106=0`, `0x0100=0`), wait 1000 µs, then §4.
5. Telemetry: snapshot the CSID/CSIPHY registers before and after (read-only), CSI status (CSIPHY +0x18C…, CSID +0x68…0x98 counters as W10M reads), and the sensor frame counter `0x0005`. These show whether MIPI data reaches the CSID.

## 8. v0.5.0 built (2026-12-02; installed and tested the same day, see §9)

- **Additional RE `[V]`:** in `FUN_0041e8b4` the CSIPHY reset is called as `FUN_0041dae8(phy, props+0x1C4)` (assembly at `0x41e8e8`–`0x41e8f6`). In default mode the combo flag is 0, so the reset is **1, then 0**. This closes the open point in `REAR_SENSOR_CSI_PROGRAMMING.md` §9.
- **Implementation:**

  | File | What |
  |---|---|
  | `drivers/camera/source/sensor/csi.c` (new) | MEM mapping (1st = CSID, 2nd = CSIPHY; rear only; length checks); start, post-start and stop in the exact order of §3–4 through a single `WRITE_REGISTER_ULONG` helper; read-only readback and status snapshots; telemetry flush. Values are compile-time-checked against this spec (`0x43203`, `0x1000F`, `0x21`, settle 21, DDR 576 MHz, lanes 4). |
  | `stream.c` | `LumiaSensorSessionStreamStart` (cmd 0x02). Gates: rear, session power OK, identity, configured 0x3C SET, CSI mapped, not already streaming. Then: `0x0100` must be 0 → IDLE block → **CSI start** → mode block → unpause (`0x0100=1`, `0x0138=1`) → post-start clears → 3 frame-counter samples. `LumiaSensorSessionStreamStop` (cmd 0x03, also at close / D0Exit / release): status snapshot, pause (`0x0138=0`, `0x0106=0`, `0x0100=0`) → 1 ms → CSI stop. |
  | `sensor.c` | `LumiaSensorSessionPowerUp` (cmd 0x00, after the mux open): PS0 → CCI open (both masters) → CCI init → GPIOs 0..ResetGpioIndex high → identity read (stage 5 = model matches). `LumiaSensorSessionPowerDown` (cmd 0x01, D0Exit, release): GPIOs low, CCI close. PrepareHardware records and maps the MEM resources; ReleaseHardware stops, powers down and unmaps. |
  | `avsprobe.c` | 0x00 power-up, 0x01 stop + power-down before the mux release, 0x02 start (configured state read under AvsLock), 0x03 stop; `SessionLock` created with the probe; CSI/session values flushed with the AVS telemetry. |

- **Deliberate differences from W10M:**
  - only CID 0 (image) is routed;
  - the update-configs / exposure steps are not done (the mode block's own values are used, as in v0.3.0);
  - the IDLE block is applied at 0x02 instead of at configure.
- **Package:** Release, test-signed, DriverVer 12/01/2026 0.5.0.0. `.sys` SHA-256 `FA41208D821800A461F577ABFF0529A3550874EE4ED52FBA5B3E14D388ED1694`.
- **Verifier:** PASS for Debug and Release. New `verify_csi_v050` rules check:
  - the exact start/post-start/stop write sequence;
  - one write helper; CSI functions callable only from the session;
  - the order IDLE → CSI → mode → unpause → post-start, and pause → 1 ms → CSI stop;
  - 0x01 stops before powering down; D0Exit and release stop before the mux release / unmap.
- **Telemetry** (Detection key, `Dump-AvsProbe.cmd` queries `Csi*` / `Session*`, decoded by `decode_probe_dump.py`):
  - CSI map; session power stage and model;
  - 0x02 gate and stage, sensor bursts and failure info, `0x0100` before/after, frame counter ×3 and at stop;
  - CSI readback; CSID `+0x68…+0x98` and CSIPHY `+0x18C…+0x1A8` at start and at stop.
- **Expected side effect `[HW]` from v0.4.2:** the held GPIO set lights the flash LED from AVS open to close.

## 9. v0.5.0 on the phone (2026-12-02)

- **Setup:**
  - ACPI override active and ISP patch loaded (`oem205.inf`).
  - v0.5.0 installed as `oem206.inf`; armed boot `20261201160035`.
  - Client: `tests/MediaCapture-Test.ps1`, 2560×1440 video for 10 s. Result **`RECORDED-NO-DATA`** (0 bytes). No crash, clean teardown.
- **Evidence:** `testing/logs/camtrace-2026-12-02-v050/`. Contents:
  - `mediacapture-test-v050.log`;
  - `avs-probe-dump-v050.log` and `decoded-probe26.txt`;
  - `camtrace-live26.etl` and `decoded-live26.txt`.

### 9.1 What works `[HW]`

- **Session power (cmd 0x00):** stage 5. PS0, CCI open and CCI init all return 0; 10 GPIOs; identity 0xEACA. One power-up and one power-down; nothing held after close.
- **Stream start (cmd 0x02, once):**
  - gate 0, so the hardware was touched;
  - 237 sensor bursts, no failure; `0x0100` 0 → 1;
  - 68 CSI writes.
- **Stream stop:** cmd 0x03 twice; final stage 6 (stopped).
- **Readback = the written values** for all 8 sampled registers: CSID `+0x04=0x43203`, `+0x08=0x1000F`, `+0x10=0x2B`, `+0x20=0x21`; CSIPHY `+0x008=0x15` (settle 21), `+0x144=0x3F`, `+0x1EC=1`, `+0x01C=0x17`.
- **CSID status words:** all 13 (`+0x68…+0x98`) read 0 at start. At stop, 8 have changed: `+0x68=080002DD`, `+0x6C=120D0C23`, `+0x74=0000011A`, `+0x80…+0x8C` = four non-zero words, `+0x90=00062206`.
  - CSIPHY `+0x1A4` went 0 → 1.
  - The meaning of each word is **not verified**: W10M `FUN_0041ee08` only snapshots them (it masks `+0x68` with `~0xEF000` and keeps 16 bits of `+0x98`). Read only "the receiver saw traffic"; no error-free claim is made.
- **The VFE receives frames at the sensor's rate:**
  - **266 SOFs** ("RECEIVED SOF Frame Id=1…266") from 9135.9 ms to 23240.5 ms. Mean period **53.2 ms**; the mode's computed frame interval is 53.691 ms (4106 lines × 6024 pck / PLL rate, `LUMIA_DCC_MODE_FRAME_INTERVAL_US`).
  - Each frame gets composite stats (BE-HDR, BG, BHIST, column/row sum, histogram; mask 0x173).
  - Each frame gets a VFE Output1 write: NV12 2560×1440, Y at IOVA 0x11D1000, CbCr at Y + 2560×1440. 265 "Output1 msg sent successfully".
- **Sensor frame counter `0x0005`:** after unpause 1, 2, 3 (40 ms apart); at stop **0xC**.
  - `[H]` This fits continuous streaming on an 8-bit counter: about 268 frames (2–3 before the VFE started, plus 266) is 0x10C, which reads as 0xC.
- **`START_CAPTURE_ACK` now succeeds.** With the ISP patch alone (no CSI), it timed out after 2 s.

**Verdict:** the CSI receiver programming (§3–4) works on hardware. MIPI frames from the IMX230 reach the VFE at the mode's frame rate.

### 9.2 What blocks a recording `[HW]` (trace facts)

1. **CPP rejects every frame:**
   - Per frame: `CPP_CMD_ID_PROCESS_FRAME` →
     "CPP Drv error microStreamID 1 Next State Buffer current size is not matching with the previous one 2560 0 1440 0".
   - Then "OnIspNotification: Rolling back. buffer = 00000000011D1000", and the buffer is re-enqueued to the VFE.
   - This happens 265 times, so **no buffer ever reaches the `WPB_VIDEO` pin**. At stop the pin returns zero-length buffers, giving 0 bytes.
   - Its "Buffer Info" line shows `INPUT` planes as IOVAs (0x11D1000 / 0x1555000) and `OUTPUT` plane1 = `FFFFDC0E02C2F000`, plane2 = 0x2FB3000. **Corrected after RE:** the low 32 bits of plane1 (0x02C2F000) are the first CPP output buffer AVS enqueued. The high half is a print artifact `[H]`, so the address is correct (`CPP_TEMPORAL_BF_AEC_SENSORINFO.md` §1.3).
   - CPP setup before streaming looks normal: FW download, version, config-memory ack, streams 1–6 opened, `GET_CAPABILITIES`, `OUTPUT1_OUTPUT_BUFFER_ENQUEUE result = 0` ×5, `SET_BANDWIDTH` for streams 1 and 3 (frame interval 33333).
2. **AEC fails on every frame:**
   - From frame 1: `[AEC] [RunAECCore] AEC_process FAILED with result = 1` (CAECElfs.cpp 756) → `RunViewFinderStats` → `ProcessVideoStats` failed.
   - At init, three `CAECProperty.cpp LINE 353 RETURN 20` (20 = 0x14, the unsupported status our sensor driver returns).
   - The stats are delivered. `[H]` The AEC is missing sensor exposure data (cmd 0x0E `+0x04` max coarse integration is still 0, and the exposure / gain commands are unimplemented).
3. **Before streaming:** "Error sending video capture resolution with result 20".
   - This is sensor **cmd 0x4B** (in 8 bytes, `VIDEO_CONFIG_PREVIEW_CONFIGURER.md` §2), answered 0x14 by our default case. AVS only logs it.
   - Also `m_ELFS.ConfigDIS() failed with result 20` (DIS disabled).
   - ~~`[H]` The CPP's "previous" size 0×0 could be the video capture resolution that 0x4B never delivered.~~ **Refuted by RE** (`CPP_TEMPORAL_BF_AEC_SENSORINFO.md` §3): 0x4B data goes only to the sensor driver. The 0×0 is the never-set next-state buffer (§9.3).

Sensor commands that reached the default (0x14) case during the run: 0x0D, 0x12, 0x18, 0x1D, 0x21–0x26, 0x28, 0x2A, 0x2C (from the first 45 `AvsCmdCounts` buckets the dump printed), plus 0x4B (from the AVS log).

### 9.3 RE results (2026-12-02, `CPP_TEMPORAL_BF_AEC_SENSORINFO.md`)

1. **CPP:**
   - The check runs only because temporal BF (temporal denoise) is enabled. The ARM64 AVS enables it from the CPP capability; W10M's AVS has no temporal-denoise code.
   - The ISP sends `SET_NEXT_STATE_BUFFERS` only on a CPP output-buffer enqueue made after the stream-start `SET_BANDWIDTH` sets a pending flag.
   - AVS enqueued all 5 buffers before start, so the first frame fails and nothing is re-enqueued: a deadlock.
   - The flags persist, so a **second recording in the same boot** should pass `[H]`. Permanent fix options are ISP-side.
2. **Cmd 0x4B:** new ARM64-only command; it is only logged and cannot affect the CPP. Keep 0x14.
3. **AEC:**
   - `SetSensorInformationForPreview` fails on **cmd 0x12** (0x14 from us), so AEC parameter type 0x26 is never sent. AEC op_mode stays 0, and `AEC_process` returns 1 on every frame.
   - W10M serves 0x12 as a fixed 0x24-byte block `{1, 0, 0.0f×3, 0, 0, 0, 0}`.
   - W10M's cmd 0x15 `+0x0C`/`+0x10` are vt/op pixel clocks (460,687,500 / 460,800,000), which we leave 0.
   - These are the v0.5.1 sensor-side fixes (approval needed).
