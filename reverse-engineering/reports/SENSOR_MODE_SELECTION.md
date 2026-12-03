# Rear sensor: how W10M builds, publishes and picks sensor modes (2026-12-02)

Labels: `[V]` verified in a shipped binary (decompile and, where noted, assembly), `[HW]` seen on the phone, `[H]` hypothesis or estimate.

Source binary: `qccamrearsensor_primarySMIApp8994.arm.sys` (W10M rear sensor, ARM32). Mode data: `C:\Users\USER\Desktop\woa\MainOS-drivers\0AEACA05.dcc` (read-only reference; DCC-derived tables stay local, do not redistribute).

## 1. Result in short

- **Our driver streams one mode for everything**: DCC mode 4, 2672×1504 (2×2 binned 5344×3008, RAW10). W10M never uses that mode for preview or video; it is a high-speed-still mode only.
- **W10M picks a mode per request** `[V]` policy, `[H]` where the frame rate enters (section 7):
  - **4:3 photo:** DCC 3, **4992×3744 RAW10 (18.7 MP)**.
  - **16:9 photo:** DCC 2, **5344×3008 RAW10 (16.1 MP)**.
  - DCC 1 (5344×3744, 20.0 MP, aspect 1.43) is only chosen for a request of about 10:7.
  - **Preview / plain video:** binned DPCM modes with the lowest output pixel clock that covers the request. 16:9 gives DCC 11 (2672×1504); 4:3 gives DCC 12 (2496×1872).
  - **1080p30 "HQ" video:** DCC 13, a 1:1 2672×1504 centre crop, DPCM.
  - **1080p60:** DCC 10 (binned full view, DPCM).
  - **4K:** no published mode covers 3840×2160 with a video capability. The model gives an upscale of a 2672×1504 crop (×1.44). See open question Q4.
- **Why our preview runs at 18.6 fps** `[V]+[HW]`:
  - The DCC mode blocks never write frame length (0x0340). W10M computes it per mode from the sensor's own limits and writes it.
  - Our driver does not write it, so the sensor keeps 4106 lines (read back on v0.5.3).
  - 460.8 MHz / (4106 × 6024) = **18.63 fps**. The phone measured **53.7 ms per frame (18.62 fps)**.
  - DCC 4 has 1504 active lines. With the sensor's own limits (read on v0.5.4a, section 10) W10M's frame length is max(1504 + 86, 234) = 1590 lines, which allows **48.1 fps**.
- **Better resolution therefore needs W10M's mode switch** (photo → DCC 2/3), not a different fixed mode. The plan is in section 9.

## 2. Evidence files

Decompiles (Ghidra 12.1.4, headless, read-only, `CameraDecompile.java`) are in `reverse-engineering/reports/ghidra/targeted/qccamrearsensor_primarySMIApp8994.arm.sys/modes/`. `index.tsv` lists 19 functions, all with status `ok`, plus `.asm.txt` listings. Also there:
- `camera-details/` (FUN_0040b1f4);
- `xrefs-camera-details.txt` (references to DAT_008390c8 and DAT_0083b39c).

| Function | Role |
|---|---|
| FUN_0040f93c | Reads the sensor's static limits (SMIA++ 0x1120–0x118E, 0x1138/0x1139, 0x1140–0x114B, binned 0x1700–0x1708) |
| FUN_0041658c | OP lanes = lane_mode + 1 (sensor+0xC8) |
| FUN_00411f7c | Builds one 0xA4-byte mode descriptor per DCC mode |
| FUN_004128cc | calculate_frame_rate_parameters: frame length, line length, max fps |
| FUN_00406b20 | SMIApp_InitializeSensorMode: skip rules and supported op-mode bits |
| FUN_00408f64 / FUN_00406a58 | Publish modes; insertion-sorted search list at ctx+0x2b3b8 |
| FUN_004049a4 | FindSensorMode (assembly checked) |
| FUN_004045d4, FUN_00404524, FUN_00402138 | Callers of FindSensorMode (cmd 0x3D, cmd 0x5B) |
| FUN_0041fb14, FUN_00420850, FUN_00420788 | SoC id → chip class (decides pixel-rate derating) |
| FUN_0040b1f4 → FUN_00417298 | cam_drv_get_camera_details (holds the DPCM-support flag) |
| FUN_0040b9a8, FUN_00407bc8, FUN_00418864 | Helpers read while tracing (saved for provenance) |

Model script: `reverse-engineering/dcc/dcc_mode_descriptors.py`. Its outputs:
- `reverse-engineering/reports/dcc-mode-table-vt4.txt` (default model, measured sensor limits since v0.5.4a);
- `dcc-mode-table-vt2.txt` (VT lanes 2, rejected, section 4);
- `dcc-mode-table-vt4-nodpcm.txt` (DPCM flag off, Q2).

## 3. Mode descriptor (FUN_00411f7c) `[V]`

For each DCC mode block, W10M captures these registers:
- PLL 0x0300–0x030F;
- line length 0x0342;
- scaler 0x0404/0x0405;
- binning 0x0900/0x0901;
- odd increments 0x0383/0x0387;
- window 0x0344–0x034F;
- format 0x0112;
- extclk 0x0136;
- lane mode 0x0114;
- stats 0x3123.

From them it fills the descriptor:

| Offset | Content |
|---|---|
| +0x00/+0x02 | Analog window W/H (x_end − x_start + 1, y_end − y_start + 1) |
| +0x04/+0x06 | Output size (0x034C/0x034E) |
| +0x58 | Format: 0x0A0A → 0 RAW10, 0x0808 → 1, 0x0A08 → 2 (DPCM 10→8), else 0xFF |
| +0x60 | Usage restriction: 0x200 if max fps < 12; \|0x9C if binned or subsampled |
| +0x64 | Lane mode (0x0114) |
| +0x6C / +0x70 | vt / op pixel clock kHz from the PLL, ×VT / ×OP lanes when the sensor reports a lane-based clock tree (0x1138 = 1) |
| +0x7C / +0x82 | Line length; op line length = ll × op / vt |
| +0x8A | Frame length (computed, section 5) |
| +0x94 | Max fps ×100 |
| +0x98 / +0x99 | Binning type (0x0901 if 0x0900 = 1, else 0x11); subsample nibbles |

Binned modes use the binned limit set (0x1700…). All others use the full-resolution set (0x1140…).

## 4. Clock tree and lane counts

- **OP lanes = lane_mode + 1 = 4** `[V]` (FUN_0041658c).
- **Lane-based clock tree** `[HW]`: the sensor reports 0x1138 = 1 (v0.5.4a, section 10). The DCC already pointed that way:
  - In every mode, the DCC link-rate register 0x0820 equals op_pix_clk(per lane) × bpp × 4. Example: mode 8: 148.8 MHz × 8 × 4 = 4761 Mbps = 0x1299.
  - So the PLL formula gives a per-lane clock that W10M multiplies by the lane count.
  - The per-lane CSI check (≤ 1300 Mbps, DAT_00460d84) then reads 1152–1190 Mbps, which fits the 4-lane link.
- **VT lanes = 4** `[HW]`: the sensor reports 0x1139 = 4 (v0.5.4a). This matches the timing derivation made before the read:
  - On v0.5.3 the sensor read back frame length 4106 and line length 6024 in DCC 4. Frames arrived every 53.7 ms (`CAMERA_ORIENTATION.md` §7).
  - VT 4: 4 × 115.2 MHz / (4106 × 6024) = 18.63 fps. This matches.
  - VT 2: 9.32 fps. This is rejected.
- **Derating applies** `[V]` code, `[H]` SoC id:
  - FUN_0041fb14 skips derating only for chip classes 0x10 and 0x17. SoC id 0xCF (207) maps to class 0x15.
  - 207 is MSM8994's id in Qualcomm's public socinfo tables `[H]`.
  - Derated pixel rate = (output W + 32) / op_line_length × op_clk.

## 5. Frame timing (FUN_004128cc) `[V]`

- min frame length = max(window H / (y_sub × y_bin) + min_frame_blank (0x114A), min_fll (0x1140)). Binned modes use 0x1700…
- fps ×100 = (vt_kHz × 1000 / fll) × 100 / ll.
- If the initial pixel-rate limit (DAT_0083b39c) is nonzero and below op/1000, the line length is stretched. On first power-up it is 0 `[H]`, so no stretching.
- **The DCC does not contain 0x0340.** W10M computes it from the sensor's limits.
- Measured on v0.5.4a `[HW]`: min frame length 234, min frame blank 86, binned min frame length 234. W10M uses the full-res min frame blank (0x114A) for binned modes too; 0x1708 is the binned min *line* blank `[V]` (FUN_0040f93c).
- So every DCC mode gets frame length = active lines + 86. The fps in section 6 are computed with these values, no longer upper bounds.

