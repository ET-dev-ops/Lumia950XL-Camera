# Zoom-ratio divide-by-zero: sensor cmd 0x0E ("future sensor resolution"), recovered 2026-12-01

Labels: `[V]` decompiled (asm where noted); `[HW]` phone evidence; `[H]` hypothesis.

Sources:
- full AVS decompile `…/qccamavs8994.arm64.sys/zerooutput/all-decompiled.txt`;
- `…/zoom/` (zoom getters);
- W10M decompile `…/qccamrearsensor_primarySMIApp8994.arm.sys/camif/all-decompiled.txt`.

## 1. Failure `[HW]` (v0.4.22, `camtrace-live22.etl`)

After STATS_BE_HDR_START, `SetState() failed: 0xC0000094`:
- "Camif ratio * FOV ratio * Zoom Ratio: 0/1000";
- "GetCropRatio returns 0";
- "GetFOVCropInfo width = 0, height = 0";
- BG stats "m_FOVWidth=0, m_FOVHeight=0".

The same trace already shows the cause:
- "GetMaxCropFactor:: **inputSize.width = 0, inputSize.height = 0**, output 2560×1440 / 800×480";
- "maxCropFactor = 0";
- "UpdateZoomFactorRemainingZoomFactor: TotalZoom = 100000, **MaxVFEZoom = 0**, SensorZoom = 2147483647, **fZoomMagnification = 0, CPPZoom = 2147483647**".

## 2. Chain `[V]`

- **GetCropRatio** `FUN_14008ff30` divides the crop ratios by settings vt+0xB60 = getter `0x14004F460` = settings **+0x1826C** whenever it is > 1.0.
  - The getter and setter pairs are leaf functions (dumpbin): `0x14004F410`/`0x14004F430` for +0x18268, and `0x14004F448`/`0x14004F460` for +0x1826C, at slots +0xB58/+0xB48 and +0xB60/+0xB50.
  - The constructor `FUN_140045960` initialises both to 1.0f.
- **The only writer is `FUN_14008e368`** (UpdateZoomFactorRemainingZoomFactor). With zoom = TotalZoom × sensorCropRatio, or TotalZoom when that ratio is 0:
  - if `MaxVFEZoom < zoom`: CPPZoom = zoom ÷ MaxVFEZoom and zoom = MaxVFEZoom;
  - then it stores +0x18268 = zoom and **+0x1826C = CPPZoom**.
  - With MaxVFEZoom = 0, CPPZoom = **∞**, so GetCropRatio returns 0 and the FOV is 0×0.
- **MaxVFEZoom** is the max crop factor from `FUN_1400b7f00` (GetMaxCropFactor) = inputSize ÷ output. **inputSize** = settings vt+0x40 (`FUN_140046360`) record **+0x10/+0x14**, with +0x18/+0x1C floats used as an aspect correction.
- **`FUN_140046360`** builds a request (largest enabled output; mode type 1/4/2) and calls **sensor-service vt+0x100 = `FUN_14003b148` → sensor cmd 0x0E** (In 0x14, Out 0x38; success needs retLen ≤ 0x38).
  - **It ignores the status.**
  - Our probe has never handled 0x0E: it returns 0x14, the record stays all zero, inputSize = 0×0, and the chain above follows.

## 3. What W10M returned `[V]`

ARM32 `FUN_00402138` case 0x0E → **`FUN_004038a8`**: In exactly 0x14, Out exactly 0x38, Ret 0x14 (sic). It **ignores the request** and fills from the current mode entry:

| Off | W10M | Mode 4 value |
|---|---|---|
| +0x00 | 0 | 0 |
| +0x04 | mode +0x8A4 (max coarse integration = frame length − margin; see `SENSOR_CMD_1A_CHANNEL_GAIN.md` §3) | not derivable yet (needs the 0x1006/0x100A margins) |
| +0x08 | +0x88C + +0x894 = frame length (lines) | 4106 (`[HW]` read-back) |
| +0x0C | +0x888 + +0x890 = line length (pck) | 6024 |
| **+0x10/+0x14** | **+0x880/+0x884 = output W/H** | **2672 / 1504** |
| +0x18/+0x1C | +0x8B8/+0x8BC = float crop ÷ output (`FUN_00407bc8`) | 2.0f / 2.0f |
| +0x20 | (int)(+0x874 vt_pix_clk Hz ÷ +0x8C8 = 1.0f) | 460,687,500 (PLL rate, matches the measured 18.6 fps) |
| +0x24/+0x28 | +0x8D0 = frame interval | 53,691 µs (same as cmd 0x15) |
| +0x2C/+0x30 | +0x8E0/+0x8E4 = literal 0 | 0 |
| +0x34 | not written | 0 |

