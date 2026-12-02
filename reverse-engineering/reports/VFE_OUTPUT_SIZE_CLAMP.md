# CAMIF divide-by-zero (0xC0000094): outputs clamped to sensor cmd 0x16 +0x2C/+0x30, recovered 2026-12-01

Labels: `[V]` decompiled (asm-checked where noted); `[HW]` phone evidence; `[H]` hypothesis.

Exports:
- `reverse-engineering/reports/ghidra/targeted/qccamavs8994.arm64.sys/zerooutput/`, including `all-decompiled.txt`: all 3799 AVS functions, produced by the read-only `CameraGrepDecompile.java`;
- `…/qccamrearsensor_primarySMIApp8994.arm.sys/{camif,pixelrate,configop}/`.

## 1. Failure `[HW]` (v0.4.18, `camtrace-live16.etl`)

- ConfigureOperation passes and CAMIF receives the window (`width=2672, height=1504`).
- Then `CPin::SetState() failed: 0xC0000094` (STATUS_INTEGER_DIVIDE_BY_ZERO), caught by AVS, so there is no bugcheck.
- The only divide traps on that path are in `FUN_140094310` (`VFE_CAMIF_SENSOR_GEOMETRY.md` §6): the smallest width or height of the enabled VFE outputs is 0.

## 2. Root cause `[V]`

`FUN_140094310` reads output records 0, 1, 2, 3 and 8 through settings vt+0xA90 (`FUN_14004da08`). Depending on settings `+0x1824C` (vt+0x448), that call goes to one of two providers. **Both** clamp each output record to sensor **cmd 0x16** fields:

| Provider | Clamp |
|---|---|
| vt+0xAB0 `FUN_14004e2e8` | sensor service vt+0xC8 (→ `FUN_14003aeb0` → `FUN_14003bc68` = **cmd 0x16, 0x44 B**) into sp+0x8. If `+0x2C < W` or `+0x30 < H`, then W = +0x2C and H = +0x30. The asm confirms the reads at `[sp+0x34]`/`[sp+0x38]`. |
| vt+0xAB8 `FUN_14004cb08` | same cmd 0x16, with `local_64`/`local_60` = **+0x2C/+0x30** |

- v0.4.18 fills 0x16 only for +0x00..+0x1C, so **+0x2C/+0x30 are 0**.
- Every enabled output (the app set 2560×1440 on channel 10 and 800×480 on channel 3) is therefore clamped to **0×0**, and `FUN_140094310` divides by it.
- Output n → channel pair: 1 → 1/10, 2 → 2/11, 3 → 3/12 (`FUN_14004cda8`).

## 3. ARM64 0x16 layout = W10M's first 0x44 bytes `[V]`

Every ARM64 reader of a field beyond +0x1C uses it the way W10M fills it:

| Off | W10M source (ConfigResolution `FUN_00403a10`) | Mode 4 | ARM64 reader / use |
|---|---|---|---|
| +0x04 | line length pck | 6024 | `FUN_14004a7e0` returns it |
| +0x20/+0x24 | output W/H (mode +0x880/+0x884) | 2672 / 1504 | RAW header `FUN_14002d2f0` (u16 W/H); `FUN_1400e28f0` compares against output |
| +0x28 | handle+0x374, never written | 0 | – |
| +0x2C/+0x30 | crop W/H (u16 mode +0x8D4/+0x8D6 = `0x0348−0x0344+1`, `0x034A−0x0346+1`) | **5344 / 3008** | **output clamps** above; `FUN_14004aeb8` (zoom limit); `FUN_1400cf500`/`FUN_1400cf740` |
| +0x34/+0x38 | sensor ctx +0x10/+0x14; no writer in the binary | 0 / 0 | – |
| +0x3C/+0x40 | float crop/output = binning factor | **2.0f / 2.0f** | main scaler `FUN_140091018`; `FUN_140093e10` (float divisor), `FUN_14008e368`, `FUN_14008e730` |
| +0x44/+0x48 | mode +0x8E0/+0x8E4 = literal 0 | (ARM32 only) | ⇒ these are the 8 bytes ARM64 drops |

