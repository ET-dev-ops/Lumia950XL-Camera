# AEC sensor-config check and the v0.5.1 init failure (RE 2026-12-02)

Labels: `[V]` decompiled/disassembled; `[HW]` phone evidence (`testing/logs/camtrace-2026-12-02-v051/`, `.../camtrace-2026-12-02-v050/`); `[H]` hypothesis.

Binaries: ARM64 `qccamavs8994.arm64.sys` (AVS + camera core). W10M: `qccamcore8994.arm.sys` (camera core, where the W10M AEC lives) and `qccamrearsensor_primarySMIApp8994.arm.sys`.

Ghidra exports:
- `reports/ghidra/targeted/qccamavs8994.arm64.sys/aec/`: `1400eb4a8`, `1400eb61c`, `1400eb8f0`, `1400eba68`, `1400ef150`, `14021ae40`, `14004b170`, `14004b220`, `14004c058` (plus the earlier `1400f1018`, `14021d6c8`).
- `reports/ghidra/targeted/qccamcore8994.arm.sys/aec/`: `00547290`, `00549a3c`, `0054b03c`, `0064e170`, `004347c8`, `00434a88`, `00434ac0`, `00434be4`, `00434ed0`, `00435124`, `00435188`, `00431854`, `00412ba0`, `00414f78`, `00413450`, `0041bd14`, `0040da88`, `00409a54`.
- `reports/ghidra/targeted/qccamrearsensor_primarySMIApp8994.arm.sys/aec/`: `004038a8`, `00403a10`, `00408f64`, `00406b20`, `0040a4b8`, `00402d80`, `00405e60`.

## Summary

| Question | Answer |
|---|---|
| What does `aec_set.c(1834)` check? | `AEC_set_parameters` type 0x26 rejects the sensor info if PClk, PClks per line, or the cmd 0x16 output width/height is 0. It **logs and returns 0 (success) anyway**, after storing op_mode and every field. The caller ignores the result. **Not fatal.** |
| What killed `OnInitialize`? | **`CAECBracketing::Config`** (`CAECBracketing.cpp(200)`, 0xE): it needs a non-zero **sensor cmd 0x0E** reply (`+0x20` vt pixel clock, `+0x0C` line length). Our 0x0E is gated on the 0x3C SET, so at init it is all zeros. |
| Why did v0.5.0 survive? | `CAECElfs::Config` stops at its first step when `SetSensorInformationForPreview` fails. A failure of 0x14 is explicitly tolerated. v0.5.0's cmd 0x12 = 0x14 therefore **skipped all later AEC config steps**: CAECProperty, CAECStats and bracketing. That is likely also part of the v0.5.0 `AEC_process` failure `[H]`. |
| What did W10M do? | The same AEC code and the same order. But **W10M's cmd 0x0E was valid from open**: the W10M open (cmd 0x00) runs the sensor library init, which fills the mode table that 0x0E reads, before the open-state handler. W10M's cmd 0x15/0x16 were zero at that point too, so W10M also hit the (non-fatal) 0x26 rejection at init. |
| Fix | **v0.5.2 (proposed):** serve cmd 0x0E from open (drop its gate). Keep cmd 0x12 from open and keep the 0x15/0x16 gate. This is W10M parity for all four commands. |

## 1. `AEC_set_parameters` type 0x26 `[V]`

ARM64 `FUN_14021d6c8` case 0x26 (record `p` = AEC object +8, `p[0]` = 0x26):

