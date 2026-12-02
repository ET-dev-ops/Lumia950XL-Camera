# CPP temporal-denoise fix: options (RE 2026-12-02)

Labels: `[V]` decompiled/disassembled; `[HW]` phone evidence (`testing/logs/camtrace-2026-12-02-v052/`); `[H]` hypothesis.

Problem: since v0.5.2 the camera streams, but the CPP rejects every frame with "Next State Buffer current size is not matching with the previous one 2560 0 1440 0" (`CPP_TEMPORAL_BF_AEC_SENSORINFO.md` §1, §6). That check runs only when temporal denoise (TNR, "Temporal BF") is enabled in the `PROCESS_FRAME` descriptor. A second recording does not get past it. W10M never used TNR.

Binaries (reference copies in `reverse-engineering/analysis/ghidra-input/`, the same files as the WOA package):
- ISP `qccamisp8994.arm64.sys`, SHA-256 `22E94641…FAB4`;
- AVS `qccamavs8994.arm64.sys` (WOA `VideoStream\arm64\qccamavs8994.sys`), SHA-256 `F5B1542D1302D52A0612D1CC1AC322D1C1917DA16B202E889E3111B079231439`.

Ghidra exports:
- `reports/ghidra/targeted/qccamisp8994.arm64.sys/cpp-tnr-fix/`;
- `reports/ghidra/targeted/qccamavs8994.arm64.sys/tnr-fix/`;
- the full AVS decompile `analysis/decompiled/qccamavs8994.arm64.sys.c` (new script `ghidra/scripts/CameraDumpAllDecompile.java`).

## Summary

| Option | Change | Turns off | W10M parity | Effort / risk |
|---|---|---|---|---|
| **A. Registry `EnableCppByPass` = 1** | None to binaries. Add a REG_DWORD under `HKLM\Software\Qualcomm\Camera` | The whole CPP for the stream (VFE writes the output buffers directly). No CPP denoise, ASF or TNR | No (W10M used the CPP, without TNR) | Smallest. Built-in AVS mode, read at every camera open, removable. Best first test: it shows whether frames reach the app at all |
| **B. AVS one-instruction patch** | AVS `0x1400a4988` (file `0xA3D88`) `strb w8,[x19]` → `strb wzr,[x19]` | TNR only | **Yes** (CPP + wavelet denoise, no TNR) | New patch and package for the AVS driver (same shape as the ISP patch package). **Built 2026-12-02 (§9); on the phone the CPP path works and gives a sharp real image `[HW]` (§10)** |
| C. ISP one-instruction patch | ISP `0x14001b83c` (file `0x1AC3C`) `strb w8,[x19]` → `strb wzr,[x19]` | TNR **and** CPP wavelet denoise (both AVS readers use the same byte) | Partly | Fits the existing ISP patch tooling; image noise likely worse |
| D. ISP ignores cmd 0x13A | Skip the TNR block copy in the ISP | TNR in the CPP only; AVS still thinks it is on | Partly | Not recommended (§6) |

**Recommendation:** test A first (one registry value, no binary change). If frames flow, build B for the normal CPP pipeline (W10M parity). C is the fallback if an AVS package is not wanted.

## 1. CPP capability reply (ISP `FUN_14001b7a0`) `[V]` + `[HW]`

- AVS asks with ISP internal cmd **0x13D** (3-byte reply). The ISP forwards it as CPP cmd 5 `GET_CAPABILITIES` (`FUN_1400050d8` case 0x13D → CPP dispatcher `FUN_1400160b0` → `FUN_14001b7a0`). The reply's size field is set to 3.
- `FUN_14001b7a0` reads the CPP HW version (`FUN_14001bc10`, "read_cpp_hw_version") and fills bytes 0 and 1 (byte 2 untouched):

| HW version | byte 0 | byte 1 | Return |
|---|---|---|---|
| 0x10000000, 0x10010000, 0x10010001 | 1 | 0 | 0 |
| 0x20000000 | 0 | 0 | 0 |
| 0x50000000, 0x50010000 | 1 | 1 | 0 |
| anything else | – | – | 0xE |