## 4. cmd 0x15 (0x14 B), the next likely gap `[V]`

| Off | W10M (handle+0x338..) | ARM64 readers |
|---|---|---|
| +0x00 | mode +0x8D0 = frame interval (µs). At ConfigResolution, set to the requested maximum interval (+0x8D8). | **frame-drop configurer `FUN_140096dc8`** ("Sensor output frame interval %d"; ratio against the requested rate); `FUN_14004a6a8` (fps = K / value, double); `FUN_1400a0660` (falls back to 33333 µs) |
| +0x04 | same as +0x00 | `FUN_14004a988` (double) |
| +0x08 | handle+0x340, never written = 0 | `FUN_14004aa48` (double) |
| +0x0C | vt pixel clock Hz ÷ 1.0f (mode +0x874 / +0x8C8) | `FUN_14004a780` returns it |
| +0x10 | op pixel clock Hz (mode +0x7C) | – |

- None of these readers can integer-trap; they use double or float divisions or guards.
- With +0x00 = 0, frame drop works from a 0 interval, so it is the likely next failure `[H]`.
- W10M then programs the sensor's frame length to reach the requested interval. We do not program 0x0340 yet, so the **actual** interval of our mode 4 stream is **4106 × 6024 / 460,687,500 ≈ 53,690 µs** (18.63 fps):
  - frame length 4106 `[HW]` read-back;
  - line length 6024 (DCC);
  - pixel rate from the PLL (DCC).

## 5. Proposed v0.4.19 (needs approval)

1. **cmd 0x16:** also fill +0x20..+0x40 with the W10M values: output 2672×1504, +0x28 = 0, **crop 5344×3008**, +0x34/+0x38 = 0, scale **2.0f/2.0f**.
   - The generator exports crop W/H and the float bits from the DCC mode registers; the driver does no FP.
   - This is the divide-by-zero fix.
2. **cmd 0x15:** +0x00 = +0x04 = the actual stream frame interval (generator: frame lines × line length / PLL pixel rate, ≈ 53,690 µs). +0x08..+0x10 stay 0; their units are not verified.
   - It is optional, but it should spare the frame-drop step a zero interval.
3. Canned data; no hardware access; nothing else changes.

**Expected:** CAMIF completes, with an output scale factor from 2672×1504 to 2560×1440 / 800×480. AVS moves on to CDS, scalers, clamp and frame drop.

## 6. v0.4.19 built (2026-12-01; not yet tested on the phone)

- **Generator** (`tools/gen_dcc_tables.py`) exports, from the DCC mode 4 registers:
  - `LUMIA_DCC_MODE_CROP_WIDTH 5344` and `_CROP_HEIGHT 3008` (`0x0348−0x0344+1`, `0x034A−0x0346+1`);
  - `_SCALE_X_BITS`/`_SCALE_Y_BITS 0x40000000` (2.0f);
  - `_FRAME_INTERVAL_US 53691` (4106 × 6024 / 460,687,500 Hz).
  - It rejects a crop smaller than the output and an implausible interval.
- **cmd 0x16:** `g_LumiaAvsGeometryTail` fills +0x20..+0x40 = `{2672, 1504, 0, 5344, 3008, 0, 0, 2.0f, 2.0f}`. It is always served; the +0x00..+0x1C window still comes from the frame format. A C_ASSERT ties the table to the 0x44 reply.
- **cmd 0x15:** `{53691, 53691, 0, 0, 0}`.
- **Package:**
  - Release, test-signed, DriverVer 12/01/2026 0.4.19.0.
  - `.sys` SHA-256 `6146D5A203B08E8309E94C7F203128F4203EB98A050D462CC1B9A52E56565FA8`.
  - The tail table is present in the signed binary (file offset 0x1C928).
  - The verifier passes for Debug and Release, with new rules: generated values, tail order, the 0x15 handler, canned replies.