1. `aec[0] = p[0x17]` (op_mode). Then the per-mode copies (`aec[0xCE4..0xCEB]` from `p[6]`, `p[7]`, `p[8]`, `p[9]`, `p[10]`, `p[0xB]`, `p[0xC]`, `p[0xD]`). Then `aec[0xCED] = p[0xF]`, `aec[0xCEE] = p[0x10]`, `aec[0xCF0] = p[0x12]`, `aec[0xCF1] = p[0x13]`, and the short at +0x33CA = `p` byte +0x52.
2. `aec[0x2420] = (int)(sqrt(p[0x15]²) / sqrt(2.0))`.
3. **Check:** if `p[0xF]`, `p[0x10]`, `p[0x13]` or `p[0x12]` is 0 → log "Sensor Config input is wrong" (`aec_set.c` 0x72A) and **`return 0`**. Otherwise `goto LAB_14021e070` → also returns 0.
   - The only difference is the code after the label. "aec_calculate_sensitivity: Set sensor configuration has not been set" (`FUN_14021ae40`, `aec_set.c(184)`) shows that a "configured" state is only reached on the success path.
4. W10M `FUN_0064e170` case 0x26 is the same check on the same four fields. In the ARM32 layout these are record words `[0xD]`, `[0xE]`, `[0x10]`, `[0x11]`; W10M `SetSensorInformationForPreview` writes PClk, PClks per line and cmd 0x16 `+0x20`/`+0x24` there. Every path returns 0. The log is only printed when debug mask bit 0 is set.

**Record built by `SetSensorInformationForPreview`** (ARM64 `FUN_1400f1018`; W10M `FUN_0054b03c`). Each line gives the getter, its CCameraSettings slot (ARM64 / W10M) and the sensor cmd it reads:

- `p[6]`, `p[9]`: fps Q8, from `+0x690` / `+0x34C` = 1e6 / cmd 0x15 `+0x04`. A 0 interval gives a huge fps, not a fault.
- `p[10]`: cmd 0x16 `+0x00`, via `+0x6F0` / `+0x37C`.
- **`p[0xF]` (checked):** PClk = cmd 0x15 `+0x0C`, via `+0x658` / `+0x330`.
- **`p[0x10]` (checked):** PClks per line = cmd 0x16 `+0x04`, via `+0x660` / `+0x334`.
- **`p[0x12]` / `p[0x13]` (checked):** cmd 0x16 `+0x20` / `+0x24` = output width / height.
- byte `+0x52` (short): cmd 0x16 float `+0x3C` × `+0x40`. Ours is 0 × 0 (sensor crop ratio 0, v0.4.21). W10M clamps a negative result to 0.
- `p[0x15]`: cmd 0x12 `+0x0C`, via `+0x618` / `+0x310` (0.0f).
- `p[0x17]`: op_mode from `FUN_1400f1860` / `FUN_0054b70c`.

Return value:
- **ARM64** ignores the `AEC_set_parameters` result and returns `FUN_1400e7778()`. That is 0 in practice: v0.5.1 continued past it `[HW]`.
- **W10M** maps the result (0 → 0, 2 → 2, 3 → 0xE, other → 1), but type 0x26 always returns 0.

## 2. `CAECElfs::Config` and `CAECBracketing::Config` `[V]`

**`CAECElfs::Config`** (ARM64 `FUN_1400eb4a8` = W10M `FUN_00547290`, the same code). It runs these steps in order and stops at the first non-zero result:

1. `SetSensorInformationForPreview` (`1400f1018` / `0054b03c`);
2. `FUN_1400ebb28` / `005477ec`;
3. `CAECProperty::Config` (`1400f0ee0` / `0054af58`);
4. `CAECStats::Config` (`1400f4778` / `0054da48`);
5. **`CAECBracketing::Config`** (`1400ef150` / `00549a3c`);
6. a final settings call.

It logs "CAECElfs.cpp LINE: 388" only when `result ∉ {0, 0x14}`. Its callers treat 0x14 as non-fatal: v0.5.0 completed `OnInitialize` with it `[HW]`.

