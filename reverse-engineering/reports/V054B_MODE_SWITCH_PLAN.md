# v0.5.4b plan: W10M sensor-mode table, mode selection and frame length (2026-12-02)

Labels: `[V]` verified in a shipped binary or our source, `[HW]` seen on the phone, `[H]` hypothesis. Background: `SENSOR_MODE_SELECTION.md` (W10M algorithm, measured sensor limits in §10).

**Goal:** the rear sensor runs the mode W10M would run for each request: full-resolution RAW10 for photos (4:3 → DCC 3 4992×3744, 16:9 → DCC 2 5344×3008), the lowest-clock covering mode for preview and video, and W10M's computed frame length instead of the sensor's reset value.

**Status:** plan only. Nothing is built. Every phone step below needs a separate approval.

**Phase 0.1–0.3 done 2026-12-02 (PC only)**; results are in `SENSOR_MODE_SELECTION.md` §11. In short:
- The ARM64 cmd 0x3C SET is W10M's cmd 0x3D ConfigResolution: same W/H/mode/interval offsets, cut to 0x28 bytes. The capture-type enum differs.
- The 0×0 size happens because no output pin was enabled at Configure time. The size arrives later in cmd 0x0E.
- W10M's frame length follows the requested interval: 2549 lines for 30 fps preview in DCC 4, not the 1590-line minimum.
- W10M's 0x1C list has no 7-entry cap, and four of its summary fields differ from ours.
- **Phase 0.4 done 2026-12-02 (phone, user approved; `SENSOR_MODE_SELECTION.md` §11.6).** A photo with the installed v0.5.4a never completes.
  - The ARM64 AVS clamps the still pin to the sensor's "max still size" from boot detection (cmd 0x16 +0x2C/+0x30). We answer that call with W10M's open-state zeros, so the still pin is 0×0.
  - The snapshot then stops in Configure VFE at the CAMIF divide-by-zero trap (`FUN_140094310`), before the sensor start.
  - W10M's AVS has no such clamp. A small fix (cmd 0x16 +0x2C/+0x30 outside a session, §4 "First") must come before any photo test.

## 1. What the driver does today `[V]` source, `[HW]` logs

| Area | Today | Where |
|---|---|---|
| Register blocks | IDLE + **one** DCC block (mode 4, 2672×1504 binned RAW10), compiled in | `tools/gen_dcc_tables.py` → `build/generated/lumia_dcc_tables.h` (`g_LumiaDccMode`) |
| Mode constants | `LUMIA_DCC_MODE_*` (size, crop, scale, link 4608 Mbps, pixel rate, line length 6024, frame length **4106**, interval 53691 µs) | same header; used by `csi.c`, `avsprobe.c`, `frameformat.c` |
| Cmd 0x1C mode list | first 7 RAW10 DCC modes, all with frame length 4106 | `g_LumiaAvsModes` |
| Cmd 0x3C SET | accepted and recorded, never acted on | `avsprobe.c` |
| Frame/line length | 0x0340 never written (reads back 4106 → 18.6 fps); 0x0342 = 6024 from the block | `stream.c` |
| Exposure / gain | never written; 0x0202 reads back 1000 lines (13 ms fixed). No AVS exposure command is handled | `stream.c` readback |
| Sensor limits | read at boot detection since v0.5.4a, not used yet | `sensor.c` `LumiaSensorReadStaticInfo` |

What the ARM64 AVS sent in the v0.5.4a preview session `[HW]` (`testing/logs/camtrace-2026-12-02-v054a/session-detection-1.txt`):
- **cmd 0x1C** (mode list) 3 times. Its input selects an op mode: 0 → preview (1), 1 → video (4), 2 → still (2) `[V]` (`AVS_MODE_LIST_LAYOUT.md`). The list holds at most 7 entries.
- **cmd 0x3C SET** once: size **0×0**, capture type 1 (preview/video), +0x0C = 768, +0x10 = 900, +0x14 = 1, +0x18 = 1, frame interval +0x1C = 33333 µs, scales 1.0/1.0.
- **cmd 0x0E** (future sensor resolution) request: 2560×1440, +0x08 = 2, interval 33333 µs. W10M ignores this request and answers from its mode table `[V]` (`SENSOR_CMD_0E_ZOOM.md`).

## 2. What W10M does `[V]`