## 7. HARDWARE RESULT: v0.4.19, 2026-12-01 `[HW]`

Evidence: `testing/logs/camtrace-2026-11-30/avs-probe-dump-v0419.log`, `decoded-probe19.txt`, `camtrace-live17.etl`, `decoded-live17.txt`.

- **Install:** pnputil rc=3010 (oem200.inf). The arm was cleared, then an unarmed reboot (healthy), then an armed boot at 2026-12-01 05:04. **No crash**, no new event or minidump. An earlier reboot at 01:37 UTC was a user power-off (event 1074, SlideToShutDown).
- **The camera never started.**
  - The probe saw only the 7 boot-time detection calls (`AvsCallTotal 7`, `AvsGetFnTableCount 1`): **no sensor call during the Camera session** — no Core Initialize, no open, no 0x3C, no VFE configuration. No divide-by-zero either, because nothing got that far.
  - AVS created the capture filter 3 times and initialised the pins 9 times, but the app never moved any pin to ACQUIRE.
  - No KS property failed; the only error, 0xC00000BB on property 13, is also present in v0.4.18.
- **User report and Windows evidence `[HW]`:**
  - The user saw the Camera app crash on the first launch; on the second, it said "There was a problem starting the camera".
  - The Application log has one **MoAppHang** (event 1001, 2026-12-01 05:07:47 UTC) for `Microsoft.WindowsCamera_2026.2608.1.0_arm64`. It is the only app error report in 24 hours; no hang occurred with v0.4.18 or earlier.
  - So the app hung during initialisation, before it asked for preview.
- **The one visible difference** is pin creation:

  | | v0.4.18 | v0.4.19 |
  |---|---|---|
  | `[WPB_STILL] pinSize` | **(0, 0)** (the zero clamp) | **(4160, 3120)** |
  | "Video capture resolution not found" | logged | not logged |
  | Preview | STOP→ACQUIRE→RUN reached | never requested |

  `[H]` With a real still format advertised, the app takes a different initialisation path and stops before preview.
- **Why `[V]`: W10M served 0x15/0x16 only after configuration.**
  - The W10M open handler `FUN_00404790` **zeroes** the 0x15 block (handle+0x338/+0x33C/+0x344/+0x348) and the 0x16 block (+0x34C..+0x370, +0x378/+0x37C, +0x388/+0x38C). Only +0x380/+0x384 (ctx+0x10/+0x14, which are zero) are copied.
  - **ConfigResolution** fills them when the sensor is configured.
  - Before that, W10M's 0x16 crop clamp was 0. The ARM64 AVS therefore created a 0×0 still pin with W10M as well, which is exactly the v0.4.18 behaviour.
  - v0.4.19 served the configured values from boot onwards, which W10M never did.
  - 0x17 and 0x10 *are* filled at open in W10M (`FUN_00404790`).
- **Proposed v0.4.20 (needs approval):**
  - Serve cmd 0x15 and all of cmd 0x16 with the W10M open-state zeros until the sensor is configured in the current session: from the first successful **cmd 0x3C SET** (the ARM64 ConfigResolution moment, issued in "Configure Sensor") until the next **cmd 0x00 open**.
  - After that, serve the v0.4.19 values: window, tail and frame interval.
  - 0x10, 0x11 and 0x17 are unchanged; 0x11 from boot was proven harmless in v0.4.17/18.
  - Telemetry: counts of zero and configured replies.
  - Expected: pins as in v0.4.18 (still 0×0), preview requested again, then CAMIF with a non-zero output clamp (5344×3008).

## 8. v0.4.20 built (2026-12-01; not yet tested on the phone)

- **Gate:** `AvsSensorConfigured` (guarded by AvsLock) is set only by a successful **cmd 0x3C SET** and cleared at **cmd 0x00 open**. Until then:
  - cmd 0x16 returns 0x44 zero bytes (W10M open state);
  - cmd 0x15 returns 0x14 zero bytes.