## 6. Which modes are published (FUN_00406b20) `[V]`

A mode is skipped for:
- an unsupported format;
- a lane mode ≠ 3;
- an extclk ≠ 9.6 MHz;
- a lane rate > 1300 Mbps.

Op-mode bits come from the inverted usage mask and the derated pixel rate:
- **RAW10 (code 2):** STILL if pix < 508,001 kHz; HS_STILL if the mode is slow-capable and pix < 465,001.
- **DPCM (code 7), or any format when the sensor reports no DPCM support:**
  - HS_STILL, PREVIEW, VIDEO and HS_VIDEO each need pix < 465,001.
  - HQ_VIDEO needs pix ≤ 320,000 (DAT_00449ca4).
  - Max fps ≥ 30 in an HQ mode sets bHqVideoSupported (ctx+0x2e738).
- With DPCM supported, **RAW10 modes are photo-only and DPCM modes carry preview and video.**

Result (VT 4, DPCM supported, sensor limits from v0.5.4a; frame length = active lines + 86):

| DCC | Window → output | Format | op MHz | Derated MHz | Max fps | Published as |
|---|---|---|---|---|---|---|
| 1 | 5344×3744 | RAW10 | 476.2 | 424.9 | 20.6 | STILL, HS_STILL |
| 2 | 5344×3008 | RAW10 | 476.2 | 424.9 | 25.5 | STILL, HS_STILL |
| 3 | 4992×3744 | RAW10 | 476.2 | 397.1 | 20.6 | STILL, HS_STILL |
| 4 (**ours**) | 5344×3008 → 2672×1504 bin2 | RAW10 | 460.8 | 206.8 | 48.1 | HS_STILL |
| 5 | 4992×3744 → 2496×1872 bin2 | RAW10 | 460.8 | 193.4 | 39.1 | HS_STILL |
| 6 / 7 | 2672×1504 / 2496×1872 crop | RAW10 | 460.8 | 206.8 / 193.4 | 48.1 / 39.1 | STILL, HS_STILL |
| 8 / 9 | 5344×3008 / 4992×3744 | DPCM | 595.2 | 531.2 / 496.4 | 31.9 / 25.8 | **not published** (over 465) |
| 10 | 5344×3008 → 2672×1504 bin2 | DPCM | 595.2 | 267.2 | 62.1 | VF, HS_STILL, VIDEO, HS_VIDEO |
| 11 | 5344×3008 → 2672×1504 bin2 | DPCM | 379.2 | 267.2 | 62.1 | VF, HS_STILL, VIDEO, HS_VIDEO |
| 12 | 4992×3744 → 2496×1872 bin2 | DPCM | 379.2 | 249.8 | 50.5 | VF, HS_STILL, VIDEO, HS_VIDEO |
| 13 | 2672×1504 centre crop | DPCM | 595.2 | 267.2 | 62.1 | + HQ_VIDEO |
| 14 | 5136×2896 → 1284×724 bin4 | DPCM | 595.2 | 130.0 | 122.0 | VF, HS_STILL, VIDEO, HS_VIDEO |
| 15 | 3584×2016 → 1792×1008 bin2 | DPCM | 595.2 | 180.2 | 90.3 | VF, HS_STILL, VIDEO, HS_VIDEO |
| 16 / 17 | 2672×1504 / 2496×1872 crop | DPCM | 379.2 | 170.2 / 159.1 | 39.6 / 32.1 | + HQ_VIDEO |
| 18 | 5344×3008 | RAW14 (0x0E0E) | — | — | — | skipped (format) |

The crop windows were checked in the raw DCC registers: DCC 13 and 16 read x 1336–4007, y 1256–2759, no binning, no scaler.

## 7. Search order and FindSensorMode `[V]`

- **Order** (FUN_00406a58): an insertion sort on window aspect (difference < 7 counts as equal), then window pixel count, **descending**. The widest aspect comes first, and within an aspect the largest mode comes first.
- **Match:** a mode qualifies when all three hold:
  - |requested aspect − output aspect| < 8;
  - its minimum frame interval ≤ the requested one (not checked for stills);
  - it has the op-mode bit.