- **cmd 0x3D ConfigResolution** (FUN_00403a10, saved in `ghidra/.../modes/update-configs/`):
  - Takes a 0x30-byte request: width, height, opMode, max frame interval, zoom.
  - Calls FindSensorMode (FUN_004049a4) and logs "Sensor mode switch, mode %d => mode %d".
  - Then reconfigures CSI: lanes, settle count from the mode's DDR clock, and channel pixel rate (nPIDataRatePPS).
- **update_configs** (FUN_00411064) writes from the active config entry, only when a value changed:
  - 0x0101 orientation;
  - **0x0342 = +0x7E line length**;
  - **0x0340 = +0x8A frame length**;
  - 0x0202 = +0x86 coarse integration, 0x0200 fine integration, 0x0204 analog gain, 0x020E–0x0214 digital gain.
- The frame length comes from calculate_frame_rate_parameters: the mode's minimum, max(active lines + min frame blank, min frame length). AEC changes it later through the same entry.
- ~~The ARM64 AVS has no 0x3D request of that shape.~~ **Resolved by Phase 0:** the ARM64 0x3C (0x28 bytes) is that request, renumbered and without the last two fields (`SENSOR_MODE_SELECTION.md` §11.1). The 0×0 in preview is the "no pin enabled yet" case.

## 3. Phase 0: close the blockers (no driver change)

1. **ARM64 AVS request mapping (Ghidra, read-only):**
   - In `CPreviewConfigurer`: where camera settings +0xAD0 (the 0×0 size) are filled, and which sensor queries give +0x0C/+0x10 (768/900).
   - The still/snapshot path: does it send 0x3C again with capture type 4 (ZSL) or 8 (burst) and a size, or another command?
   - What the ARM64 0x3D member (0x0C-byte GET) is.
   - How the AVS uses the 0x1C list: does it pick an entry itself and pass its index back?
   - Result: a table mapping ARM64 commands to W10M's (width, height, opMode, interval, zoom).
2. **W10M mode-switch sequence:** FUN_00404de4, FUN_0040323c and SetSensorModeOffLine (FUN_00407554).
   - When a switch may happen (stopped vs. streaming).
   - What is rewritten: the block, update_configs, CSI.
   - Whether 0x0340 follows the requested interval or stays at the mode minimum until AEC changes it.
3. **W10M cmd 0x1C handler:** how the published list is filtered per op mode and ordered, given the ARM64 7-entry limit.
4. **Phone observation** (installed v0.5.4a driver, no system change; **needs approval**):
   - Add a `-Photo` option to `MediaCapture-Test.ps1` that takes one photo through the photo pin.
   - Record the AVS command log (`AvsLog`, `AvsCmdCounts`, `Avs3CRequest`, `AvsFutureResRequest`) for preview → photo.
   - Expected: the photo comes out at 2672×1504 or fails. Either way it shows which commands carry a still request.
   - **Result (2026-12-02) `[HW]`:** it fails (timeout).
     - The snapshot sends 0x03 stop, 0x0E ×4 (0×0) and **0x3C SET capture type 2 with W/H 0×0** (interval 66,666 µs), and never sends 0x02.
     - The cause is the 0×0 still pin from the detection-time cmd 0x16 zeros (`SENSOR_MODE_SELECTION.md` §11.6).

Phase 0 output: an addendum to `SENSOR_MODE_SELECTION.md` with the request mapping, the switch sequence, and the 0x1C filter.

## 4. Phase 1: v0.5.4b driver (RAW10 modes)

**First, independent of the mode table, and buildable on its own (Phase 0.4, `SENSOR_MODE_SELECTION.md` §11.6):**
- cmd 0x16 outside an open session (before the first cmd 0x00, or after cmd 0x01) returns +0x2C/+0x30 = 5344×3008 (the crop size already served after the SET). All other fields stay zero.
- Inside a session the v0.4.20 gate is unchanged. cmd 0x15 is unchanged.
- Label: ARM64 adaptation, NOT W10M. W10M's AVS (`FUN_004b22bc`) has no still-pin clamp, so this restores W10M's pin behaviour.
- Telemetry: a count of non-zero detection replies.
- Expected `[H]`: `[WPB_STILL] pinSize=(W:4160, H:3120)`, the still channel at the requested size, and Configure VFE past `CAMIF Config`.
- **Built 2026-12-03 as v0.5.4a1** (DriverVer 12/02/2026 0.5.4.1, `.sys` SHA-256 `ED7ADB92…D8772185`). The session flag `AvsSessionOpen` is set at cmd 0x00 and cleared at cmd 0x01; the counter is `AvsGeometryDetectionServed`. The verifier checks the gate, the table and that the flag changes only at open/close. Debug and Release pass. **Installed and tested 2026-12-03 (§6 test 0): the 1920×1080 photo passes; 4160×3120 fails in the VFE main scaler as expected** (`SENSOR_MODE_SELECTION.md` §11.7).
- `MediaCapture-Test.ps1 -PhotoWidth/-PhotoHeight` added for test 0. A size that is not advertised fails the photo rather than falling back.