- **`[HW]` This phone's CPP is version 0x50000000** ("read_cpp_hw_version = 0x50000000", 704× in `decoded-live28a.txt`). So both bytes are 1. The CPP firmware loader (`FUN_140016da8`) accepts only 0x5000xxxx ("Unsupported HW Version" otherwise).
- Instructions at the end of the function: `0x14001b834 mov w8,#1` → `0x14001b838 strb w8,[x19,#1]` (byte 1, 0x5000 path only) → `0x14001b83c strb w8,[x19]` (byte 0, both the 0x1000 and 0x5000 paths). File offsets: `0x1AC38` = `68 06 00 39`, `0x1AC3C` = `68 02 00 39`.

## 2. Who reads the reply in AVS `[V]`

The full AVS decompile has exactly two 0x13D senders (`FUN_1400df088(…, 0x13d, …, 3, …)`), and **both read byte 0**. No AVS code reads byte 1.

| Sender | Object | Reads | Used by |
|---|---|---|---|
| `FUN_1400a4928` | TemporalDenoise (engine `+0x5310`) | byte 0 | `FUN_1400a3920` (ConfigureTemporalDenoise) and `FUN_1400a4998` (IsTemporalDenoiseByPassed) |
| `FUN_14009c700` | CPP (wavelet) denoise (engine `+0x4e48`) | byte 0 | `FUN_14009c770` (IsCPPDenoiseByPassed) and `FUN_14009b290` |

- Both set the out-byte to 1 before the call and copy byte 0 only if the call returns 0 and the reply size is 3.
- So byte 0 means "the CPP has denoise (wavelet + temporal)". On a 0x20000000 CPP both features are bypassed. **An ISP-side byte-0 patch (option C) cannot turn off TNR without also turning off CPP wavelet denoise.**

## 3. How TNR gets enabled, and how it is bypassed `[V]`

- **No tuning or registry switch for TNR alone:** engine init `FUN_1400a6458` hard-codes TemporalDenoise `+0x484` = 1 (HW support), `+0x485` = 1 (enabled), `+0x486` = 0 and `+0x487` = 1 (configure) at engine `+0x5794..+0x5797`.
- **ConfigureTemporalDenoise `FUN_1400a3920`** (called by `CPreviewConfigurer` `FUN_1400afb30` and `CUpdateConfigurer` `FUN_1400b1330`):
  1. `FUN_1400a35e0` clears the six 0x7C-byte channel blocks (`+0x08`, 0x2E8 bytes), so every enable byte is 0, then loads defaults into the non-enable fields.
  2. Queries 0x13D into `+0x484`. If the query **fails**: "Temporal denoise not supported by HW, using SW WNR." and all enables stay 0.
  3. Otherwise (whatever byte 0 is) it configures each channel (1, 2, 3, 10, 11) through `FUN_1400a3ee0` → `FUN_1400a3fb0`, or (profile override property `0x81500022` = 1) `FUN_1400a40a8` → `FUN_1400a4180`.
  4. Each per-channel function calls **IsTemporalDenoiseByPassed** and **writes nothing when it says bypass**. `FUN_1400a4180` sets the enable byte (`*block = 1`) only on the not-bypassed path.
- **IsTemporalDenoiseByPassed `FUN_1400a4998`** returns bypass = 1 if **any** of these holds:
  - 0x13D byte 0 = 0;
  - property `0x85000030 / 31 / 32` (by output mode `+0x2C` = 0 / 1 / 2) = 1;
  - the caller's flag is 1 and settings byte `+0x6c08` = 0.
  The CPP-denoise twin `FUN_14009c770` has the same logic (settings byte `+0x49f8`).
- **Sending to the ISP, `FUN_1400a4850`:** if `+0x484` ≠ 0, it sends ISP cmd 0x13A with the 0x2E8-byte block. If `+0x484` = 0, it sends 0xB0 bytes from `+0x3D4`, which the ISP **ignores**: its 0x13A case copies only when the size is exactly 0x2E8. The ISP block then stays as zero-initialised or cleared by session reset 0x13F, so TNR is off in every descriptor.

## 4. `EnableCppByPass` and the 0x8500003x properties `[V]`

