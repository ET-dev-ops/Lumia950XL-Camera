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
  - DCC 4 has 1504 active lines, so a computed frame length would allow far more than 30 fps.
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
- `reverse-engineering/reports/dcc-mode-table-vt4.txt` (default model);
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
- **Lane-based clock tree** `[H]`, strongly supported by the DCC itself:
  - In every mode, the DCC link-rate register 0x0820 equals op_pix_clk(per lane) × bpp × 4. Example: mode 8: 148.8 MHz × 8 × 4 = 4761 Mbps = 0x1299.
  - So the PLL formula gives a per-lane clock that W10M multiplies by the lane count.
  - The per-lane CSI check (≤ 1300 Mbps, DAT_00460d84) then reads 1152–1190 Mbps, which fits the 4-lane link.
- **VT lanes = 4** `[HW]`-derived (0x1139 itself not read yet):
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
- **The DCC does not contain 0x0340.** Until 0x1140/0x114A/0x1700… are read from the sensor, the model uses frame length = active lines. Its fps values are therefore **upper bounds** `[H]`.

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

Result (VT 4, DPCM supported; fps = upper bound):

| DCC | Window → output | Format | op MHz | Derated MHz | fps ≤ | Published as |
|---|---|---|---|---|---|---|
| 1 | 5344×3744 | RAW10 | 476.2 | 424.9 | 21.1 | STILL, HS_STILL |
| 2 | 5344×3008 | RAW10 | 476.2 | 424.9 | 26.3 | STILL, HS_STILL |
| 3 | 4992×3744 | RAW10 | 476.2 | 397.1 | 21.1 | STILL, HS_STILL |
| 4 (**ours**) | 5344×3008 → 2672×1504 bin2 | RAW10 | 460.8 | 206.8 | 50.9 | HS_STILL |
| 5 | 4992×3744 → 2496×1872 bin2 | RAW10 | 460.8 | 193.4 | 40.9 | HS_STILL |
| 6 / 7 | 2672×1504 / 2496×1872 crop | RAW10 | 460.8 | 206.8 / 193.4 | 50.9 / 40.9 | STILL, HS_STILL |
| 8 / 9 | 5344×3008 / 4992×3744 | DPCM | 595.2 | 531.2 / 496.4 | — | **not published** (over 465) |
| 10 | 5344×3008 → 2672×1504 bin2 | DPCM | 595.2 | 267.2 | 65.7 | VF, HS_STILL, VIDEO, HS_VIDEO |
| 11 | 5344×3008 → 2672×1504 bin2 | DPCM | 379.2 | 267.2 | 65.7 | VF, HS_STILL, VIDEO, HS_VIDEO |
| 12 | 4992×3744 → 2496×1872 bin2 | DPCM | 379.2 | 249.8 | 52.8 | VF, HS_STILL, VIDEO, HS_VIDEO |
| 13 | 2672×1504 centre crop | DPCM | 595.2 | 267.2 | 65.7 | + HQ_VIDEO |
| 14 | 5136×2896 → 1284×724 bin4 | DPCM | 595.2 | 130.0 | 136 | VF, HS_STILL, VIDEO, HS_VIDEO |
| 15 | 3584×2016 → 1792×1008 bin2 | DPCM | 595.2 | 180.2 | 98.0 | VF, HS_STILL, VIDEO, HS_VIDEO |
| 16 / 17 | 2672×1504 / 2496×1872 crop | DPCM | 379.2 | 170.2 / 159.1 | 41.9 / 33.6 | + HQ_VIDEO |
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
  - interval ≥ 38.461 ms and H > 720 → HQ_VIDEO;
  - bHq and 16:9 and H > 720 → HQ_VIDEO;
  - otherwise VIDEO.
  - 800×448 is treated as 1280×720.
- **Tie rule:**
  - Preview and plain video pick the covering mode with the **lowest op pixel clock**.
  - Still, HS video and HQ video pick the **first** covering mode, which is the largest one of that aspect.
- **Zoom:** cmd 0x3D calls it with zoom 0.0 (literal at 0x402628). Cmd 0x5B passes the request's zoom.
- **Fallback:** the upscale candidate with the smallest factor; otherwise "Matching sensor mode not found".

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
| Video 3840×2160 @30 / @24 | upscale of DCC 16 2672×1504 crop ×1.44 `[H]` (Q4) |

## 8. Open questions

- **Q1. Sensor limits** (needed for real frame lengths and fps): read 0x1138/0x1139, 0x1140–0x114B, 0x1700–0x1709, 0x1120–0x1137, 0x1160–0x1177 and 0x1180–0x118F from the sensor. These are read-only CCI reads.
- **Q2. DPCM-support flag:**
  - Where it comes from: FUN_00406b20 tests bit 2 of a word in the camera-details static-info struct (DAT_008390c8, filled by cam_drv_get_camera_details → FUN_00417298 → the sensor-type function table).
  - Why it is probably set `[H]`: the DCC programs DPCM in 10 of 18 modes.
  - If it were clear, RAW10 modes would also get preview/video bits and 1080p30 HQ would move to DCC 6 (`dcc-mode-table-vt4-nodpcm.txt`).
  - Confirm with the sensor's data-format descriptors (0x00C0…).
- **Q3. Initial pixel-rate limit (DAT_0083b39c):** taken as 0 on first power-up. If it were set, full-width DPCM modes 8/9 would get their line length stretched and could become video modes.
- **Q4. 4K:**
  - In the model, no mode supports native 3840×2160 video, and full-width DPCM is over the 465 MHz VFE limit after derating.
  - Before relying on the upscale result, check the upscale tie rule in FindSensorMode and the AVS's minimum-size fields.
- **Q5. Chip class:** the SoC id → class lookup (FUN_00420850, MMIO 0xFD510000 + 0x2028, table at 0x460dd0) is not decoded. MSM8994 = id 207 is from public tables `[H]`.

## 9. Plan for W10M parity (each phone step needs approval)

**v0.5.4a, read-only static info.**
- At boot detection, read the registers in Q1 and the 0x00C0… format descriptors over CCI, the same way identity is read today. Publish them under Detection.
- No register writes and no streaming change.
- Needs: build, install, armed reboot.

**v0.5.4b, W10M mode table and selection.**
- Build the published mode list from the DCC exactly as in sections 3–6, using the real limits from v0.5.4a.
- Answer the AVS's mode requests (cmd 0x3C SET; cmd 0x3D/0x5B search) with FindSensorMode.
- Program the chosen DCC block.
- Compute and write frame length 0x0340 (and the line length) per FUN_004128cc.
- Serve cmds 0x0E/0x11/0x15/0x16/0x1C and the CSI settings (lane rate, data type 0x2B RAW10 / DPCM) from the selected mode, not from the fixed mode-4 constants.

**Risks** `[H]`:
- Preview/video in W10M uses DPCM (10→8) modes. Our CSI receiver and the AVS format command have only been tested with RAW10. A first step can keep the RAW10 modes for photos (DCC 2/3) and add DPCM afterwards.
- The full-res RAW10 photo path has not been exercised on the ARM64 ISP yet.