1. **Generator:** emit DCC blocks 1–17 (not the RAW14 block 18), each with:
   - window, output size, format, PLL, line length;
   - link rate (0x0820) and binning/subsampling.
   - The header stays `DO NOT DISTRIBUTE`.
2. **Mode table at runtime** (new `modes.c`, integer math as in W10M), using the limits read at detection:
   - descriptor (FUN_00411f7c);
   - frame timing (FUN_004128cc);
   - op-mode bits (FUN_00406b20);
   - sort (FUN_00406a58);
   - FindSensorMode (FUN_004049a4).
   - If the static-info read failed, fall back to today's fixed mode 4 and record it.
3. **Parity test on the PC:** compile `modes.c` into a user-mode test and compare it with `dcc_mode_descriptors.py` on every mode and a grid of requests (sizes × op modes × intervals). It must match exactly before any phone test.
4. **Request handling** (per Phase 0, `SENSOR_MODE_SELECTION.md` §11.1–11.3):
   - On the 0x3C SET, run W10M ConfigResolution: FindSensorMode(op from the capture type, W/H +0x00/+0x04, interval +0x1C). Capture type 1 → preview (video if a video pin is enabled); **2 → still** (the snapshot SET sends it `[HW]`, `SENSOR_MODE_SELECTION.md` §11.8); 4/8/0x10 → still `[H]`.
   - **The still size in the SET is already limited by our own cmd 0x16 answer `[V]` (§11.8).** The AVS replaces a still record that is wider or taller than the live cmd 0x16 +0x2C/+0x30 with that size. So the request is at most the crop of the mode streaming at the snapshot (the preview mode). That is W10M-consistent, because W10M fills +0x2C/+0x30 with the selected mode's crop.
   - **Size 0×0:** return status 0 and keep the current mode. Take W/H/interval (not op) from the next cmd 0x0E request. This is an ARM64 adaptation, labelled NOT W10M.
   - Store the selected mode and apply it at the next stream start (cmd 0x02). W10M stops and reprograms only when the output size changes; otherwise it changes the rate in place.
5. **Stream start:**
   - Program the selected block.
   - Write 0x0342 from the descriptor. Write 0x0340 from calculate_frame_rate_parameters with the wanted rate = 100,000,000 / requested interval: max(required, min) frame length; for stills, the mode's fastest rate.
   - Keep 0x0101 as now.
   - Read back 0x0340/0x0342/0x0202.
6. **CSI per mode:** DDR clock and settle count from the mode's link rate, using the formula in `REAR_SENSOR_CSI_PROGRAMMING.md`. Modes 1–3 run at 4761 Mbps; modes 4–7 at 4608. Lanes (4) and data type (RAW10) are unchanged.
7. **Per-mode answers:**
   - 0x0E, 0x11 (channel pixel rate), 0x15 (frame interval, vt/op clocks), 0x16 (CAMIF window, crop/scale);
   - 0x1C: the W10M list for the requested op mode, in wrapper order, capped at 7 for the ARM64 AVS. W10M's summary values (MinFrameInterval at +0x20, crop ratios at +0x30/+0x34, H/W plus extra lines at +0x08/+0x0C; §11.4) go behind a switch with a before/after phone test, because the ARM64 VFE reads +0x08;
   - 0x14 (Bayer format, unchanged for RAW10).
   - All come from the selected mode, not the `LUMIA_DCC_MODE_*` constants.
   - **Timing `[V]`:** answer cmd 0x16 (especially the +0x2C/+0x30 crop) from the selected mode from the SET onwards, not from cmd 0x02. Configure VFE runs between the SET and the stream start and re-reads the output records through the 0x16 clamp. W10M fills these fields in ConfigResolution.