- **Registry read:** `FUN_1401db0d0`, called from the `CCaptureFilter` constructor `FUN_1401d5500`, so it is read **at every capture-filter creation (camera open)**.
  - Key `\Registry\Machine\Software\Qualcomm\Camera\` first, then `\Registry\Machine\System\CurrentControlSet\Control\Qualcomm\Camera\`.
  - Value `EnableCppByPass`, REG_DWORD. Value 1 sets filter `+0x239` = true; missing or any other value gives false.
  - The WOA AVS INF does not create this key or value. Whether the phone has the key is **unchecked** (SSH did not answer at the end of this RE).
- **What `+0x239` does:**
  - `CCaptureFilter::ConfigureDatapathOutputsVideo` (`FUN_1401d7d78`): calls `SetCPPByPassTuningDataOverride` → `SetOverrideModuleEnable(isCPPByPass)` (`FUN_14008c698`). That sets properties **`0x85000030` = CPPByPassOverridePreview, `0x85000031` = CPPByPassOverrideCapture, `0x85000032` = CPPByPassOverrideSnapshot** (IDs read from `0x14008c7b8..c0`).
    - So candidate 3 of `CPP_TEMPORAL_BF_AEC_SENSORINFO.md` §1.4 is this switch: it bypasses TNR and CPP denoise together.
  - `CCaptureFilter::StartVideo` (`FUN_1401d8ee0`): with `+0x239` set it treats the stream as CPP-bypassed directly and skips `GetCPPByPassStatus`.
  - `CCaptureFilter::AssignVideoChannels` (`FUN_1401e87b0`): uses the bypass channel map. It refuses "Preview, video and still pin can not exist at the same time in CPP bypass case." `MediaCapture-Test.ps1` records without a preview sink, so this should not trigger `[H]`.
- The CPP stream record that the ISP keeps per channel (internal cmd 0x123, 0x144 bytes, `FUN_1400ca7b8`) is sent by **ConfigureCPPBypass** (`FUN_1400ca6a8` + `FUN_1400ca7b8`, in `CPreviewConfigurer` and the snapshot configurers). So the pipeline has a real per-channel CPP-bypass path in both drivers.

## 5. Patch details (for later approval; nothing is built)

- **Option B (AVS):** `FUN_1400a4928` at VA `0x1400a4988`, file offset `0xA3D88`: `68 02 00 39` (`strb w8,[x19]`) → `7f 02 00 39` (`strb wzr,[x19]`), plus the PE checksum.
  - Effect: the TemporalDenoise object always sees "no HW TNR" after a successful query. `+0x484` = 0, every channel is bypassed (enables stay 0), and the 0x13A send becomes the 0xB0 form that the ISP ignores.
  - CPP wavelet denoise (`FUN_14009c700`) is unaffected. The other store at `0x1400a4940` (`*out = 1` before the call) is left alone: it only matters when the query fails, and then the callers already take their error / not-supported path.
  - Needs: a test-signed copy of the WOA `VideoStream` package (INF `qccamavs.wp638994.inf`, one `.sys`, a new catalog) and install/rollback scripts like `drivers/camera/isp-patch/`. This is a modified Qualcomm binary: test use on this phone only, never redistribute.
- **Option C (ISP):** VA `0x14001b83c`, file `0x1AC3C`: `68 02 00 39` → `7f 02 00 39`. Byte 0 = 0, byte 1 stays 1. It is added to `tools/gen_isp_patch.py` next to the existing `0x30578` patch.

## 6. Why not option D, and the open recording-2 question `[H]`

- Option D (ISP never copies the 0x13A block) turns TNR off in the CPP but leaves AVS believing it is on.
- The ISP's next-state sender `FUN_140004d20` still runs on every output-buffer enqueue while the pending flag is set and the 0x123 record byte `+0x20` ≠ 0. It would then take 2 of AVS's 5 output buffers as next-state buffers, which are never returned until flush. The stop behaviour is unknown.
- Why recording 2 sent no next-state buffers (`CPP_TEMPORAL_BF_AEC_SENSORINFO.md` §6) is still open. Either the pending flag or record byte `+0x20` was 0 at the enqueue. Since the record comes from ConfigureCPPBypass, `+0x20` is probably a per-channel CPP-path field rewritten each session `[H]`. Options A–C make this moot: with TNR off, `PROCESS_FRAME` never calls the check.

## 7. Proposed next step (needs approval)

**Test option A:**
1. Create `HKLM\Software\Qualcomm\Camera` (if missing) with `EnableCppByPass` = REG_DWORD 1. No reboot is needed (read at camera open), but the arm-and-reboot procedure gives a clean probe and trace.
2. Run two `MediaCapture-Test.ps1` recordings with traces, as before.
3. Check: is "CPP Drv error … Next State Buffer" gone, are VFE-direct (`OUTPUT1_ISP`) buffers completed, and does the recording contain bytes?
4. Remove the value afterwards (`reg delete`), or keep it while option B is built.

## 8. Option A on the phone (2026-12-02) `[HW]`: first real image

Setup: sensor driver v0.5.2 (unchanged). Neither `HKLM\Software\Qualcomm\Camera` nor the `Control` fallback key existed before. Added `HKLM\Software\Qualcomm\Camera\EnableCppByPass` = REG_DWORD 1, armed the probe, rebooted (boot 20261201213949). Two `MediaCapture-Test.ps1` recordings (2560×1440 NV12, 10 s) with one ETW trace each. For recording 2 the test script's new `-SavePath` option kept the MP4. No crash.

Evidence: `testing/logs/camtrace-2026-12-02-cppbypass/`:
- `camtrace-live29a/b.etl`, `decoded-live29a/b.txt`;
- `avs-probe-dump-cppbypass-rec1/2.log`, `decoded-probe29-rec1/2.txt`;
- `mediacapture-test-cppbypass-rec1/2.log`;
- `cppbypass-rec2.mp4` and four frames `cppbypass-rec2-frame-*.jpg`, extracted with `drivers/camera/tools/Extract-Mp4Frames.ps1`.

**Result: both recordings `RECORDED-DATA`. Recording 1: 5,220,791 bytes; recording 2: 1,378,841 bytes. The MP4 holds a real camera image.**

- **The image** (recording 2, frames at 0.5 / 3 / 6 / 9 s): a natural scene, strongly out of focus. It shows a smooth light gradient (bright bottom edge, dark top-left corner) and plausible colours, and stays stable between frames. The 0.5 s frame is warmer and has settled by 3 s, which looks like white balance converging. It is not noise, not a test pattern and not a constant colour.
- **MP4:** 10.50 s, H.264 1280×720 (the test's HD720p profile), average frame rate 400000/77779 ≈ **5.1 fps**. So only about 54 frames were encoded, against about 200 sensor frames (see below).
- **Bypass active:** "SetOverrideModuleEnable() isCPPByPass = 1" (`decoded-live29a.txt` at 7948.2 ms). There is no CPP `PROCESS_FRAME` at all, and **0 "Next State Buffer" errors**. The CPP only answers `GET_CAPABILITIES`; it still gets `SET_BANDWIDTH` and the flush at stop.
- **Per frame (recording 2):**
  - 203 SOFs (recording 1: 197).
  - VFE output path 0 status 6 on 202 frames, path 2 status 1 on 203.
  - All six VFE stats buffers re-enqueued each frame. "CoreProfile:Statistics" and "AEC Settling" each run on every frame.
  - The AEC exposure time moves (28630 → 25870 during recording 2), so AEC adapts.
- **Probe:**
  - One 0x3C SET per recording. cmd 0x0E 2 before / 5 after the SET; cmd 0x15 served 2244 (23 gated); cmd 0x16 4010; cmd 0x02 once per recording.
  - CSID status words change between start and stop. Stream stopped cleanly (stage 6).
- **Errors (6 per recording, all known from v0.5.2):** the init-time "Sensor Config input is wrong" + "aec_calculate_sensitivity", `ConfigDIS` result 20, cmd 0x4B result 20, missing `SavedTuningParms.dat`, the "DUAL ISP Enabled = 0" info line. No AEC, AWB or CPP errors.
- **Not working yet:**
  - **Focus:** no AF activity. "CRuntimeTuning::PopulateFocusInfo() failed in CameraSensorserviceRuntimeTuning" and "Per Frame Setting Focus is not supportted". The sensor driver does not serve the actuator (VCM), so the lens stays at its rest position. That explains the blur `[H]`.
  - **Frame rate in the file:** ~5 fps encoded against ~18.6 fps from the sensor (53,691 µs frame interval). The cause is not analysed: delivery pacing from the VFE path, software scaling + H.264 encoding of 2560×1440 CPU-memory frames, or dropped late samples `[H]`.
  - **Image processing:** in CPP bypass there is no CPP wavelet denoise, ASF or TNR. W10M used the CPP (without TNR).
- **Status:** first physical-device image from the rear camera on Windows 11. This is a working VFE → AVS → MediaCapture path in CPP-bypass mode. It is **not** FUNCTIONAL: no focus, low delivered frame rate, debug bypass mode.
- `EnableCppByPass` = 1 is still set on the phone. Remove it with `reg delete HKLM\Software\Qualcomm\Camera /v EnableCppByPass /f`.

## 9. Option B built (2026-12-02): test-signed AVS package, not installed

**Tooling** (same shape as the ISP patch):
- `drivers/camera/tools/gen_avs_patch.py`;
- `drivers/camera/build-avs-patch.ps1`;
- `drivers/camera/avs-patch/` (`Check-`, `Install-`, `Rollback-AvsPatch.ps1`, `AvsPatch-Common.ps1`, `README.md` with recovery steps);
- `drivers/camera/tests/verify_avs_patch.py`.

**Checks the generator makes before patching `[V]`:**
- source `.sys` and INF SHA-256;
- VA ↔ file-offset mapping;
- the 0x70 bytes of `FUN_1400a4928` (SHA-256 `EC84A4A3…B647`);
- five context instructions: the entry, the pre-query `*out = 1` at `0x1400a4940`, `mov w1,#0x13d`, `ldrb w8,[sp,#0x10]` and `ret`;
- the query `bl` to `0x1400df088`;
- both callers branch to `FUN_1400a4928`: `0x1400a3958` in ConfigureTemporalDenoise and `0x1400a49c8` in IsTemporalDenoiseByPassed.