- **Op-mode bit for video (opMode 4):**
  - interval < 31.25 ms → HS_VIDEO;
  - flag 0x10 in ctx+0x2E500 (the call's last stack argument) → VIDEO, without the HQ checks;
  - interval ≥ 38.461 ms and H > 720 → HQ_VIDEO;
  - bHq and 16:9 and H > 720 → HQ_VIDEO;
  - both HQ cases also need ctx+0x74 ≥ 720 or ctx+0x74 = 0;
  - otherwise VIDEO.
  - 800×448 is treated as 1280×720, but the aspect test keeps the original 800×448 value (178).
- **Tie rule** (corrected 2026-12-03 from the asm, section 7.1):
  - Preview and plain video take the first covering mode, then switch only to a covering mode with the **same zoom ratio (+0x8E8, the same field of view) and a lower op pixel clock** (+0x7C = op kHz × 1000). A crop mode with a lower clock does not win against a full-FOV mode.
  - Still, HS video and HQ video pick the **first** covering mode, which is the largest one of that aspect.
- **Zoom:** cmd 0x3D calls it with zoom 0.0 (literal at 0x402628). Cmd 0x5B passes the request's zoom.
- **Fallback:** with zoom 0.0, the **first** upscale candidate in search order (not the smallest factor); otherwise "Matching sensor mode not found".

### 7.1 Zoom ratios and the exact tie logic (2026-12-03, Ghidra asm, PC only) `[V]`

**Zoom ratios** (mode +0x8E0/+0x8E4/+0x8E8, float32):
- **FUN_004068bc** runs at the end of the mode-list build (FUN_00408f64, after the sort).
  - It walks the sorted list. A new group starts at an entry whose window aspect differs by ≥ 7 from the current group start.
  - The group's maximum window width/height are taken over the following entries that are within 7 of the start.
  - +0x8E0 = W / maxW, +0x8E4 = H / maxH, **+0x8E8 = 1.0f / +0x8E0**. So +0x8E8 is the field-of-view ratio: 1.0 for full-width windows (binned or not), 2.0 for the 2672×1504 centre crops.
- **FUN_00404de4** (ConfigResolution step 8, only while not streaming) rebases the ratios on the new current mode (DAT_0043f034 = the FindSensorMode result).
  - It applies to every entry whose window aspect is within 8 of the current mode's.
  - The current mode itself gets exactly 1.0.
- FUN_00406b20 writes 0.0 to +0x8E0/+0x8E4 when it builds a mode. The literal at 0x407480 is 0.0; the real values come later from FUN_004068bc.

**Loop state** (asm 0x404a8c–0x404cde). With z the request zoom:
- local_90 is 0xFFFFFFFF for the pixel-rate criterion (preview, plain video), else 0. Both branches share it.
- Covering branch (output ≥ request):
  - The first covering mode (s16 = 0.0, z = 0 or z = its zoom) becomes the pick. If local_90 = 0 the loop ends there; otherwise local_90 = its clock and s16 = its zoom.
  - A later mode replaces it if (z ≥ zoom and s16 < zoom) or (zoom = s16 and clock < local_90).
- Upscale branch (output smaller, at least the minimum W/H):
  - factor = max(reqW/W, reqH/H) in float32.
  - If factor < s17 (initially 1e9), or it is equal and the clock is lower, then:
    - if s19 = 0 and (z = 0 or z = zoom): take this mode and set s19/s17/local_90;
    - also take it if z ≥ zoom and s19 < zoom.
  - **With z = 0 only the first upscale candidate is ever taken.** That candidate also overwrites local_90 with its clock.
- The covering pick wins over the upscale pick. The log prints the factor as `u32(factor × 1000.0f)`.

**Float32 elsewhere:** the FUN_00406b20 derate is `u32((float)(W+32) / (float)op_ll * (float)op_kHz)` (vcvt toward zero; asm 0x406e26–0x406e44).

**Effect on the model** (`dcc_mode_descriptors.py`, now float32-faithful, with `zoom_initial`/`zoom_rebase`):
- No table row changed (the float32 derate gives the same values).
- The picks for preview, photo, 720p/1080p video and the interim RAW10 set are unchanged.
- One pick changed: 4K video with DPCM is now **DCC 13** (the first 2672×1504 crop in search order), not DCC 16.

Picks from the model (VT 4, DPCM supported):

| Request | W10M mode |
|---|---|
| Preview 800×600 @30 (what the ARM64 AVS asked for) | DCC 12, 2496×1872 binned DPCM |
| Preview 1920×1080 @30 | DCC 11, 2672×1504 binned DPCM |
| Photo 4:3 (any size up to 4992×3744) | **DCC 3, 4992×3744 RAW10** |
| Photo 16:9 (any size up to 5344×3008) | **DCC 2, 5344×3008 RAW10** |
| Video 1280×720 @30 | DCC 11 |
| Video 1920×1080 @30 (HQ) | DCC 13, 2672×1504 crop |
| Video 1920×1080 @60 (HS) | DCC 10, 2672×1504 binned |
| Video 3840×2160 @30 / @24 | upscale of DCC 13 2672×1504 crop ×1.437 (first upscale candidate, section 7.1; Q4) |

## 8. Open questions

- **Q1. Sensor limits: ANSWERED `[HW]`** (v0.5.4a, section 10). Lane-based clock tree, 4 VT lanes, min frame length 234, min frame blank 86, min line length 6024 (= the DCC line length), binned limits equal to the full-res ones.
- **Q2. DPCM-support flag: sensor side ANSWERED `[HW]`, W10M bit mapping still `[H]`.**
  - Where W10M reads it: FUN_00406b20 tests bit 2 of a word in the camera-details static-info struct (DAT_008390c8, filled by cam_drv_get_camera_details → FUN_00417298 → the sensor-type function table).
  - The sensor's data-format descriptors (0x00C0…) list 7 formats: 0x0808, 0x0A06, **0x0A08** (DPCM 10→8), 0x0A0A, 0x0C0C, 0x0E0E, 0x0C08. So the sensor supports DPCM 10→8, and the DCC programs it in 10 of 18 modes.
  - Not traced: the exact descriptor → bit 2 mapping inside the sensor-type table. If the bit were clear, RAW10 modes would also get preview/video bits and 1080p30 HQ would move to DCC 6 (`dcc-mode-table-vt4-nodpcm.txt`).
- **Q3. Initial pixel-rate limit (DAT_0083b39c):** taken as 0 on first power-up. If it were set, full-width DPCM modes 8/9 would get their line length stretched and could become video modes.
- **Q4. 4K:**
  - In the model, no mode supports native 3840×2160 video, and full-width DPCM is over the 465 MHz VFE limit after derating.
  - The upscale tie rule is now checked (section 7.1): with zoom 0 the first candidate wins. Still open: the AVS's minimum-size fields (+0x28/+0x2C) and whether W10M's 4K path used cmd 0x5B with a non-zero zoom.
- **Q5. Chip class:** the SoC id → class lookup (FUN_00420850, MMIO 0xFD510000 + 0x2028, table at 0x460dd0) is not decoded. MSM8994 = id 207 is from public tables `[H]`.

## 9. Plan for W10M parity (each phone step needs approval)

**v0.5.4a, read-only static info: DONE** (section 10).
- At boot detection, reads the W10M static-information register set and the 0x00C0… format descriptors over CCI, the same way identity is read. Publishes them under Detection.
- No register writes and no streaming change.

**v0.5.4b, W10M mode table and selection.**
- Build the published mode list from the DCC exactly as in sections 3–6, using the real limits from v0.5.4a.
- Answer the AVS's mode requests (cmd 0x3C SET; cmd 0x3D/0x5B search) with FindSensorMode.
- Program the chosen DCC block.
- Compute and write frame length 0x0340 (and the line length) per FUN_004128cc.
- Serve cmds 0x0E/0x11/0x15/0x16/0x1C and the CSI settings (lane rate, data type 0x2B RAW10 / DPCM) from the selected mode, not from the fixed mode-4 constants.

**Risks** `[H]`:
- Preview/video in W10M uses DPCM (10→8) modes. Our CSI receiver and the AVS format command have only been tested with RAW10. A first step can keep the RAW10 modes for photos (DCC 2/3) and add DPCM afterwards.
- The full-res RAW10 photo path has not been exercised on the ARM64 ISP yet.

## 10. v0.5.4a: the sensor's static information, read on the phone (2026-12-02, user approved) `[HW]`

**Build:** sensor driver 0.5.4.0, test-signed. Release `.sys` SHA-256 `2B5FA83DB8797895FB4E3C462D35839221903240EBF3F9B401F41241BCB95BA4` (216,672 B); Debug `81A80BFD…1637` (252,512 B). MSBuild 0 errors; package verifier PASS for both (new check: the static-info reader has one CCI read site, no write, and covers the full W10M register list).

**Driver change:** `LumiaSensorReadStaticInfo` (`sensor.c`) runs at boot detection right after the frame-format read, rear sensor only. It makes 79 CCI reads: the W10M register list (FUN_0040f1a8 → FUN_0040f93c; u32 registers as two u16 halves) plus 0x00C0–0x00FF. It writes nothing and cannot fail detection. Results go under Detection: `StaticInfo1120`, `StaticInfo1700`, `DataFormat00C0` (register images), `StaticInfo1B04`, `StaticInfo1A00`, decoded `LaneClockTree`, `VtLanes`, `MinFll` … `BinMinLineBlank`, and `StaticInfoStatus` / `ReadCount` / `FailCount`.

**Phone:**
- Installed as `oem212.inf`. The System32 hash matches. v0.5.3 is kept in `C:\Data\Lumia950XLSensor-Stage2\backup-v053\`.
- The install rebind and the armed reboot (boot 07:26 phone time) gave identical values: `StaticInfoStatus = 0`, 79 reads, 0 failures.
- No event 41/1001/6008 after the reboot and no new minidump.
- Logs: `testing/logs/camtrace-2026-12-02-v054a/`. Decoded values: `static-info-decoded.txt`.

| Register (W10M log label) | Value |
|---|---|
| 0x1138 lane-based clock tree / 0x1139 VT lanes | **1 / 4** |
| 0x1140 / 0x1142 frame length min / max | **234** / 65535 |
| 0x1144 / 0x1146 line length min / max | 6024 / 32752 |
| 0x1148 min line blank / 0x114A min frame blank | 520 / **86** |
| 0x1700–0x1708 binned frame length, line length, min line blank | 234–65535, 6024–32752, 520 (same as full res) |
| VT sys / pixel clock freq (float MHz) | 100–1200 / 30–150 |
| VT sys / pixel clock divider | 2–4 / 4–10 |
| OP sys / pixel clock freq (float MHz) | 200–1500 / 30–150 |
| OP sys / pixel clock divider | 1–2 / 6–14 |
| 0x1180–0x1186 X / Y address range | 0–5343 / 0–4015 |
| 0x1188–0x118E output size min / max | 256×144 / 5344×4016 |
| 0x1B04 (bit0 mechanical shutter, bit1 OIS) / 0x1A00 | 0 / 0 |
| 0x00C0 model type 1, 0x00C1 = 7 descriptors | 0x0808, 0x0A06, **0x0A08**, 0x0A0A, 0x0C0C, 0x0E0E, 0x0C08 |

What this settles:
- The lane-based clock tree and 4 VT lanes are now read, not inferred. The section 4 model holds.
- The DCC modes stay inside the sensor's own limits: per-lane VT/OP pixel clocks are 94.8–148.8 MHz (limit 150), and the per-lane OP sys clock (link rate) is 758–1190 MHz (limit 1500).
- With W10M's frame length (active lines + 86), the max fps in section 6 are now real values. The mode picks in section 7 do not change.
- The sensor lists DPCM 10→8 (0x0A08), so W10M's "DPCM supported" path is the expected one (Q2).
- The full pixel array is 5344×4016. The DCC's largest window uses 3744 lines of it.
- The sensor itself reports no OIS (0x1B04 = 0). W10M's OIS flag comes from this register, so OIS must be a separate module (not traced here).

**Regression check** (`MediaCapture-Test.ps1`, preview pin, NV12 2560x1440, same armed boot), compared with v0.5.3:
- 151 frames in 15 s; median gap 53.7 ms (18.6 fps sensor rate), unchanged.
- `SessionPowerStage = 5`, `SessionGpioCount = 8`, `SessionStartStage = 6`, `SessionOrientationReadback = 3`; no failure.
- `StreamFrameLength` still reads back 4106. v0.5.4a does not change streaming; writing 0x0340 is v0.5.4b.
- The saved frame (`v054a-frame100.jpg`) shows a real but dark scene. The scene lighting at the time is not known.

**Next (needs approval): v0.5.4b**, section 9. Build the W10M mode table from these limits, answer the AVS requests with FindSensorMode, switch DCC modes per request, and write the computed frame length (e.g. DCC 4: 1590 lines → 48.1 fps max, against 4106 lines / 18.6 fps today).

## 11. Phase 0 for v0.5.4b: how the ARM64 AVS asks for a mode, and what W10M does with it (2026-12-02, PC only)

Labels as above. Sources:
- ARM64 AVS: `analysis/decompiled/qccamavs8994.arm64.sys.c`.
- W10M ARM32 AVS: new full dump `analysis/decompiled/qccamavs8994.arm.sys.c`, made with `CameraDumpAllDecompile.java`, read-only. It holds 690 functions, so auto-analysis did not cover the whole binary.
- W10M sensor: `ghidra/targeted/qccamrearsensor_primarySMIApp8994.arm.sys/modes/phase0/` (dispatcher, 0x1C handler, switch callbacks) and `phase0/defined/00407544` (SetSensorModeOffLine, function defined at its real entry).
- The ARM64 sensor drivers in the package are 7,936-byte stubs (same hash as the core stub). So W10M's ARM32 AVS + ARM32 sensor are the only real pair to copy.

### 11.1 ARM64 cmd 0x3C is W10M's cmd 0x3D ConfigResolution, renumbered and cut to 0x28 bytes

W10M's own AVS sends ConfigResolution as **cmd 0x3D, 0x30 bytes** `[V]`. Both senders in the partial dump are diagnostics:
- `CameraDiagnostics::SetSensorMode` (FUN_0040b558);
- `SelfTest_SensorIfTest`, which sends cmd 0x02 (stream start) right after.

Its normal preview path is not in the dump. The ARM64 AVS fills its 0x28-byte cmd 0x3C in `CPreviewConfigurer::Configure` (FUN_140041518; request = configurer +0x7B8). The fields line up:

| Off | W10M 0x3D: use in the sensor `[V]` | W10M diag value | ARM64 0x3C: source `[V]` | v0.5.4a `[HW]` |
|---|---|---|---|---|
| +0x00/+0x04 | W/H → FindSensorMode. **0 in either → "Error in ConfigResolution", status 0xE** | mode-list summary W/H | settings vt+0xAD0 (FUN_14004e5a8): largest *enabled* output channel, from FUN_14004e140 | **0 / 0** |
| +0x08 | opMode → FindSensorMode; 2 = still (ctx+0x66 = 0) | 2 | capture type: 1 preview/video, 4 ZSL (photo, or video with ZSL), 8 burst, 0x10 HDR | 1 |
| +0x0C | → ctx+0x40 | 1 | settings vt+0x80 (FUN_140046780): a Q8 value (float × 256.0) or a table entry | 768 |
| +0x10 | → ctx+0x48 | 200 | settings vt+0x90 (FUN_1400468d8) | 900 |
| +0x14 | not read in ConfigResolution | (unset) | constant 1 | 1 |
| +0x18 | FindSensorMode stack argument (not used in the paths read) | byte 0 | settings vt+0xA68 | 1 |
| +0x1C | **max allowed frame interval µs**: the FindSensorMode filter (mode MinFrameInterval ≤ it, except stills) and mode +0x8D8 → the wanted frame rate (11.3) | summary MinFrameInterval | settings vt+0xA70 | 33333 |
| +0x20/+0x24 | not read in ConfigResolution | summary crop ÷ output floats | constant 1.0f / 1.0f | 1.0 / 1.0 |
| +0x28/+0x2C | FindSensorMode r3 / stack: the minimum W/H an upscale fallback must reach | (unset) | none (the struct ends at 0x28) | none |

What follows:
- The interval (+0x1C) and size (+0x00/+0x04) sit where W10M expects them. The 0x3C SET is the ConfigResolution call to copy `[V]` (layout), `[H]` (that the ARM64 build kept the meaning).
- **The capture-type enum differs from W10M's opMode.** The ARM64 0x3C never sends 2 (still) in the preview path. **Correction (§11.8) `[HW]`:** the snapshot SET does send type 2. The ARM64 0x1C input does use W10M's bits (0 → 1 preview, 1 → 4 video, 2 → 2 still). Mapping 0x3C type → FindSensorMode op mode is therefore an adaptation: 1 → preview, or video when a video pin is enabled; 4 (ZSL) / 8 (burst) / 0x10 (HDR) → still `[H]`. A ZSL session streams the photo-resolution mode continuously. Phase 0.4 (the phone photo test) would show what a photo session really sends.
- +0x0C/+0x10 (768/900): their ctx+0x40/+0x48 consumers were not traced. They are not used by mode selection or SetSensorModeOffLine. Record them; don't act on them.
- **The 0×0 size.** At Configure time no output channel was enabled yet, so the largest-enabled search returned nothing. W10M would answer such a request with 0xE. The ARM64 AVS treats a failed 0x3C SET as fatal (`SENSOR_AVS_CONTRACT.md`), so v0.5.4b must accept it and take the size from elsewhere (11.2).

### 11.2 Where the ARM64 AVS sends the size after the pins are enabled `[V]`

- **cmd 0x0E** (in 0x14): `{W, H, op, flag byte, interval}`. Built in two places:
  - FUN_14004afd0 and its siblings (the GetFutureSensorResolution getters, one per output field): W/H/interval/byte from settings vt+0xAD8 = FUN_14004e6b8. That is the same largest-enabled-output search as +0xAD0, plus the interval and a flag byte. **op is the constant 2.**
  - FUN_140046360 (settings vt+0x40, the zoom path in `SENSOR_CMD_0E_ZOOM.md`): the largest W and largest H over output channels 1–3 (settings vt+0xAB8 records for capture modes 0/1, vt+0xAB0 records for mode 2). It does not check the channels' enabled flags. op = 1/4/2 for capture mode 0/1/2.
  - v0.5.4a recorded 2 requests before the 0x3C SET and 5 after. The last was `{2560, 1440, 2, 0x01, 33333}` `[HW]`: the preview pin's size, so the pin was enabled by then.
- **cmd 0x4B** (8 bytes, once per preview start) = W/H of the first enabled output channel (1, 2, 3, 10, 11, 12) whose format record has its "video capture" field (+0x2C) = 1. 0×0 when there is no recording pin (FUN_14004dfe8, " Video capture resolution not found") `[V]`. v0.5.4a received it once; its payload was not recorded.
- W10M ignores the 0x0E request (`SENSOR_CMD_0E_ZOOM.md`), and its 0x4B is a different command. So on ARM64, **using the 0x0E request size when the 0x3C size is 0×0 is an ARM64 adaptation, not W10M behaviour**. Use only W/H/interval from it; its op field is constant 2 in the getter path, so it must not select the op mode `[H]`.

### 11.3 W10M's mode switch (ConfigResolution FUN_00403a10 and the ctx callbacks) `[V]`

Callback table (FUN_0040a4b8; Thumb addresses −1):

| ctx slot | Function | Role |
|---|---|---|
| +0x2E770 | FUN_00407544 | **SMIApp_SetSensorModeOffLine**(ctx, wrapper index) |
| +0x2E774 | FUN_004074fc | fill the channel records of a wrapper mode (2 channels) |
| +0x2E778 | FUN_00409afc | SMIApp_StartStream: `cam_drv_mode_control(STREAMING, mode id +0x90C)` of CurrentSensorMode (+0x2B7F8) |
| +0x2E77C | FUN_00409c10 | `cam_drv_mode_control(SW_STANDBY, 1 if ctx+0x2E737 else 2)` |

Sequence in ConfigResolution after FindSensorMode succeeds:
1. ctx+0x66 = (opMode != 2).
2. If the sensor is **not streaming** (ctx+0x2E736 = 0) **or the new mode's output size differs** from the current one: FUN_0040323c.
   - Takes the mutex.
   - Sets +0x2E737 = 1 and calls SW_STANDBY(1).
   - Waits 1000 (FUN_0041fa84).
   - If the stream state (+0x544) is 3 and the interface is CSI, reconfigures the CSI PHY (FUN_0041ed44).
   - Releases the mutex and sets state +0x544 = 2.
3. Otherwise (streaming, same output size): SW_STANDBY(2) only, without a state change.
4. Mode +0x8D8 = request +0x1C (max frame interval). Then: +0x9C = 1, +0xA0 = opMode, ctx+0x40/+0x48 = request +0x0C/+0x10.
5. **SetSensorModeOffLine(ctx, 0)**:
   - The first call is a "trial call"; it does nothing except for capture types 5/7.
   - Because the trial returns success, +0x9C = 0 and it is called again as the "Real call".
   - The real call builds the `cam_drv_config` request (FUN_0040b340):
     - mode id;
     - **wanted frame rate ×100 = 100,000,000 / mode +0x8D8**: 0 → 1500 (15 fps). For a STILL capture (type 2) it uses the mode's MinFrameInterval (+0x8A8) instead, which means the mode's fastest rate. HFR video uses a fixed rate.
     - min frame blanking;
     - exposure time / analog and digital gain from ctx+0x50/+0x4C (stills: +0x58/+0x54);
     - orientation bits;
     - flash and bracketing for stills.
   - Then FUN_00407bc8 stores the library's result in the wrapper entry: frame/line length, max coarse integration +0x8A4, frame interval +0x8D0, crop ratios.
6. Log "Sensor mode switch, mode %d => mode %d". The result's frame/line length and max coarse integration are copied to ctx+0x2CEE8..+0x2CEF0.
7. CSI configuration (lanes, settle count, DDR clock, per-channel nPIDataRatePPS), as in §2/`SENSOR_STREAMING_W10M.md`.
8. If not streaming: FUN_00404de4. It only recomputes the zoom ratios (+0x8E0/+0x8E4/+0x8E8) of the modes with the same frame-rate class. It writes no registers.

The sensor registers are written by the library at **STREAMING** (cmd 0x02 → FUN_00409afc), not by ConfigResolution itself.

**Frame length follows the requested interval** (cam_drv_SMIApp_calculate_frame_rate_parameters FUN_004128cc, "Wanted / Required / Actual frame rate"):
- `min_fll = max(active lines + min frame blank, sensor min fll)`. The client's min frame blanking replaces the sensor's when it is larger.
- `required_fll = (vt_kHz × 1000 / wanted_fps×100) × 100 / line_length`.
- `fll = required_fll`, raised to `min_fll` if it is below that ("Setting frame rate to fastest value that can be reached"). Above the max frame length, the line length is stretched to its max first, then the frame length is clamped.
- Actual fps ×100 = vt / (fll × ll).

Worked example (DCC 4, vt 460,800 kHz, ll 6024, preview interval 33333 µs → wanted 3000):
- 460,800,000 / 3000 = 153,600; × 100 / 6024 = **2549 lines → 30.00 fps**.
- So v0.5.4b preview should write **0x0340 = 2549, not 1590**. 1590 lines (48.1 fps) is what a still request gets (fastest rate).
- Today the sensor runs at 4106 lines (18.6 fps).

### 11.4 W10M cmd 0x1C handler (FUN_004032f8) `[V]`

- In: a u32 op bit, exactly 4 bytes: 1 preview, 2 still, 4 video, 8 HS still (mapped to 1–4 internally; anything else → 0). Out: exactly 0x7F34 = 4 + **20** × 0x65C.
- Calls +0x2E774 for CurrentSensorMode. Then walks **all 20 wrapper entries in wrapper (CDCC) order** and lists each one whose op bits (+0x94) contain the requested bit. There is **no 7-entry cap**: that cap is an ARM64 AVS limit (0x1DA8 = 4 + 7 × 0x43C).
  - With DPCM, 8 modes carry the preview bit (DCC 10–17). The ARM64 limit would drop the last one in wrapper order (DCC 17) `[H]` (what to do there is a Phase 1 choice).
- Summary record (the ARM32 mode entry dwords 0x182…; its first 0x38 bytes have the same layout as the ARM64 summary at +0x404):

| Summary off | W10M value | Our v0.5.4a value |
|---|---|---|
| +0x00/+0x04 | output W/H (+0x880/+0x884) | same |
| +0x08 | H + black/dummy top/bottom lines (ExtraPixelInfo bytes +0x8F6/+0x8F7/+0x8FE/+0x8FF/+0x906/+0x907) | **frame length (4106)** |
| +0x0C | W + black/dummy left/right pixels | **line length (6024)** |
| +0x10..+0x1C | first/last line and pixel offsets of the active area | 0 |
| +0x20 | **MinFrameInterval µs** (+0x8A8 = 100,000,000 / max fps×100) | **pixel rate kHz** |
| +0x28/+0x2C | zoom ratios (+0x8E0/+0x8E4, floats) | 0 |
| +0x30/+0x34 | analog crop ÷ output (+0x8B8/+0x8BC, floats: 2.0 binned, 1.0 full) | **fps float** |

- Stream records (0x60 stride on ARM32, 0x40 on ARM64) also carry MinFrameInterval at +0x20 (channel +0xE0 = +0x8A8, FUN_00406b20).
- The ExtraPixelInfo values come from the descriptor (FUN_00406b20 logs `black_pixels_left` etc.). They were not computed here; if they are 0, +0x08/+0x0C are just H/W `[H]`.
- Our +0x08/+0x0C/+0x20/+0x30/+0x34 differ from W10M. The ARM64 VFE uses +0x08 − H (`AVS_MODE_LIST_LAYOUT.md`), so changing these is a separate, tested step in Phase 1, not a silent fix.

### 11.5 What changes in the v0.5.4b plan

- Request handling = W10M ConfigResolution on the ARM64 0x3C SET:
  - FindSensorMode(op from the capture type, W/H, interval +0x1C).
  - Size 0×0 → accept with status 0 and keep the current mode, then take W/H/interval from the next cmd 0x0E request (labelled adaptation).
- Frame length = calculate_frame_rate_parameters with the wanted rate from the interval: 2549 lines for 30 fps preview in DCC 4, min frame length for stills.
- The switch rules (stop and reprogram when the output size changes; SW_STANDBY(2) only when it does not) and "registers are written at STREAMING" carry over to stream start (cmd 0x02).
- Mode list (0x1C): W10M field values (MinFrameInterval at +0x20, crop ratios at +0x30/+0x34, H/W + extra lines) behind a switch, with a before/after phone test.
- Still open: ctx+0x40/+0x48 (request +0x0C/+0x10); ExtraPixelInfo values. What the ARM64 AVS sends for a photo: see §11.6.

### 11.6 Phase 0.4: photo observation on the phone (2026-12-02, user approved) `[HW]` + `[V]`

Evidence: `testing/logs/camtrace-2026-12-02-v054b-phase0/` (`mediacapture-photo-1.txt`, `mediacapture-photo-2.txt`, `camtrace-photo.etl`, `decoded-photo.txt`, pre/post Detection dumps). Installed driver v0.5.4a, armed boot of 07:26, no system change.

**Run `[HW]`:** `MediaCapture-Test.ps1 -Photo`, twice (run 1 without a trace and with a 60 s timeout; run 2 under a temporary ETW session and with a 30 s timeout). Both runs gave the same result:
- Preview: MediaFrameReader NV12 2560×1440, 42 frames.
- Photo: `SetMediaStreamPropertiesAsync(Photo, NV12 4160×3120)` (the largest advertised format), then `CapturePhotoToStreamAsync(JPEG)`.
- **The photo never completes** (timeout). Preview stops for the photo and does not come back (1 frame after the photo). No crash, no bugcheck; the phone stayed on the same boot.

**Sensor commands for the photo (AvsLog) `[HW]`:**
- 0x03 stop → 0x0E ×4 (0×0) → 0x12 → 0x1F (we return 0x14; the AVS tolerates it) → **0x3C SET, capture type 2 (still), W/H 0×0**, [3] = 1172, [4] = 1848, interval 66,666 µs (15 fps) → 0x11, 0x22 (0x14), 0x0C ×2, 0x22, 0x11, 0x17/0x10 ×3 → nothing more.
- **No cmd 0x02 (sensor start).** The request is identical in both runs: `00000000 00000000 02000000 94040000 38070000 01000000 0180D22D 6A040100 0000803F 0000803F`.

**Where the AVS stops (`decoded-photo.txt`) `[HW]`:**
- 12,583 ms: still pin STOP → ACQUIRE → PAUSE → RUN; 12,601 / 12,643 ms: "Snapshot Triggered".
- 12,670 ms: `StopVideo` (preview stopped), then `SetStillOutputFormat outputChannel = 2, bEnable = 1, nWidth=0, nHeight=0`, "VFE Output Channel (2) is configured for STILL. **0 x 0**".
- `OnStartStill` → `Snapshot Starts` → `GetFocusBracketingInfo() failed with result 20` (tolerated) → `Snapshot:Configure Sensor` (the 0x3C SET above) → `Configure Flash Ends` → **`Snapshot:Configure VFE Starts`** (12,672.5 ms).
- ISPIF config, PIX clock 460.8 MHz, `VFE_CMD_ID_OPERATION_CONFIG`, then `width=2672, height=1504` twice (12,673.4 ms).
- **Then nothing from the AVS for 32 s**, until the client disposes MediaCapture (44,622 ms). There is no `CAMIF Config` and no `Configure VFE Ends`.
- In the working preview Configure VFE of the same trace, `CAMIF Config` follows the second `width=` line in the same 0.1 ms.

**Root cause, step by step:**
1. **The stop is the CAMIF divide-by-zero trap again `[V]`.**
   - `CAMIF Config` is logged at the end of `FUN_140094508`.
   - Before that log, `FUN_140094508` calls `FUN_1400946e8` (first `width=` log, `FUN_1400ad720`), then `FUN_1400948f8` → `FUN_140094310` (second `width=` log).
   - `FUN_140094310` then reads VFE output channels 0, 1, 2, 3 and 8 (vtable +0xA90), takes the minimum width and height over the enabled channels 1/2/3, and divides by them. A zero divisor hits `SoftwareBreakpoint(0xF004)`, the ARM64 integer divide-by-zero trap.
   - The still channel 2 was enabled at 0×0 `[HW]`, so the minimum width is 0.
   - This is the same site that raised the caught 0xC0000094 in v0.4.18 (`VFE_OUTPUT_SIZE_CLAMP.md` §1). On this path the AVS logs nothing for the exception. That the trap fired is therefore `[H]`, but strongly supported: the last log is the one just before the divide, the divisor is 0, there was no bugcheck, and the earlier case was caught too.
2. **The still pin is 0×0 although the app asked for 4160×3120.**
   - Pin creation at 715 ms logs `[WPB_STILL] pinSize=(W:0, H:0)` with `biSizeImage=19468800` = 4160 × 3120 × 1.5 (NV12). The KS format really was 4160×3120 `[HW]`.
   - `CPin::InitializeVideoInfoHeader` (`FUN_1401eb340`) clamps the still pin (type 1) to filter +0xAC/+0xB0 when both are smaller than the KS format `[V]`. Here both are 0, so the pin becomes 0×0.
3. **Filter +0xAC/+0xB0 is the sensor's "max still size" from detection `[V]`.**
   - `FUN_1401d5a48` (sensor location 4/5) → `CaptureDevice::GetSensorInfo` (`FUN_140019550` → `FUN_14002ecf0` → `FUN_14003c480`) copies the cached sensor record. Record +0x4C/+0x50 → filter +0xAC/+0xB0; record +0x54 → filter +0xB4, which is compared with 0x8236 (33,334 µs) to set filter +0x27C bit 0.
   - The record is filled once, by detection at boot (`FUN_14003bf68`): **cmd 0x16 reply +0x2C/+0x30** → +0x4C/+0x50 (`FUN_14003bc68`, 0x44 bytes) and **cmd 0x15 reply +0x04** → +0x54 (`FUN_14003bc18`, 0x14 bytes).
4. **Our driver answers those detection calls with zeros `[V]` source, `[HW]` v0.4.20.** Since v0.4.20, cmd 0x15/0x16 return W10M's open-state zeros until the session's first 0x3C SET. Detection runs at boot, outside any session (7 calls, no cmd 0x00), so it always gets zeros (`AvsGeometryGated 1` at detection, `VFE_OUTPUT_SIZE_CLAMP.md` §9).
5. **W10M has no such clamp `[V]`.** The W10M ARM32 AVS `CPin::InitializeVideoInfoHeader` (`FUN_004b22bc`) copies the KS format width/height without any limit. With W10M's AVS, the still pin keeps the requested size whatever the sensor returns in its open state. The 0×0 still pin is an effect of the ARM64 AVS's extra clamp meeting our W10M-faithful zeros. It is not W10M behaviour.
6. **v0.4.19 already served cmd 0x16 at detection `[HW]`.** The still pin was then 4160×3120. The Camera-app failure in that test was traced to the Store updating the Camera app (`VFE_OUTPUT_SIZE_CLAMP.md` §10), so there is no evidence that a non-zero detection reply does harm.

**Other users of these detection values `[V]`:** the other `GetSensorInfo` callers read the capability fields (exposure, focus, FOV, OIS, video HDR). Besides the still clamp, only `CStillPin::SetRawFrameFormat` (RAW stills, `FUN_1401ef170`) uses the size.

**Proposed fix (needs approval: build, install, armed reboot):**
- In cmd 0x16 outside an open session (before the first cmd 0x00, or after cmd 0x01 close), return +0x2C/+0x30 = the crop size we already serve after the SET (5344×3008). Keep every other field zero.
- Inside a session, keep the v0.4.20 gate unchanged (zeros until the 0x3C SET).
- cmd 0x15 stays zero at detection. Its +0x04 only sets filter +0x27C bit 0, which the photo does not need.
- Label: **ARM64 adaptation, NOT W10M**. W10M's AVS has no still clamp, so any value that does not clamp the advertised photo sizes gives W10M's pin behaviour. A format is clamped only if it is wider than 5344 and taller than 3008, which means more than 16 MP. The largest of the 20 advertised photo formats is 4160×3120 (13 MP, chosen by area from all 20) `[HW]`, so nothing is clamped.
- Expected: `[WPB_STILL] pinSize=(W:4160, H:3120)`, and the still channel configured at the requested size. The CAMIF divide then has a non-zero divisor.
- **Built 2026-12-03 as v0.5.4a1** (DriverVer 0.5.4.1; not installed or tested yet). The session flag is set at cmd 0x00 open and cleared at cmd 0x01 close. The new Detection counter `AvsGeometryDetectionServed` counts the out-of-session replies (`V054B_MODE_SWITCH_PLAN.md` §4). **Installed and tested 2026-12-03: §11.7** (1920×1080 photo passes; 4160×3120 fails in the main scaler).

**What it does not fix `[H]`:** the photo still comes from the current binned 2672×1504 mode. A 4160×3120 still would need a vertical upscale (3120 > 1504) that the VFE may not do. The first test after the fix should therefore use a photo size inside 2672×1504 (for example the advertised 1920×1080) and then 4160×3120. Full-resolution stills need the v0.5.4b mode switch.

**Still open:**
- The 0x3C type-2 request and the four 0x0E requests in the snapshot path carried 0×0. With a non-zero still pin they should carry the still size `[H]`, which v0.5.4b's request handling needs. **Answered in §11.7 `[HW]`:** with the fix, the 4160×3120 snapshot's 0x3C and 0x0E carry 5344×3008 (our max still size), not the pin size.
- The largest photo the ARM64 AVS advertises is 4160×3120 by area (the client printed 12 of the 20 formats; the largest 16:9 among them is 4192×2358) `[HW]`. The W10M sizes 4992×3744 and 5344×3008 are bigger, so they cannot be in the list. Where the list comes from is not yet known.

### 11.7 v0.5.4a1 on the phone: the first photo (2026-12-03, user approved) `[HW]`

Evidence: `testing/logs/camtrace-2026-12-03-v054a1/`:
- `install.txt`, `boot-health.txt`, `pretest-detection.txt`, `posttest-detection.txt`;
- `mediacapture-photo1080.txt`, `mediacapture-photo4160.txt`;
- `camtrace-photo1080.etl` / `camtrace-photo4160.etl` and their `decoded-*.txt`;
- `photo-1920x1080.jpg`.

Installed `oem213.inf` (DriverVer 0.5.4.1; the bound `.sys` SHA-256 `ED7ADB92…D8772185` matches the build). Armed reboot at 20:35 phone time.

**Boot `[HW]`:**
- Clean. The only event is the 1074 restart we asked for: no event 41/1001/6008 and no new dump.
- `AvsProbeArmed` was consumed (0).
- Detection: `AvsProbeActive` 1, `AvsCallTotal` 7, **`AvsGeometryDetectionServed` 1** (the boot cmd 0x16 received the 5344×3008 max still), `AvsGeometryGated` 0.

**Test 0a: 1920×1080 photo — PASS `[HW]`**
- Pin creation logs `[WPB_STILL] pinSize=(W:4160, H:3120)` (it was 0×0 with v0.5.4a). When the app sets the photo format it becomes `pinSize=(W:1920, H:1080)`.
- Snapshot: `SetStillOutputFormat outputChannel = 2 … 1920×1080`. `Snapshot:Configure VFE` passes `CAMIF Config` (left window 2672×1504) and ends 15 ms later. The VFE main scaler maps 2672×1504 → 1920×1082 (then a crop to 1080); CPPZoom is 1.0.
- ISP: `isSnapshotFrameCaptured = 1`, `outputPath = 1`.
- `[WPB_STILL] Received still image. Frame ID = 1` arrives 237 ms after `Snapshot Starts`, and `Snapshot Ends` at +483 ms.
- Sensor commands across the photo: cmd 0x03 +2, 0x02 +2 (the snapshot stream start, then the preview restart), 0x3C SET +2.
- Client: `CapturePhotoToStreamAsync OK in 1,099 ms, 174184 bytes`.
  - The file is a baseline JPEG: SOF0 1920×1080, 3 components, a 12.5 KB EXIF block, valid EOI.
  - Preview resumed (44 frames after the photo). No crash.
- **The image** is a real scene (floor tiles and objects). It is dark and posterized, with a green/magenta cast and strong corner fall-off.
  - Likely causes `[H]`: the fixed exposure (no AEC) and the snapshot-path ISP settings. Not investigated.
- **New AVS messages compared with the failed run** (all tolerated):
  - EXIF tags 0x920A, 0x9202 and 0xA405 (focal length, aperture, 35 mm focal length) are left empty because `m_sensorData.GetFocalLength()` returns 20.
  - `CompleteFrame() failed 0xc0000001` appears twice at preview start ("Can not find matching external buffer"), before the photo.

**Test 0b: 4160×3120 photo — FAIL, as expected (§11.6) `[HW]`**
- Still channel 2 is configured at 4160×3120 (interval 66,666 µs), and `CAMIF Config` passes (2672×1504).
- `GetMaxCropFactor: inputSize 2672×1504, output 5344×3008` gives `maxCropFactor = 50000/100000` (a 2× upscale), with `CPPZoom = 200000`.
- **`CSnapshotConfigurer::ConfigureMainScaler failed = 14`**, then `Error configuring Service: Configurer Type: 43, Result 14`, then `OnStartStill() failed: 0xe801000e`.
- No frame is delivered and the client times out after 60 s. Preview does not resume (1 frame after the photo).
- The session still closes normally (cmd 0x01) and the phone stays up (no event 41/1001/6008).
- No cmd 0x02 is sent for this snapshot (the 0x02 count is unchanged; 0x03 +1).
- **The snapshot requests now carry a size:**
  - 0x3C SET `{5344, 3008, type 2, 1172, 1848, 1, 1, 66666 µs, 1.0, 1.0}`;
  - 0x0E `{5344, 3008, op 2, flag 0x01, 66666}`.
  - This is the max still size we serve in cmd 0x16 +0x2C/+0x30, not the 4160×3120 pin. The same size is the main-scaler output above and the preview's `Rolloff max image:5344X3008`.

**What follows:**
- **The still-pin root cause in §11.6 is confirmed.** With a non-zero detection reply the still pin keeps its size, and the photo path runs end to end. The v0.5.4a1 change stays (ARM64 adaptation, NOT W10M).
- **The binned mode limits photos to sizes the VFE reaches by downscaling.** Above 2672×1504 the main scaler would have to upscale, and the VFE rejects that (result 14) `[HW]`. That the v0.5.4b mode switch alone fixes it is `[H]`.
- **For v0.5.4b's request handling:** for a still larger than the CAMIF, the ARM64 AVS sizes the snapshot (0x3C W/H, 0x0E, main-scaler output) from our max still size, not from the photo format `[HW]`. Two things are not traced `[H]`:
  - which source it reads: the detection record (filter +0xAC/+0xB0) or an in-session cmd 0x16 reply (both are 5344×3008 here);
  - the rule that applies it (the 1080p snapshot used the photo size).
- Consequence: as served now, a 4:3 4160×3120 photo would ask FindSensorMode for 5344×3008. That selects the 16:9 DCC 2, not the DCC 3 (4992×3744) that the W10M table picks for 4:3.
- Trace this in Ghidra (CSnapshotConfigurer::ConfigureMainScaler, the GetMaxCropFactor output source) before Phase 1 relies on the 0x3C size for stills. **Done in §11.8:** the source is the in-session cmd 0x16 +0x2C/+0x30, and the rule is "wider or taller → replace both".
- **The full advertised photo list `[HW]`** (the client now prints all 20): 4160×3120, 4000×3000, 4192×2358, 3840×2160, 3264×2448, 3072×2304, 2592×1944, 2048×1536, 1600×1200, 1920×1080, 1280×960, 1024×768, 1280×720, 800×600, 640×480, 320×240, 480×480, 640×640, 1520×1520, 3120×3120.
  - Maximum width 4192 and maximum height 3120, so no format is wider than 5344 *and* taller than 3008; the 5344×3008 cap clamps none of them.
  - Nine fit inside the binned 2672×1504 and should work today `[H]` (only 1920×1080 was tested): 1920×1080, 1280×960, 1024×768, 1280×720, 800×600, 640×480, 320×240, 480×480, 640×640.

### 11.8 Where the snapshot size comes from (2026-12-03, Ghidra, PC only) `[V]`

Target: `analysis/ghidra-input/qccamavs8994.arm64.sys` (sha256 `f5b1542d…9231439`), opened read-only through REA/Ghidra 12.1.4. It answers the open point in §11.7.

**The chain `[V]`:**
1. **`CSnapshotConfigurer::Configure`** (`FUN_1400b28c0`) runs ConfigureCAMIF, then ConfigureMainScaler:
   - settings vt+0xA58;
   - then `FUN_140091018` (the zoom split, "UpdateZoomFactorRemainingZoomFactor");
   - then `FUN_140098df0` / `FUN_140099188` on the main-scaler block (VFE +0x11288 / +0x11188).
   - Any non-zero result logs "CSnapshotConfigurer::ConfigureMainScaler failed" and aborts the snapshot. The 4160×3120 run got result 14 there (§11.7).
2. **`GetMaxCropFactor`** (`FUN_1400b7f00`, called from that zoom path) reads the output size of an output channel from the settings record getters:
   - **vt+0xAB8** for capture modes 0/1;
   - **vt+0xAB0** for modes 2/3.
   - Record layout: +0x04 FourCC (NV12 = 0x3231564E), **+0x08/+0x0C W/H**.
   - The input comes from the future sensor resolution (settings vt+0x40, the 0x0E path), divided by two VFE factors (`FUN_140094e30`/`FUN_140094dd0` on VFE +0x4830) and an aspect correction. Their meaning was not traced.
3. **vt+0xAB0 = `FUN_14004e2e8`** (settings vtable 0x140179EE0; vt+0xAB8 = `FUN_14004cb08` does the same):
   - It fills the record from the channel's format through `FUN_14004cda8` (channel pairs 1/10, 2/11, 3/12).
   - It then calls the sensor service (settings +0x144B0) vt+0xC8.
   - **If record W > reply +0x2C, or record H > reply +0x30, it sets W = +0x2C and H = +0x30.** Both are replaced and the aspect ratio is not kept. This is the clamp from `VFE_OUTPUT_SIZE_CLAMP.md` §2 (asm-checked there).
4. **vt+0xC8 is a live cmd 0x16 `[V]`:**
   - `FUN_14003aeb0` (sensor location 3/4) → `FUN_14003bc68` → `FUN_1400df088(…, 0x16, …, out 0x44)`.
   - Nothing is cached, so every record read sends cmd 0x16 again. This matches the thousands of 0x16 calls per session `[HW]`.
5. **The 0x3C SET W/H** (settings vt+0xAD0 → `FUN_14004e140`) is the largest-area enabled record over channels 0–8. It reads them through **vt+0xAB0 when settings +0x1824C is set** (vt+0xAB8 otherwise), so it gets the clamped size too.
6. The preview's `Rolloff max image:5344X3008` has the same value. That it reads cmd 0x16 +0x2C/+0x30 is `[H]`: its source (the string's user is at 0x1400dcdf4) was not traced.

**So the snapshot size is our in-session cmd 0x16 reply, not the boot detection record `[V]` + `[HW]`:**
- At the snapshot our driver is in the configured state (after the preview SET), so cmd 0x16 +0x2C/+0x30 = 5344×3008, the current mode's crop.
- 1920×1080 is inside 5344×3008 and is kept (the 1080p run's main scaler output was 1920×1080).
- 4160×3120 is taller (3120 > 3008), so it becomes 5344×3008. That gives the 0x3C SET `{5344, 3008, type 2}`, the main-scaler output 5344×3008 and the 2× upscale failure (§11.7).
- The detection record (filter +0xAC/+0xB0, §11.6) is a different clamp. It applies once, at pin creation, and only when both dimensions are smaller. v0.5.4a1's out-of-session reply only feeds that one.

**What W10M's sensor does with these fields `[V]`** (`VFE_OUTPUT_SIZE_CLAMP.md` §3): ConfigResolution fills cmd 0x16 +0x2C/+0x30 with the selected mode's crop (mode +0x8D4/+0x8D6) at the SET. Two consequences:
- A still request is limited to the crop of the mode streaming when the snapshot starts, normally the preview mode.
- A still within that crop keeps its size.

**What follows for v0.5.4b:**
- **The still size reaches us when the preview mode has the photo's aspect ratio** `[V]` (the rule) + `[H]` (the mode picks, per the §4 interim table):
  - A 4:3 preview (advertised: 1440×1080, 1024×768, 800×600) → FindSensorMode picks DCC 5 (2496×1872, crop 4992×3744) → cmd 0x16 crop 4992×3744.
  - A 4:3 4160×3120 still then fits and is sent unchanged, so 0x3C asks for 4160×3120, type 2, and FindSensorMode picks DCC 3 (4992×3744). That is the W10M pick.
  - A 16:9 preview with a 4:3 photo (our test 0b) would still be clamped to the 16:9 crop and pick DCC 2. That follows the same rule, but the frame is no longer 4:3.
  - Whether the CPP then scales 5344×3008 to 4160×3120 is untested `[H]`.
- **Keep W10M's semantics for cmd 0x16 +0x2C/+0x30:** the selected mode's crop, answered from the SET onwards. The VFE configuration after the SET re-reads the records through the same clamp, so the new mode's crop must already be in the 0x16 answer when Configure VFE runs. W10M also fills it at ConfigResolution time `[V]`.
- **Capture type 2 exists.** §11.1 says the ARM64 0x3C never sends 2, but both photo runs (§11.6, §11.7) sent **type 2** on the snapshot SET `[HW]`. The request mapping must treat type 2 as still.
- **The test client must pair the preview aspect with the photo aspect.** `MediaCapture-Test.ps1` always takes the largest preview (2560×1440, 16:9). It needs a preview-size option (for example 1440×1080 for a 4:3 photo).
- The out-of-session detection reply (v0.5.4a1) stays: it only unlocks the pin clamp. The still size itself is governed by the in-session reply.
- Not checked: whether the W10M ARM32 AVS has the same record clamp. It does not matter here, because Windows 11 runs the ARM64 AVS.

### 11.9 The frame-rate configuration after FindSensorMode, ported (2026-12-03, Ghidra, PC only) `[V]`

v0.5.4b Phase 1 steps 4–10 port the part of ConfigResolution (§11.3 steps 4–7) that turns the found mode into register values. Code: `LumiaModesConfigure` in `drivers/camera/source/sensor/modes.c`; model: `configure()` in `reverse-engineering/dcc/dcc_mode_descriptors.py`; the two match exactly on the parity script (below).

**The chain `[V]`:**
1. **FUN_0040ae9c (usage and pixel-rate limit by op mode):**
   - op 1 → viewfinder (usage 0), or HS still (9) with keep-streaming; limit 465 MHz.
   - op 2 → still (2); limit 508 MHz.
   - op 4 → HS video (8) if interval < 0x7A12 (31,250 µs) and the mode has the HS-video bit; else video (5) without the HQ bit, else HQ video (7). Limit 465 MHz, but HQ video uses `HqLimitKhz / 1000` = 320.
   - Any other op fails (status BAD_OP).
2. **FUN_00407544 (frame-rate request):**
   - fps×100 = (u16)(1e8 / interval), computed in double; 0 → 1500.
   - Still: 1e8 / the mode's MinFrameInterval (its fastest rate). The fixed rate is used only for HS video.
   - Client min frame blanking = ((t >> 1) + t × 32) / 1000, with t = the mode's line time (+0x8CC). User line length = output width + 32.
3. **FUN_0040c5b0 (limits and line length):**
   - The binning byte picks the limit set: 0x11 → full (0x1140/0x1142/0x1146/0x114A); else binned (0x1700/0x1702/0x1706, with the 0x114A copy).
   - ll = max(mode ll, user ll), rounded up to even, clamped to the max line length.
   - Wanted rate = the fixed rate, else min(request, the mode's max rate).
4. **FUN_004128cc (frame timing):**
   - **Pixel-rate stretch:** the active width (extra columns + scaled window width) times op/limit decides a minimum line length, rounded up to even and clamped.
   - **Client blanking:** if min blank × ll / vt is below the client's blanking time, fblank = **extra rows** + vt × time / ll + 1.
   - min fll = window height / (sub × bin) + fblank, raised to the sensor min fll.
   - required fll = (vt × 1000 / wanted) × 100 / ll. Below min → fastest (min fll). Above the max fll → line length to its max, recompute, clamp the frame length.
   - Actual fps×100 = vt / (fll × ll); op line length = ll × op / vt; line time = op ll × 10000 / (op / 100).
5. **FUN_00407bc8 (feedback):** frame interval = 1e8 / fps; DDR clock = op kHz × bits / op lanes / 2 × 1000 (bits 8 for format codes 1/7, 6 for code 4, else 10); **the mode's line time (+0x8CC) is replaced by the new one**, so it carries over into the next configuration.
6. **FUN_00403a10 (CSI):** settle = (4e9 / DDR + 100) × 200e6 / 1e9 + 0.5, truncated; channel rate = DDR / bpp × op lanes × 2.

**Descriptor +0x9A/+0x9C `[V]`:** FUN_00411f7c copies sensor info +0x168/+0x16A (the frame-format extra columns/rows) into the descriptor. Its special cases (type 10/0xEACA statistics lines, the 0x21C7/0x4541 long-exposure sensors) do not apply to this sensor (model 0x0298). On the phone they are 0 columns and **4 rows** `[HW]` (frame-format sums 0x40000, `ModeTableLimits`; an earlier note here said both were 0). The extra rows only enter the client-blanking branch, which none of the tested requests reaches: the model gives the same results with 0 or 4.

**State `[V]`:**
- W10M's open (cmd 0x00) runs the library init FUN_00402e0c → FUN_00408f64, which rebuilds the mode table, so the line times start fresh in each session. The driver rebuilds its table at cmd 0x00 too.
- The frame interval answered in cmd 0x15/0x0E (+0x8D0) is the request's interval (+0x8D8), set after SetSensorModeOffLine.

**Not ported, labelled NOT W10M in the source:**
- The exposure-limited rate (a min() with 1e8 / (margin + 1) / ll …): AEC is not ported, so no exposure limits the rate.
- The MSM8994 derate of the channel rate (as since v0.4.17).
- Guards where W10M would divide by zero (status TRAP; never reached on the parity script).
- ARM64 request handling: a 0×0 SET left pending for cmd 0x0E, a failed search falling back to fixed mode 4, a 0 interval answered with the configured interval.

**Parity:** the PC test (`drivers/camera/tests/pc/modes_parity.{c,py}`) adds configuration commands: every wrapper × op mode × 27 intervals × keep-streaming, 30,000 random calls in sequence (so the carried line time is tested), and FindSensorMode → configure chains, over 6 limit sets (including a pixel-rate-stretch set with 3000 extra columns and a client-blanking set). **912,375 configurations (593,662 OK, statuses only OK/BAD_MODE/BAD_OP), identical to the model**, with every result flag exercised.

**Model results for the expected requests (interim RAW10 set, phone limits) `[H]` until tested:**
- Preview 2560×1440 @30 → DCC 4, 0x0340 2549, 30.00 fps. Preview 1440×1080 @30 → DCC 5, 2549, 30.00 fps.
- Still 4160×3120 → DCC 3, 0x0340 3831, 20.63 fps. Stills 4192×2358, 5344×3008 and 1920×1080 → DCC 2, 3094, 25.54 fps.
- 1080p30 video → DCC 6 (HQ, limit 320 MHz). 1080p60 → no mode.
- DDR 576 MHz (DCC 4–7) and 595.2 MHz (DCC 1–3); the settle count is 21 for both.

### 11.10 v0.5.4b on the phone: the mode switch works (2026-12-03, user approved) `[HW]`

Driver 0.5.4.2 (Release), logs `testing/logs/camtrace-2026-12-03-v054b/`; full results in `V054B_MODE_SWITCH_PLAN.md` §6.
- **Preview:** the ARM64 0x3C SET arrives as 0×0 and the size comes in the next 0x0E, as found in Phase 0 (§11.2). The pending-request path completes it before cmd 0x02. 16:9 2560×1440 → DCC 4, 4:3 1440×1080 → DCC 5; 0x0340 = 2549 and 0x0342 = 6024 are written and read back; the sensor runs at 30 fps (frame gaps 33.3 ms, was 53.7 ms). This confirms §11.3's worked example on hardware.
- **Snapshots (ISP trace CAMIF):** 4192×2358 and 1920×1080 → 5344×3008 (DCC 2); 4160×3120 under a 4:3 preview → 4992×3744 (DCC 3). The main scaler only downscales. The §11.8 prediction holds: with a 4:3 preview the 4:3 still is not clamped and selects DCC 3, the W10M pick.
- The AVS sends cmd 0x03 before each snapshot SET and cmd 0x02 after it, so the driver's stop-for-SET safety net was never used (counter 0).
- The phone's frame-format extra rows are 4, not 0 (§11.9 corrected); the tested configurations do not depend on it.