8. **Interim deviation, labelled NOT W10M:** DPCM blocks are left out, as if the DCC had none. The W10M algorithm is otherwise unchanged (`reverse-engineering/reports/dcc-mode-table-interim-raw10.txt`):

   | Request | Interim pick | Full W10M (Phase 2) |
   |---|---|---|
   | Photo 4:3 / 16:9 | **DCC 3 4992×3744 / DCC 2 5344×3008** | same |
   | Preview 16:9 / 4:3 | DCC 4 2672×1504 / DCC 5 2496×1872 (RAW10, up to 48 / 39 fps) | DCC 11 / 12 (DPCM) |
   | 1080p30 | DCC 6 2672×1504 crop (HQ) | DCC 13 crop (DPCM) |
   | 1080p60 | none (no RAW10 mode reaches 60 fps) | DCC 10 (DPCM) |

9. **Telemetry under Detection:**
   - request fields, the FindSensorMode result (wrapper index, DCC mode, op-mode bits);
   - the written frame/line length and readbacks;
   - the CSI DDR clock and settle count;
   - the mode-switch count.
10. **Verifier:**
    - sensor writes still go only through `LumiaSensorCciWrite`;
    - every emitted block matches the DCC;
    - the frame length written equals the descriptor value;
    - the DPCM exclusion is explicit and labelled.

## 5. Phase 2: DPCM modes (the exact W10M set)

- Program the CSID for DPCM 10→8, following W10M's CSID decode-format setup (FUN_0041ddd4 family). Also needed: the AVS/VFE format and CAMIF settings for a DPCM stream.
- Then enable DCC 8–17:
  - preview moves to DCC 11/12;
  - 1080p60 → DCC 10;
  - 1080p30 HQ → DCC 13.

## 6. Test plan (each step needs approval: build, install, armed reboot)

0. **Photo with the cmd 0x16 fix only (current fixed mode):** `MediaCapture-Test.ps1 -Photo`, first at a size inside 2672×1504 (advertised 1920×1080), then at 4160×3120.
   - Pass: the still pin is not 0×0, Configure VFE passes `CAMIF Config`, the sensor gets cmd 0x02, and a JPEG of the requested size comes back.
   - Record what the snapshot's 0x3C type-2 and 0x0E requests carry once the still pin has a size; v0.5.4b's request handling depends on it.
   - 4160×3120 from the binned mode needs a vertical upscale and may fail. That is expected `[H]` and is what Phase 1 fixes.
   - Client: `-Photo -PhotoWidth 1920 -PhotoHeight 1080`, then `-Photo` alone (largest, 4160×3120).
   - Detection must show `AvsGeometryDetectionServed` ≥ 1 from boot.
   - **Result 2026-12-03 `[HW]`** (v0.5.4a1, `testing/logs/camtrace-2026-12-03-v054a1/`, `SENSOR_MODE_SELECTION.md` §11.7):
     - Boot clean; `AvsGeometryDetectionServed` 1. The still pin is 4160×3120 at creation.
     - **1920×1080: PASS.** Configure VFE passes `CAMIF Config`; the sensor gets cmd 0x02 for the snapshot; the JPEG comes back in 1.1 s (174,184 bytes, SOF0 1920×1080); preview resumes.
     - **4160×3120: FAIL, as expected.** `GetMaxCropFactor` asks the main scaler for 2672×1504 → 5344×3008 (2× upscale); `CSnapshotConfigurer::ConfigureMainScaler failed = 14`; `OnStartStill() failed: 0xe801000e`; no frame, client timeout 60 s; session closes normally; no crash.
     - The 4160×3120 snapshot's 0x3C SET is `{5344, 3008, type 2, …, 66666 µs}` and its 0x0E `{5344, 3008, op 2, 0x01, 66666}`: our max still size, not the pin size. See §7.
1. **Preview regression (Phase 1):** MediaFrameReader 2560×1440.
   - Expected: DCC 4 is still picked.
   - 0x0340 reads back 2549. The sensor rate rises from 18.6 to 30.0 fps, the requested rate (Phase 0.2: W10M follows the interval).
   - No CSI errors; image as before.
2. **Photo:** Camera app 4:3 and 16:9 photos, and `MediaCapture-Test.ps1 -Photo`.
   - **Pair the preview aspect with the photo aspect** (§11.8): a 4:3 photo with a 4:3 preview (1440×1080), a 16:9 photo with a 16:9 preview. Otherwise the still is clamped to the preview mode's crop (16:9 preview + 4:3 photo → 5344×3008 request → DCC 2).
   - Client: `-PreviewWidth 1440 -PreviewHeight 1080 -Photo -PhotoWidth 4160 -PhotoHeight 3120` for 4:3, and the default 2560×1440 preview with `-PhotoWidth 4192 -PhotoHeight 2358` for 16:9 (§9 step 3b).
   - Pass: the JPEG has the requested advertised size (largest: 4160×3120 4:3, 4192×2358 16:9). The ARM64 AVS does not offer W10M's 4992×3744 / 5344×3008 (§11.6).
   - Detection shows DCC 3 / DCC 2 (the smallest modes covering those sizes), a mode switch, and the CSI DDR clock for 4761 Mbps.