Ghidra listings: `reports/ghidra/targeted/qccamavs8994.arm64.sys/tnr-patch/`.

**Binary result:**
- The unsigned file differs from the original only at `0xA3D88` (the patch) and `0x138–0x13A` (PE checksum `0x0023699F` → `0x002369B6`).
- The WOA ARM64 original has a **stale header checksum**: the header says `0x00245D91`, but the file sums to `0x0023699F`. imagehlp `MapFileAndCheckSumW` agrees with that sum, and the ARM32 copy's header checksum is correct. The phone loads the original anyway.
- The patched file carries a correct checksum, checked against imagehlp.

**INF changes:**
- One added `Reboot` line in `[QCCamAvs.NTarm64]`. The device switch then waits for the next boot, like the ISP INF. This avoids a live AVS restart, whose unload path has never run on Windows 11.
- DriverVer `12/01/2026, 1.0.0.1` (original `03/18/2021, 1.0.0.0`).
- Hardware ID `VIDEO\QCOM_AVStream_8994`, service `QCCamAvs`.

**Build:**
- Inf2Cat `10_GE_ARM64`: no errors or warnings, giving `qccamavs8994.arm64.cat`.
- `.sys` and `.cat` are test-signed. Their status on the PC is `UnknownError` because the test root isn't trusted there; this is the same as the other packages.
- `verify_avs_patch.py` PASS.
- Negative tests: the verifier rejects each of these: an extra changed byte in the unsigned file, a changed code byte in the signed file, an extra INF change, `Reboot` in the wrong section, and a tampered script.
- Hashes: unsigned `692BD0F8…546D`, signed `076511AB…6F3F`.
- Output: `drivers/camera/build/avs-patch/package/`. This is a modified Qualcomm binary: test use only, never redistribute.