- **After the SET:** the v0.4.19 values are served — frame-format window +0x00..+0x1C, tail +0x20..+0x40 (output, crop 5344×3008, scale 2.0f), and frame interval 53,691 µs.
- **Unchanged:** 0x10, 0x11 and 0x17.
- **Telemetry:** `AvsConfiguredSets`, `AvsGeometryGated`, `AvsRateGated` and `AvsRateServed`, plus the existing `AvsWindowServed`. All are decoded by `decode_probe_dump.py`.
- **Package:**
  - Release, test-signed, DriverVer 12/01/2026 0.4.20.0.
  - `.sys` SHA-256 `23C62D579A7EB3F9FEB39EFCD3B553E07209C724EDF948619610438C56CAB093`.
  - The verifier passes for Debug and Release. New rules check that the state is set only in the 0x3C SET branch and cleared at open, and that both replies zero before the gate and fill only after it.

## 9. HARDWARE RESULT: v0.4.20, 2026-12-01 `[HW]`

Evidence: `testing/logs/camtrace-2026-11-30/avs-probe-dump-v0420.log`, `decoded-probe20.txt`, `camtrace-live18.etl`, `decoded-live18.txt`.

- **Install:** pnputil rc=0 (oem201.inf). Unarmed boot healthy; armed boot at 05:20. **No crash**; the user reports no app error and no app crash. No new MoAppHang (only an unrelated Store `AppxDeploymentFailureBlue 80073CF3`).
- **The gate works:** at detection, cmd 0x16 and 0x15 got open-state zeros (`AvsGeometryGated 1`, `AvsRateGated 1`). The still pin is back to **0×0**, as in v0.4.18.
- **Still no preview:** only the 7 boot detection calls happened (`AvsCallTotal 7`, `AvsConfiguredSets 0`); there was no sensor call during the Camera session.
- **The app's behaviour changed from v0.4.19 onwards, independent of the driver reply:**

  | Run (driver) | Filter instances | PROFILE (ext-ctrl 34) SETs | STOP→ACQUIRE |
  |---|---|---|---|
  | live14–16 (v0.4.16–v0.4.18) | 3 | 6 | 9 |
  | live17 (v0.4.19) | 9 | 18 | 0 |
  | live18 (v0.4.20) | 11 | 20 | 0 |

  Each instance now runs HISTOGRAM get/set, then PROFILE get/**set**/get, and closes; the older runs went on to WARMSTART/METADATA per pin and preview.
