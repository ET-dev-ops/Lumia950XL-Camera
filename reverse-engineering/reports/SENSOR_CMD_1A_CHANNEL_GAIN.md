# Sensor cmd 0x1A and "ConfigureChannelGain failed = 20", recovered 2026-12-01

Labels: `[V]` decompiled; `[HW]` phone evidence; `[H]` hypothesis.

Sources:
- full AVS decompile `reverse-engineering/reports/ghidra/targeted/qccamavs8994.arm64.sys/zerooutput/all-decompiled.txt`;
- W10M decompile `…/qccamrearsensor_primarySMIApp8994.arm.sys/camif/all-decompiled.txt`.

## 1. Failure `[HW]` (v0.4.21, `camtrace-live21.etl`)

- Rolloff passes, then `CPreviewConfigurer::ConfigureChannelGain failed = 20` → `StartVideo` 0xE8010014.
- The last sensor call before close is **cmd 0x1A → 0x14**. 20 = 0x14 is propagated unchanged.

## 2. ARM64 consumer `[V]`

- **Wrapper:** sensor-service vt+0xD8 = `FUN_14003af50`: cmd 0x1A, In none, Out **0x18**. It requires sensor state 3/4 and **returns the sensor status as is** (no 0x14 tolerance); success needs retLen ≤ 0x18.
- **Settings wrappers** (the settings object's +0x144B0 = sensor service):

  | Settings slot | Function | Field used |
  |---|---|---|
  | +0xAE8 | `FUN_14004e960` | reply **+0x04**, converted as a fixed-point digital gain (`FUN_1400de510`, target 8 fractional bits) |
  | +0x668 | `FUN_14004a840` | reply **+0x10**; no caller found in the full decompile |

- **ConfigureChannelGain** = `FUN_1400c2818`, then send `FUN_1400c2d58`.
  - Its gains (green even/odd, red, blue) come from chromatix +0x3C, each clamped to ≥ 1.0.
  - `FUN_1400c2710`: global gain.
  - **`FUN_1400c2630` ("AddDigitalGain")** calls settings +0xAE8, so cmd 0x1A is queried here. Its status 0x14 is the failure.
  - "digitalGainFloat < 1.0 → change it to 1.00x", so a **zero gain is harmless**.
- **Other +0xAE8 users:** `FUN_1400b0e88` (comparison) and `FUN_1400e5c48` (float metadata). Neither has a divide trap.

## 3. What W10M returned `[V]`

- **Dispatcher:** ARM32 `FUN_00402138` **case 0x1A** (same number) checks for exactly 0x18 and copies handle **+0x3D0..+0x3E4**.
- **Open** (`FUN_00404790`): +0x3D0/+0x3D4/+0x3D8/+0x3E0 = 0; +0x3DC/+0x3E4 are never written. ⇒ **all zeros** until configuration.
- **ConfigResolution** (`FUN_00403a10`):
  - +0x3D8 (reply **+0x08**) = mode **+0x8A0**: library context u16 +0x12; meaning not decoded.
  - +0x3E0 (reply **+0x10**) = mode **+0x8A4** = frame length − exposure margin lines. The margin comes from `FUN_004128cc` and uses the sensor's **coarse/fine integration max margins** (SMIA++ 0x1006/0x100A, read in `FUN_0040f354`). `[H]` So this is the maximum coarse integration time in lines.
- **Reply +0x04, the field ARM64 reads as digital gain, is never written in W10M**, so it is **always 0**. The W10M + ARM64 AVS combination therefore also ends at "digital gain 1.00x".

## 4. Proposed v0.4.22 (needs approval)

- **cmd 0x1A:** status 0 with **0x18 zero bytes** (Ret 0x18), the W10M open state. Canned, no hardware.
- This satisfies every ARM64 use found: AddDigitalGain clamps to 1.0, and +0x10 has no consumer.
- **Not done yet** (for the exposure/AEC phase): W10M's configured +0x08 (mode +0x8A0) and +0x10 (frame length − margin). They would need the 0x1006/0x100A reads and the decode of library +0x12.
- **Expected:** ConfigureChannelGain passes, and AVS continues through the remaining configurers.

## 5. v0.4.22 built (2026-12-01; not yet tested on the phone)

- **Change:** `case 0x1A` = `LumiaAvsZeroReply(Out, OutLen, LUMIA_AVS_CMD1A_SIZE /*0x18*/)`. It returns status 0, Ret 0x18 and zero bytes; a size query is answered when Out is NULL.
- **Package:**
  - Release, test-signed, DriverVer 12/01/2026 0.4.22.0.
  - `.sys` SHA-256 `4568C22191755B93607C60B7ECA069AC3C9B97E4319CA3FB49B3AC7940D734A5`.
  - The verifier passes for Debug and Release, with a new rule for the 0x1A handler and its size.
- **Test plan:** the same as v0.4.21 (`MediaCapture-Test.ps1` over SSH).

## 6. HARDWARE RESULT: v0.4.22, 2026-12-01 `[HW]`

Evidence: `testing/logs/camtrace-2026-11-30/mediacapture-test-v0422.log`, `avs-probe-dump-v0422.log`, `decoded-probe22.txt`, `camtrace-live22.etl`, `decoded-live22.txt`.

- **Install:** oem203.inf, rc=0. Unarmed boot healthy; armed boot at 06:51.
- **Test:** `MediaCapture-Test.ps1` over SSH. Recording started, 0 bytes. **No crash.**
- **Channel gain passes:** `VFE_CMD_ID_DEMUX_CHANNEL_GAIN_CONFIG` was processed. The whole image pipeline then configured, with every command processed by the ISP:
  - GIC, DEMOSAICV4, ABF, DBPC, DBCC;
  - CAC_WB, COLOR_CORRECTION, RGB_GAMMA;
  - LTM, CHROMA_ENHAN, CHROMA_SUPPRESSION, MCE;
  - Bayer exposure stats config, and **`VFE_CMD_ID_STATS_BE_HDR_START`** ("Bus command = 0x100"), the first *start* command.
- **New stop:** `CPin::SetState() failed: 0xC0000094` (STATUS_INTEGER_DIVIDE_BY_ZERO, caught). The trace leading to it:
  - "Camif * FOV ratio * FOV ratio: widthRatio 1000/1000, heightRatio 998/1000";
  - "Camif ratio * FOV ratio * **Zoom Ratio** : widthRatio **0**/1000, heightRatio **0**/1000";
  - "GetCropRatio returns 0" → "GetFOVCropInfo … width = 0, height = 0";
  - "BG - camifWidth = 2672, camifHeight = 1504, **m_FOVWidth=0, m_FOVHeight=0**", so the BG stats configuration divides by zero.
- **Code `[V]`:**
  - `FUN_14008ff30` (GetCropRatio) divides the ratios by the zoom from **settings vt+0xB60 = `FUN_14004f460`, which returns settings `+0x1826C`**. It does so only when the zoom is > 1.0; vt+0xB58 = `FUN_14004f410` returns `+0x18268`.
  - Ratios of 0/1000 imply a huge zoom value (`[H]` infinity or near it).
  - `[H]` Leading candidate: the zoom is derived from the 0x16 sensor crop ratio we now report as 0 at +0x3C/+0x40, for example zoom ÷ cropRatio without a guard. The writer of `+0x1826C` is not found yet (a literal-offset store).
- **Next:** RE the writer of settings `+0x1826C`/`+0x18268` (zoom magnification) and check how the 0x16 +0x3C/+0x40 crop ratio feeds it.