With these values: inputSize = 2672×1504, so maxCropFactor ≈ 2672/2560 → MaxVFEZoom ≥ 1. CPPZoom is then 1.0, and the FOV is non-zero.

## 4. Proposed v0.4.23 (needs approval)

- **cmd 0x0E:** In exactly 0x14, Out exactly 0x38, Ret 0x38 (ARM64 requires ≤ 0x38).
  - Gated like 0x15/0x16: zeros until the session's 0x3C SET. This is the same for every consumer as today's ignored 0x14, because the caller ignores the status.
  - **Correction 2026-12-02 (`AEC_SENSOR_CONFIG_CHECK.md`) `[V]`:** not every consumer ignores it. `CAECBracketing::Config` (AEC init) checks the status and needs non-zero `+0x20`/`+0x0C`. W10M's `FUN_004038a8` reads wrapper mode entry 0 of the sensor context, which the W10M open (cmd 0x00) fills, so W10M answered 0x0E with valid values **from open**. The gate is not W10M behaviour.
  - **v0.5.2 (built and tested 2026-12-02) `[HW]`:** the gate is removed; the record is served from open. AEC init passes (no bracketing error); 2 calls before and 5 after the 0x3C SET per recording (`AEC_SENSOR_CONFIG_CHECK.md` §6–§7).
  - After the SET: `{0, 0, 4106, 6024, 2672, 1504, 2.0f, 2.0f, 460687500, 53691, 53691, 0, 0, 0}`, generated from the DCC mode.
  - +0x04 stays 0 until the integration margins are read; that belongs to the exposure phase.
- Canned, no hardware.
- **Expected:** non-zero GetMaxCropFactor, CPPZoom 1.0, a valid FOV crop, and BG stats configured past the divide.

## 5. v0.4.23 built (2026-12-01; not yet tested on the phone)

- **Generator:** `LUMIA_DCC_MODE_VT_PIX_RATE_HZ 460687500` (PLL rate).
- **Probe:** `case 0x0E` → `LumiaAvsFutureResolution`.
  - In NULL → 0x1D. Out NULL → size query. Sizes must be exactly 0x14/0x38, else 0x0E.
  - Before the session's 0x3C SET: zeros. After it: `g_LumiaAvsFutureResolution` = `{0, 0, 4106, 6024, 2672, 1504, 2.0f, 2.0f, 460687500, 53691, 53691, 0, 0, 0}`.
  - The last request is recorded (`AvsFutureResRequest`), with counters `AvsFutureResGated/Served`.
- **Package:**
  - Release, test-signed, DriverVer 12/01/2026 0.4.23.0.
  - `.sys` SHA-256 `4D56D969636BAAA891450874A62C292B0683DA1089D835406EEEAD99D91E766A`.
  - The record is present in the signed binary.
  - The verifier passes for Debug and Release, with new rules for the handler, record order, sizes, gate and canned reply.
- **Test:** blocked until the phone's current IP is confirmed. 10.242.181.136 answers as a different SSH server (`OpenSSH_for_Windows_8.1`).

## 6. v0.4.23 phone test (2026-12-01) `[HW]`

- **Procedure:** install, unarmed reboot (the boot-loaded `.sys` hash matches), armed reboot, `MediaCapture-Test.ps1 -Seconds 10` with the `LumiaCamLive` trace running.
- **Probe:**
  - `AvsFutureResServed` 3, `AvsFutureResGated` 0. Every 0x0E came after the session's 0x3C SET.
  - Last request input: `{2560, 1440, 2, 0xFFFF0B00, 33333}`, i.e. output size, a mode/flags word, an unknown word, and frame interval µs (30 fps).
- **Trace (`decoded-live23.txt`):**
  - `GetMaxCropFactor:: inputSize 2672x1504` for both outputs.
  - `maxCropFactor = 104375/100000`.
  - `UpdateZoomFactorRemainingZoomFactor: TotalZoom 100000, MaxVFEZoom 104375, fZoomMagnification 100000, CPPZoom 100000`.
  - No divide-by-zero; the zoom fix is confirmed.
- **Next blocker:** VFE start fails on the bus-bandwidth vote (`VFE_BW transitioning to state a` → 0xC00000BB). See DEVELOPMENT_TRACKER.md. This is outside the sensor contract.