**`CAECBracketing::Config`:**
- Reads two CCameraSettings getters, `+0x728` / `+0x730` on ARM64 (`FUN_14004b170` / `FUN_14004b220`) and `+0x398` / `+0x39C` on W10M (`FUN_00435124` / `FUN_00435188`).
- Both send the **"future sensor resolution" request**: sensor-service slot `+0x100` on ARM64 = **cmd 0x0E**, slot `+0x84` on W10M. The request is `{settings +0xAD8 values, op 2}`, and the getters return reply **`+0x20`** and **`+0x0C`**.
- If either is 0 → "Incorrect sensor information provided" (line 200) → **0xE** → line 243 → `CAECElfs` 388 → `m_ELFS.Config() failed with result 14` → `OnInitializeServices() failed` → `OnInitialize() failed` `[HW]`.
- Otherwise it stores ratio = `+0x0C / +0x20` (line time). Then it needs the tuning value `ISO100Gain` = chromatix main `+0xC084` × 256 > 0. The W10M chromatix we serve has **2.0f** at main `+0xC084` (512), so this passes `[V]`, assuming the tuning object's base is the chromatix main table `[H]`.
- Earlier in the same function, a settings `+0x870` value is used as a divisor (`SoftwareBreakpoint 0xF004` if 0). It was non-zero in v0.5.1 (no fault) `[HW]`.

**Other `SetSensorInformationForPreview` callers** (ARM64 `1400eb61c` RunPreViewFinder, `1400eb8f0` RunPostSnapshot, `1400eba68` RunPostCapture) call only `SetSensorInformationForPreview`. They also tolerate 0x14. In v0.5.0 these were the two post-"Configure Sensor" calls (7948 / 8088 ms) `[HW]`.

## 3. W10M: where the init-time values came from `[V]`

- W10M's settings getters read the sensor live, like ARM64: `+0x310` → sensor-service `+0x58` (cmd 0x12), `+0x330` → `+0x64` (0x15 `+0x0C`), `+0x334` → `+0x68` (0x16 `+0x04`), `+0x37C` → `+0x68` (0x16 block), `+0x398` / `+0x39C` → `+0x84` (future resolution `+0x20` / `+0x0C`).
  - W10M settings vtable 0x005EAFD8. It was located from the `GetSensorOutputRate` (+0x378) and `GetRegionsOfInterest` (+0x4E4) slots, which both give the same base.
  - **So W10M's AEC also asked the sensor during init.**
- **W10M cmd 0x15/0x16:** zero from open until ConfigResolution (`VFE_OUTPUT_SIZE_CLAMP.md` §7, `FUN_00404790`). So W10M's init-time 0x26 record also had zeros and was rejected, non-fatally (§1).
- **W10M cmd 0x0E = `FUN_004038a8`:**
  - It reads the sensor context `*DAT_008390c0` at `+0x874…+0x8E4`. In the assembly it is a plain `ldr r1,[DAT]` with no mode index, i.e. **wrapper mode entry 0** of the mode table (stride 0x8A4, `FUN_00408f64`: `FUN_00406b20(ctx, i, cdcc)`).
  - `DAT_008390c0` is written once (`FUN_00402d80`, allocation).
- **That mode table is filled during the W10M open:** cmd 0x00 = `FUN_00402e0c` (`CCameraSensorDriver_SMIApp_PowerOn`):
  1. `FUN_0040a4b8` registers the library callbacks; `+0x2E760` = `FUN_00408f64`;
  2. it then calls `+0x2E748`, `+0x2E74C`, `+0x2E750` and **`+0x2E760`**. `FUN_00408f64` loads the CDCC, runs `cam_drv_config` and `cam_drv_get_camera_details`, and fills every `SensorMode[i]` through `FUN_00406b20`, which writes `+0x874` vt_pix_clk, `+0x880/+0x884` size, `+0x888/+0x88C` line/frame length, `+0x8D0` interval;
  3. only then comes the open-state handler `FUN_00404790`.
  So **W10M's cmd 0x0E reply was non-zero from open**, and W10M's bracketing passed at init.
- ConfigResolution (`FUN_00403a10`) later switches modes through the library (`+0x2E770`/`+0x2E77C`, "Sensor mode switch") and writes `+0x8D0` (requested maximum interval).
- **Not verified:** which DCC mode is W10M wrapper entry 0. We stream DCC mode 4 and serve its record, so for us the 0x0E values are mode 4's.

## 4. Consequence for our driver