**Expected on the phone `[H]`, with `EnableCppByPass` removed:**
- ConfigureTemporalDenoise sees `+0x484` = 0, so all TNR channels stay bypassed.
- The 0x13A send becomes the 0xB0 form, which the ISP ignores.
- CPP `PROCESS_FRAME` runs without the temporal BF, so there should be no "Next State Buffer" errors.
- CPP wavelet denoise stays on (W10M parity).

**Test plan (needs approval):**
1. Copy the package to `C:\Data\Lumia950XLSensor-Stage2\avs-patch` and compare hashes.
2. Run `Install-AvsPatch.ps1`.
3. `reg delete HKLM\Software\Qualcomm\Camera /v EnableCppByPass /f`.
4. Arm the probe and reboot.
5. Run `Check-AvsPatch.ps1`: expect PATCHED and `EnableCppByPass` not set.
6. Make two recordings with `-SavePath`. Look for CPP `PROCESS_FRAME` without next-state errors, and for real frames in the MP4.

Rollback: `Rollback-AvsPatch.ps1`, then reboot.

## 10. Option B on the phone (2026-12-02) `[HW]`: CPP path works, sharp real image

**Setup:**
- Phone on the home Wi-Fi (`192.168.100.233`, host key verified). Sensor driver v0.5.2, unchanged.
- The first `Install-AvsPatch.ps1` run stopped before changing anything. It looked for `VIDEO\QCOM_AVSTREAM_8994\*`, but the device enumerates as `DISPLAY\QCOM_AVSTREAM_8994\3&24FD9F5C&0&UID32768`; `VIDEO\QCOM_AVStream_8994` is one of its hardware IDs.
- Fix: the scripts now select the device by service `QCCamAvs` plus that hardware ID. The package was rebuilt; signing is deterministic, so the signed `.sys` hash is unchanged (`076511AB…6F3F`). All 10 files on the phone match by SHA-256.
- Install: `pnputil` published `oem209.inf` (12/1/2026, 1.0.0.1), next to the original `oem67.inf` (3/18/2021, 1.0.0.0). `devcon updateni` asked for a reboot (exit 1), as the `Reboot` directive intends. The `QCCamAvs` ImagePath now points to `qccamavs.wp638994.inf_arm64_a3838fc013366027`.
- Then: deleted `HKLM\Software\Qualcomm\Camera\EnableCppByPass`, armed the probe, rebooted (boot 20261201221609, no new crash event).
- `Check-AvsPatch.ps1` after boot: PATCHED build, device OK, `EnableCppByPass` not set under either key.