3. **Back to preview after a photo:** the mode switches back, the stream restarts, and nothing hangs.
4. Check for event 41/1001/6008 and minidumps after each run. Keep logs in `testing/logs/camtrace-<date>-v054b/`.

## 7. Risks `[H]`

- **The ARM64 request does not always carry the size** (preview sent 0×0 because no pin was enabled yet at Configure). Phase 0 found the size in the later cmd 0x0E requests. Using them is an ARM64 adaptation and is labelled.
  - Phase 0.4: the photo session re-sends 0x3C (capture type 2), but with 0×0, because the still pin itself was 0×0.
  - Whether it carries the size once the still pin is fixed is test 0 in §6. **Answer `[HW]`:** for a 4160×3120 still it carries 5344×3008, the max still size we serve in cmd 0x16 +0x2C/+0x30, not the pin size. The main-scaler output uses the same size.
  - **Traced 2026-12-03 (`SENSOR_MODE_SELECTION.md` §11.8) `[V]`:** the size comes from the live in-session cmd 0x16 +0x2C/+0x30, through the settings record clamp (vt+0xAB0/+0xAB8: wider or taller → replace both). The detection record is not involved. With a 4:3 preview (crop 4992×3744 after v0.5.4b's mode pick) a 4:3 4160×3120 still is not clamped and selects DCC 3, as W10M does. A 16:9 preview with a 4:3 photo is clamped to 5344×3008; whether the CPP then produces a correct 4:3 JPEG is untested `[H]`.
- **Full-res RAW10 through the ARM64 ISP is untested.** Risks: VFE clock (476 MHz pixel rate against a 600 MHz top state), bandwidth, and the CPP at 5344 px wide.
- **A faster sensor rate** (48 fps at fixed 13 ms exposure) may change ISP timing. Delivery to apps is limited elsewhere (10–12 fps today).
- **Exposure stays fixed** (1000 lines) until AEC control is added: photos will be as dark or bright as preview is today.

## 8. Related work, not in v0.5.4b

- **AEC exposure/gain:** W10M writes 0x0202/0x0204/0x020E–0x0214 through update_configs from the AVS's exposure commands. We handle none, which explains the fixed brightness. This is the next item after v0.5.4b.
- Autofocus (VCM), flash, OIS (the sensor reports no OIS in 0x1B04; OIS is a separate module), and native 4K (no published W10M mode covers it, `SENSOR_MODE_SELECTION.md` Q4).

## 9. Order of work

1. Phase 0.1–0.3 (Ghidra, PC only). **Done 2026-12-02** (`SENSOR_MODE_SELECTION.md` §11).
2. Phase 0.4: photo observation on the phone. **Done 2026-12-02** (`SENSOR_MODE_SELECTION.md` §11.6): the photo fails on the 0×0 still pin.
3. The cmd 0x16 detection fix (§4 "First"): **built and tested 2026-12-03 as v0.5.4a1** (§6 test 0: the first photo, 1920×1080, passes; 4160×3120 needs the mode switch).
3a. Ghidra (PC only): the snapshot size source and rule in the ARM64 AVS (§7). **Done 2026-12-03** (`SENSOR_MODE_SELECTION.md` §11.8): in-session cmd 0x16 +0x2C/+0x30, "wider or taller → replace both"; capture type 2 = still.
3b. `MediaCapture-Test.ps1`: a preview-size option, so photo tests can pair the preview aspect with the photo aspect (§6 test 2). **Done 2026-12-03 (PC only, not yet on the phone):**
    - The existing `-Width`/`-Height` (the reader format, default 2560×1440) gained the aliases `-PreviewWidth`/`-PreviewHeight`.
    - A size given explicitly that the reader source does not offer now fails the run and logs the offered sizes, instead of silently keeping another format.
    - All preview formats are logged, and a photo/preview aspect mismatch is noted in the log.
    - SHA-256 `b7978b25…f8ffe216`. Upload it with the next phone test.
4. Phase 1 build plus the PC parity test.
5. Phone tests (approval).
6. Phase 2.