| Cmd | W10M before ConfigResolution | v0.5.1 before the 0x3C SET | Parity |
|---|---|---|---|
| 0x12 | fixed block (open) | fixed block | yes (v0.5.1) |
| 0x15 | zeros | zeros | yes (v0.4.20) |
| 0x16 | zeros | zeros | yes (v0.4.20) |
| **0x0E** | **mode record (filled at open)** | **zeros (v0.4.23 gate)** | **no**: the v0.4.23 gate was an assumption ("same for every consumer"), refuted here |

- The v0.4.23 note in `SENSOR_CMD_0E_ZOOM.md` §4 ("gated like 0x15/0x16 … the same for every consumer as today's ignored 0x14") did not cover the bracketing consumer, which checks the status and the values.
- v0.5.1 rec 1 histogram: cmd 0x0E ×2 at init (the two bracketing getters), no 0x3C SET `[HW]`.

## 5. v0.5.2 design (approved 2026-12-02)

- **Cmd 0x0E:** serve the existing mode-4 record from open: `{0, 0, 4106, 6024, 2672, 1504, 2.0f, 2.0f, 460687500, 53691, 53691, 0, 0, 0}`, sizes unchanged. Drop the 0x3C-SET gate (W10M parity, §3). Keep recording the request; counters become "before / after the 0x3C SET".
- **Unchanged:** cmd 0x12 (W10M block from open), cmd 0x15 gate + pixel clocks, cmd 0x16 gate.
- **Rejected alternative:** gate cmd 0x12 (0x14 before the SET). It would pass init, but it permanently skips CAECProperty, CAECStats and bracketing Config (`CAECElfs::Config` runs only at init). That is v0.5.0's state, and W10M never did it.
- **Expected `[H]`:**
  - at init, one "Sensor Config input is wrong" (as on W10M, where it was hidden by the debug mask);
  - bracketing passes, `OnInitialize` completes, "Configure Sensor" runs;
  - the post-configure `SetSensorInformationForPreview` calls pass the 0x26 check (PClk 460,687,500, line 6024, 2672×1504); "aec_calculate_sensitivity" stops complaining; `AEC_process` runs in op_mode 2.
  - Then the CPP blocker of v0.5.0 returns for recording 1. Recording 2 tests the CPP deadlock prediction.
- **Still unknown:** `FUN_1402180a0` (the op-mode-2 AEC core) and its stats inputs.

## 6. v0.5.2 build (2026-12-02)

- **Built:** Debug + Release, test-signed, DriverVer 12/02/2026 0.5.2.0; Release `.sys` SHA-256 BA8D01E8…4B88, Debug 040D999A…1080; MSBuild 0 warnings; Inf2Cat + verifier PASS both. Installed and tested the same day, see §7.
  - Release `.sys` SHA-256 `BA8D01E8DB844F0132537E4611AA39C2898B24EE1C34415646A15B73075D4B88` (214,112 B).
  - Debug `.sys` SHA-256 `040D999A4ECF889E49317C0B43180693312EF61CA761422A582B06FFD60E1080` (247,904 B).