- **The app recorded a failure `[HW]`.**
  - A read-only copy of the Camera app settings hive (`settings.dat`, loaded and unloaded as a copy; the app's file was untouched) has `LocalState\LastAppFailureDate`, written today by the v0.4.19 hang / "problem starting the camera", and `AppLaunchesWithSuccessfulCaptures = 0`.
  - The camera entry is "QC Back Camera", location Back, `ishdrcapable 1`.
  - Windows re-registered the Camera package at 05:07:52, right after the hang. The version is unchanged (2026.2608.1.0).
- **Conclusion `[H]`, strong:**
  - Up to the point where the app diverges, v0.4.20 answers exactly like v0.4.17. v0.4.17 reached preview (0x15/0x16 zero at detection), and the still pin is 0×0 as in v0.4.18.
  - The persistent change is therefore **app-side state from the v0.4.19 failure**: the app now runs a recovery/profile-selection path and never starts preview.
- **Next (needs the user's OK; changes phone app data):**
  - Reset the Camera app's data (`Get-AppxPackage Microsoft.WindowsCamera | Reset-AppxPackage`, or Settings → Apps → Camera → Advanced options → Reset). This clears only its preferences (grid, power-line, failure markers).
  - Then re-run the armed v0.4.20 test. If preview returns, the gate can finally reach CAMIF with the 5344×3008 clamp.

## 10. CORRECTION: the Windows Camera app was updated between the tests `[HW]`

Evidence: AppXDeploymentServer/Operational on the phone; `camtrace-live19.etl`, `avs-probe-dump-v0420b.log`.

- **The Camera-app reset did not help.**
  - After `Reset-AppxPackage Microsoft.WindowsCamera` (user-approved), the armed v0.4.20 retest at 05:59 behaves the same: 9 filter instances, PROFILE SET ×18, 0 STOP→ACQUIRE, `AvsCallTotal 7`.
  - The user reports: "the app opens but the camera doesn't work; it showed an error in the app".
  - The stored-failure-state hypothesis of §9 is **refuted**.
- **The real change:**
  - **2026-12-01 04:18–04:23**, after the phone came back online (boot at 04:04, following the user's 01:37 UTC power-off), the Store installed UI.Xaml 2.6/2.7 and **updated Windows Camera from 2020.503.58.0 to 2026.2608.1.0**.
  - At the same time it installed VCLibs and .NET Native, failed WindowsAppRuntime 1.7, and updated Todos, Photos, Video and Alarms.

  | Runs | Camera app | Result |
  |---|---|---|
  | v0.4.16–v0.4.18 (live14–16) | **2020.503.58.0** | preview requested (3 instances, 9 ACQUIRE) |
  | v0.4.19, v0.4.20, v0.4.20 after reset (live17–19) | **2026.2608.1.0** | camera-profile loop, never asks for preview, in-app error / one hang |

  - The old 2020 package is no longer on disk; only the 2026 bundle remains. No Store policy blocks automatic updates.
- **Reinterpretation:**
  - The v0.4.19 failure, including its MoAppHang, came from the **new app version**, not from serving 0x15/0x16 at boot.
  - The 4160×3120 still pin of v0.4.19 was a real driver-visible difference, but it is not what stops preview: v0.4.20 restores 0×0 and the new app still fails.
  - The v0.4.20 gate stays, because it is W10M-faithful (open-state zeros until ConfigResolution).
  - The CAMIF clamp fix (0x16 +0x2C/+0x30) remains **untested**: no run since v0.4.18 has reached Configure VFE.
- **Next options (user decision):**
  1. Drive the camera with our own **MediaCapture test** (WinRT from PowerShell over SSH: video capture mode, no camera profile, 2560×1440 preview format). It is independent of Store app versions.
  2. Reverse-engineer why AVS fails the new app's camera-profile flow (extended-control 34).
  3. Pause Store automatic updates on the test phone to stop further drift (a settings change).

## 11. HARDWARE RESULT: our own MediaCapture client on v0.4.20, 2026-12-01 `[HW]`

Evidence: `testing/logs/camtrace-2026-11-30/mediacapture-test-v0420.log`, `avs-probe-dump-v0420mc.log`, `decoded-probe20mc.txt`, `camtrace-live20.etl`, `decoded-live20.txt`.

**Client:** `drivers/camera/tests/MediaCapture-Test.ps1`, run over SSH with `powershell -ExecutionPolicy Bypass -File …`.
- WinRT MediaCapture: back camera, video only, exclusive control, CPU memory, **no camera profile**.
- Camera consent was Allow. Windows recorded the desktop-app (NonPackaged) consent as Allow on first use; we did not change it.
- `MediaFrameSourceGroup.FindAllAsync()` returns **0 groups** for the AVS camera and `FrameSources` is empty, so there is no frame reader. The client instead records MP4 into an in-memory stream, which drives the AVS **video pin**.
- AVS advertises: preview NV12 ≤ 2560×1440 @ 30; record ≤ 4096×2160 @ 24 (2560×1440 selected); photo ≤ 4160×3120 @ 15.

**Result (same armed boot as §10):** no crash. `StartRecordToStreamAsync` returned OK and `StopRecordAsync` returned OK, with **0 bytes** recorded (no frames; expected, since the sensor is not streamed).

**AVS got furthest yet:**
- **Pin and core:** WPB_VIDEO STOP→ACQUIRE (Core Initialize; sensor open: `MuxOpenCount 1`, FD power-up done) → PAUSE → RUN → `OnConfigureVideo() Video Mode 1`.
- **Configure Sensor:** **cmd 0x3C SET ×1 opened the v0.4.20 gate** (`AvsConfiguredSets 1`). Before it, 0x16 got zeros 99× and 0x15 21×; after it, the window was served 117× and 0x15 15×.
- **Configure VFE:**
  - PIX frequency 460.8 MHz OK;
  - `VFE_CMD_ID_OPERATION_CONFIG` processed;
  - **`CAMIF Config` + `VFE_CMD_ID_CAMIF_CONFIG` processed: the crop-clamp fix works, with no divide-by-zero**;
  - CDS;
  - main scaler 2672×1504 → 2560×1442 and video scaler → 854×480 (both scaler configs processed);
  - FOV crop HD/VID;
  - output clamp;
  - **AXI output config**;
  - frame skip ×5;
  - stats BE-HDR/BG buffer enqueues.
- **New stop:** **`CPreviewConfigurer::ConfigureRolloff failed = 1`** with "Rolloff - wrong scale factor. scalefactor*1000: 0X0" (`RolloffUpdater.cpp:1253`) → Configurer Type 42 → `StartVideo` failed (0xE8010001).
- **Other errors, non-fatal or old:**
  - `m_ELFS.ConfigDIS() failed with result 20`;
  - "Error sending video capture resolution with result 20" (present since v0.4.16);
  - the AEC errors;
  - `StopVideoStabilization` 0xC0000184.
- **Next:** RE the rolloff (lens-shading) scale factor: where `RolloffUpdater` gets it, and which sensor reply or chromatix field is 0.

## 12. Rolloff "wrong scale factor 0": the ARM64 0x16 tail is offset after +0x30 (RE 2026-12-01) `[V]`

Exports: `reverse-engineering/reports/ghidra/targeted/qccamavs8994.arm64.sys/rolloff/` (`FUN_1400dcca0` + asm).

- **Rolloff updater `FUN_1400dcca0`** is the only user of the string "Rolloff - wrong scale factor. scalefactor*1000: %dX%d" (0x14015BD68).
  - It builds the cmd 0x14..0x10 aggregate (`FUN_1400ad688`) at **sp+0x38**. The asm then reads:
    - `ldr w27,[sp,#0x84]` = 0x16 **+0x2C** and `ldr w28,[sp,#0x88]` = **+0x30**: "Rolloff max image W×H";
    - `ldr s9,[sp,#0x8c]` = 0x16 **+0x34** and `ldr s8,[sp,#0x90]` = **+0x38**: float **scale factors**.
  - `fcmp s9,#0.0`: either scale = 0 → "wrong scale factor" → ConfigureRolloff fails.
  - Otherwise: offset = (max image − scale × CAMIF)/2 per axis, then the three chromatix mesh tables (TL84/D65/A, 0xDD4 apart from chromatix +0xF50) are scaled with `FUN_1400dd2a0`.
  - For mode 4: (5344 − 2.0 × 2672)/2 = 0. ⇒ scale = crop ÷ output = **2.0**, which is W10M's float pair.
- **`FUN_14008e368`** reads 0x16 **+0x3C/+0x40** (`auStack_a0` → `local_64`/`local_60`) as **"sensorCropRatio"**: "Sensor applied more Zoom than client requested … sensorCropRatiox100". **0.0 = the sensor applied no crop zoom.**
  - `FUN_140093e10` divides the zoom by it when it is non-zero.
  - `FUN_140091018` and `FUN_14008e730` apply it to the zoom when it is non-zero.
- **Corrected ARM64 0x16 layout** (W10M ConfigResolution offsets on the right):

  | ARM64 | Meaning | W10M | Mode 4 |
  |---|---|---|---|
  | +0x00..+0x30 | frame/line length, window, output W/H, 0, crop W/H | +0x00..+0x30 (same) | as served in v0.4.19/20 |
  | **+0x34/+0x38** | float binning/rolloff scale X/Y | **+0x3C/+0x40** (crop ÷ output) | **2.0f / 2.0f** |
  | **+0x3C/+0x40** | float sensor crop ratio (zoom); 0 = none | **+0x44/+0x48** (mode +0x8E0/+0x8E4 = literal 0) | **0 / 0** |
  | – | dropped in ARM64 | +0x34/+0x38 (sensor ctx +0x10/+0x14, no writer) | – |

  ARM64 0x44 = W10M 0x4C − 8 ✓.
- **What v0.4.19/20 got wrong (§3 and §6 corrected):**
  - They sent 0 at +0x34/+0x38, so the rolloff scale was 0 and ConfigureRolloff failed.
  - They sent 2.0f at +0x3C/+0x40, so AVS assumed a 2× sensor crop zoom. That probably skewed the zoom and FOV-crop maths: FOV_CROP_VID was 26..825 of 854.
- **Proposed v0.4.21 (needs approval):**
  - The 0x16 tail becomes `{2672, 1504, 0, 5344, 3008, 2.0f, 2.0f, 0, 0}`.
  - Everything else unchanged: the 0x3C SET gate, the window and the 0x15 interval.
  - Expected: "Rolloff - chromatix has been scaled. scalefactor*1000: 2000X2000. Offset: 0X0", ConfigureRolloff passes, and AVS continues to the next configurers.

## 13. v0.4.21 built (2026-12-01; not yet tested on the phone)

- **Change:** `g_LumiaAvsGeometryTail` (0x16 +0x20..+0x40) = `{2672, 1504, 0, 5344, 3008, 2.0f, 2.0f, 0, 0}`.
  - The scale floats now sit at +0x34/+0x38 (rolloff).
  - The sensor crop ratio at +0x3C/+0x40 is now 0.
  - Everything else is as in v0.4.20.
- **Package:**
  - Release, test-signed, DriverVer 12/01/2026 0.4.21.0.
  - `.sys` SHA-256 `9F4F85144F4CEEEA72F0372E833AA83AF3D43170F69C2BD38FE0237E37423E0D`.
  - The new table is present in the signed binary and the old order is gone.
  - The verifier passes for Debug and Release; the tail-order rule is updated.
- **Test plan:** install → unarmed reboot → arm → reboot → logman trace → `MediaCapture-Test.ps1` over SSH (no user action) → probe dump and trace.

## 14. HARDWARE RESULT: v0.4.21, 2026-12-01 `[HW]`

Evidence: `testing/logs/camtrace-2026-11-30/mediacapture-test-v0421.log`, `avs-probe-dump-v0421.log`, `decoded-probe21.txt`, `camtrace-live21.etl`, `decoded-live21.txt`.

- **Install:** oem202.inf, pnputil rc=0. Unarmed boot healthy; armed boot at 06:33.
- **Test:** `MediaCapture-Test.ps1` over SSH (no user action). Recording started, 0 bytes in 10 s. **No crash.**
- **Rolloff passes:**
  - "Rolloff max image:5344X3008", "Rolloff camif:2672X1504";
  - **"Rolloff - chromatix has been scaled. scalefactor*1000: 2000X2000. Offset: 0X0"**;
  - all mesh tables were scaled (normal and low light, TL84/D65/A);
  - **`VFE_CMD_ID_ROLL_OFF_LEFT_CONFIG` was processed**, followed by tintless and "Rolloff sending to driver".
- **New stop:** **`CPreviewConfigurer::ConfigureChannelGain failed = 20`** (PreviewConfigurer.cpp:217) → Configurer Type 42, result 20 → `StartVideo` 0xE8010014.
  - 20 = 0x14 = the probe's "unsupported".
  - The probe call list shows the **last sensor command before close was cmd 0x1A → 0x14** (seq 427).
  - Cmd 0x1A has never been implemented; it is in the info-query table with out ≤ 0x18 (`SENSOR_AVS_CONTRACT.md`).
- **Next:** RE ARM64 sensor cmd 0x1A: its wrapper, how ConfigureChannelGain uses it, and what W10M returned. ARM32 numbering differs, so the W10M handler must be identified by function, not by number.