Evidence (`testing/logs/camtrace-2026-12-02-avspatch/`):
- `camtrace-live30a/b.etl`, `decoded-live30a/b.txt`;
- `avs-probe-dump-avspatch-rec1/2.log`, `decoded-probe30-rec1/2.txt`;
- `mediacapture-test-avspatch-rec1/2.log`;
- `avspatch-rec2.mp4` and the frames `avspatch-rec2-frame-*.jpg`.

**Result: both recordings `RECORDED-DATA` (137,010 and 3,386,919 bytes). The CPP processes every frame, with no next-state errors, and the MP4 shows a sharp real scene.**

- **CPP per recording:**
  - 189 / 195 `PROCESS_FRAME`, each answered by "Received frame done".
  - "temporal BF enable 0 spatial BF enable 1" on all but the first 2 frames (both 0 there); `asfenable 1`; 9 stripes; 2560×1440 in and out.
  - Recording 1: 193 `OUTPUT1_OUTPUT_BUFFER_ENQUEUE` with result 0.
  - **0 "Next State Buffer" errors, 0 CPP rollbacks.**
  - This is the W10M configuration: CPP wavelet denoise and ASF on, no TNR.
- **Sensor / ISP:** 200 / 196 SOFs (~18.6 fps).
  - Errors: only the 6 known init-time ones ("Sensor Config input is wrong", `aec_calculate_sensitivity`, `ConfigDIS` result 20, video capture resolution result 20, missing `SavedTuningParms.dat`, "DUAL ISP Enabled = 0").
  - The probe shows the stream stopped cleanly (stage 6).
- **Image (recording 2; frames at 0.5 / 3 / 6 / 9 s):**
  - A real desk scene: a laptop keyboard with **readable key legends**, a monitor showing a picture, a cable, and blue cloth.
  - Sharp at desk distance, with plausible colour and some noise in the dark areas.
  - The 0.5 s frame has an orange/green cast that is gone by 6 s (white balance converging).
  - The 3 s frame is motion-blurred (the phone was being moved).
  - Much sharper than the CPP-bypass image (§8). There is still no AF ("PopulateFocusInfo() failed", "Focus is not supportted"), so the lens sits at its rest position. The blur in §8 was probably the scene distance `[H]`.
- **AEC:**
  - Recording 1: exposure time stays at 28630 on all 198 frames.
  - Recording 2: 28630 → 25870 (133 frames at 25870), LTM gain 850 → 820.
  - Recording 1's small file therefore fits a dark or static scene with AEC at its longest exposure `[H]`. Not confirmed: no frames were saved for recording 1.
- **Frame rate:** the MP4 is 10.29 s, H.264 1280×720, averaging 5000000/1428569 ≈ **3.5 fps** (CPP bypass: 5.1 fps). The CPP finishes ~195 frames per recording, so frames are lost **after** the CPP: AVS delivery to the pin, or the MediaCapture/encoder side `[H]`.
- **Status:** the normal CPP pipeline works on the device with the patched AVS. It is **not** FUNCTIONAL yet: no AF, ~3.5 fps delivered against ~18.6 fps processed, and only the video-record path has been tested (no preview stream or photo).
- The patched AVS stays installed; `EnableCppByPass` is removed. Undo: `Rollback-AvsPatch.ps1`, then reboot.