- **Change (sensor driver only, `avsprobe.c` `LumiaAvsFutureResolution`):**
  - After the unchanged checks (0x1D without a request, size query, exact 0x14/0x38 else 0x0E), the mode-4 record is copied **unconditionally**. The zero-then-gate path is gone.
  - The request is still recorded (`AvsFutureResRequest`). The counters are renamed to telemetry only: `AvsFutureResBeforeSet` / `AvsFutureResAfterSet` (answered before / after the session's 0x3C SET). The dump decoder prints both (it still reads the old names from older dumps).
  - cmd 0x12, cmd 0x15 (gate + pixel clocks) and cmd 0x16 (gate) are unchanged.
- **Verifier:** the 0x0E copy must appear exactly once, after the size check, with no gate (`configured`, `if (!`, early `return`) between them. The request must still be recorded, both counters must be flushed to the registry, and the old names are forbidden. A scratch negative test confirmed that the rules reject the v0.5.1 gated body and a re-gated variant.
- **Phone test (needs approval):** install, then two `MediaCapture-Test.ps1` recordings in one boot. What to check, against §5:
  - the dump shows `AvsFutureResBeforeSet` ≥ 1 (AEC init asked before the SET) and `AvsCmdCounts` 0x0E served;
  - no "CAECBracketing.cpp LINE: 200" / "Incorrect sensor information provided"; `OnInitialize` no longer fails with 0xE801000E;
  - one "aec_set.c(1834) Sensor Config input is wrong" at init is expected and non-fatal;
  - whether a 0x3C SET arrives, and whether the post-configure 0x26 calls pass;
  - recording 1: the CPP blocker (v0.5.0) should return; recording 2: does the CPP pass?

## 7. v0.5.2 on the phone (2026-12-02) `[HW]`

Install `oem208.inf` (System32 hash = Release `BA8D01E8…4B88`). Armed boot 20261201205522. Two `MediaCapture-Test.ps1` recordings (2560×1440 NV12, 10 s) in that boot, one ETW trace each. No crash. Evidence: `testing/logs/camtrace-2026-12-02-v052/` (`camtrace-live28a/b.etl`, `decoded-live28a/b.txt`, `avs-probe-dump-v052-rec1/2.log`, `decoded-probe28-rec1/2.txt`, `mediacapture-test-v052-rec1/2.log`).

**Result: the AEC part of §5 is confirmed. Camera initialisation passes and the sensor streams; the CPP still rejects every frame, so both recordings are `RECORDED-NO-DATA` (0 bytes).**

- **Init passes:** `InitializeAsync OK` and `StartRecordToStreamAsync OK` in both recordings (v0.5.1 failed with 0xE801000E).
  - "Incorrect sensor information provided" (`CAECBracketing.cpp(200)`) and the `CAECElfs`/`OnInitialize` failure chain are gone.
  - Exactly one "Sensor Config input is wrong" (`aec_set.c(1834)`) plus one "aec_calculate_sensitivity: Set sensor configuration has not been set" at init (7027.9 / 7054.9 ms in recording 1), as predicted (non-fatal; W10M had the same).
- **0x0E served from open:** per recording `AvsFutureResBeforeSet` 2 and `AvsFutureResAfterSet` 5. The last request is `{0xA00, 0x5A0, 2, 0xFFFF1C00, 0x8235}` (2560×1440, op 2), as before.
  - The dump still lists `AvsFutureResGated` 4 / `AvsFutureResServed` 0: stale registry values from the v0.5.1 boot (v0.5.2 no longer writes them).
- **Configure and stream:** `OnConfigureVideo` (mode 1) → "Configure Sensor" → **one 0x3C SET per recording** (`AvsConfiguredSets` 1, then 2). Then cmd 0x15 served 3160× (23 gated, before the SET), cmd 0x12 3×, cmd 0x16 1425×, cmd 0x02 once. The CSID status words change between start and stop, and AVS logs 266 SOFs (267 in recording 2).
- **AEC:** **0** "AEC_process FAILED" (v0.5.0: 266), 0 "LINE: 353", no other AEC error. "AEC not converge, apply temporal weight" appears (6×), so the AEC core runs. Per-frame AEC success is not logged at this mask, so convergence itself is not shown.
- **Remaining errors** (all also in v0.5.0):
  - **CPP:** "CPP Drv error microStreamID 1 Next State Buffer current size is not matching with the previous one 2560 0 1440 0" on every `PROCESS_FRAME` (264×; recording 2: 266× on microStreamID 7). Every VFE buffer is rolled back. This is now the only blocker. See `CPP_TEMPORAL_BF_AEC_SENSORINFO.md` §6.
  - "Error sending video capture resolution with result 20" (cmd 0x4B, harmless per that report's §3).
  - "m_ELFS.ConfigDIS() failed with result 20" (`CCameraEngine.cpp(9350)`) and "StopVideoStabilization() failed: 0xc0000184". DIS is not RE'd; init continues past it.
