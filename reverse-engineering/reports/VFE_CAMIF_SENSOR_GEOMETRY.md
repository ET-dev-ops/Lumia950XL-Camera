# ConfigureCAMIF inputs: sensor cmds 0x16/0x17 and the SMIA++ frame format, recovered 2026-12-01

Labels: `[V]` decompiled; `[HW]` phone evidence; `[S]` public SMIA/CCS standard; `[H]` hypothesis.

Exports:
- `reverse-engineering/reports/ghidra/targeted/qccamavs8994.arm64.sys/{configop,camif}/`;
- `…/qccamrearsensor_primarySMIApp8994.arm.sys/camif/all-decompiled.txt`: all 361 W10M functions, produced by the new read-only script `ghidra/scripts/CameraGrepDecompile.java`.

Context: v0.4.17 stops at ConfigureOperation (cmd 0x10; see `VFE_OPERATION_CONFIG.md`). With that fixed, CAMIF is the next step in `FUN_1400ae510`.

## 1. What the ARM64 CAMIF reads `[V]`

`FUN_1400af5f8` → fill `FUN_140094508` → send `FUN_140094f70`. The fill runs only if settings vt+0x760 is set. It calls `FUN_1400ad688`: the cmd 0x14/0x15/0x16/0x17/0x10 aggregate, with 0x16 at +0x20 and 0x17 at +0x64. Then `FUN_1400946e8` and `FUN_1400948f8`.

**Sync check: `FUN_1400946e8` returns 1 unless the cmd 0x17 fields are valid.** Our all-zero reply makes CAMIF fail.

| cmd 0x17 | Check | CAMIF field |
|---|---|---|
| +0x00 syncMode | must be 1, 2 or 3 (else logs "syncMode=0x%x") | 0/1/2 |
| +0x08 | must be 1 or 2 | `(v != 2)` |
| +0x0C | must be 1 or 2 | `(v != 2)` |
| +0x10/+0x14/+0x18/+0x1C | copied | bytes |
| +0x04 | not read by CAMIF | – |

**Window (cmd 0x16):**
- linesPerFrame = +0x08, pixelsPerLine = +0x0C;
- firstLine = +0x10, firstPixel = +0x14;
- lastLine = +0x18 − 1, lastPixel = +0x1C − 1.
- `FUN_1400ad720` computes `width = +0x1C − +0x14` and `height = +0x18 − +0x10`, so **+0x18/+0x1C are end-exclusive**.
- That matches W10M's own fill (below), which **verifies that the ARM64 0x16 layout equals ARM32 for +0x00..+0x1C**. ARM64 0x16 is 0x44 bytes against ARM32's 0x4C; the 8 missing bytes come after +0x1C, at a position not yet known.
- The window is centred automatically when it is wider than the scaler limit (`FUN_140099058`).

**Divide-by-zero hazard `[V]`:** ARM64 AVS traps zero divisors with `SoftwareBreakpoint(0xF004, …)`, for example in `FUN_140094310` and `FUN_1400c65a8`'s callers. Any zero we return that a later configurer divides by would cause a **kernel breakpoint**. W10M-equivalent non-zero values are safer than zeros.

## 2. What W10M returned `[V]`

The ARM32 dispatcher `FUN_00402138` copies:
- 0x15 = 0x14 bytes from handle+0x338;
- 0x16 = 0x4C bytes from +0x34C;
- 0x17 = 0x38 bytes from +0x398.

ConfigResolution `FUN_00403a10` fills them from the mode entry (`ctx + mode·0x8A4`):

| cmd 0x16 | W10M source | Meaning |
|---|---|---|
| +0x00 | mode +0x88C + +0x894 | frame length (lines) |
| +0x04 | +0x888 + +0x890 | line length (pck) |
| +0x08 | +0x88C | CSI frame height (incl. black/dummy rows) |
| +0x0C | +0x888 | CSI line width (incl. black/dummy columns) |
| +0x10 | +0x89C | first active line |
| +0x14 | +0x898 | first active pixel |
| +0x18 | +0x884 + +0x89C | end line (exclusive) |
| +0x1C | +0x880 + +0x898 | end pixel (exclusive) |
| +0x20/+0x24 | +0x880 / +0x884 | output W/H |
| +0x2C/+0x30 | u16 +0x8D4/+0x8D6 | crop W/H |
| +0x34/+0x38, +0x3C/+0x40, +0x44/+0x48 | ctx +0x10/+0x14, two floats, +0x8E0/+0x8E4 | ARM64 position unknown |

**cmd 0x17** = `{1, mode+0x84, mode+0x88, mode+0x8C, 0, …}`. The mode-table builder `FUN_00406b20` sets:
- **+0x88 = 2** and **+0x8C = 2**, unconditionally.
- **+0x84 = 1 if global 0x831EBC == 0, else 2.** That global is zero-initialised storage; its only reference in the binary is this read, and no literal writer was found. `[H]` It stays 0, giving 1.

⇒ **W10M 0x17 = `{1, 1, 2, 2, 0…}`**, which passes all three ARM64 checks.

**cmd 0x15** = handle+0x338..+0x348:
- +0x00/+0x04 = mode +0x8D0, the frame interval;
- +0x0C = vt_pix_clk / mode +0x8C8;
- +0x10 = op_pix_clk (+0x7C).
- These are not used by CAMIF. They are listed because of the divide-by-zero hazard.

## 3. Where W10M's geometry comes from `[V]`

**Mode records:** `FUN_00411f7c` builds one 0xA4-byte record per DCC mode from that mode's **register list**:

| Record field | Source | Mode 4 value |
|---|---|---|
| +0x00/+0x02 | crop = `0x0348−0x0344+1`, `0x034A−0x0346+1` | 5344 × 3008 |
| +0x04/+0x06 | `x/y_output_size` 0x034C/0x034E | 2672 × 1504 |
| format | 0x0112 | RAW10 |
| line length | 0x0342 | 6024 |
| binning | 0x0901 | 0x22 = 2×2 |
| frame length | 0x0340 is **not** in the mode 4 list; the library computes it at runtime | `[HW]` our stream reads back 4106 (v0.3.0) |

**Black/dummy bytes:**
- Record +0x08..+0x2B is a copy of the **sensor-info structure** (0x170 bytes per sensor, `*0x83B3AC`), filled once by the capability read `FUN_0040f1a8` at library init.
- **`FUN_004107d8` = the SMIA++ frame-format descriptor parser.** It reads the sensor over CCI:
  - 0x0041 = descriptor counts: high nibble = columns, low nibble = rows;
  - 0x0040 = model type: 1 = 2-byte descriptors at **0x0042 + 2i** (code = bits 15..12, count = bits 11..0); 2 = 4-byte descriptors from **0x0060** (code = bits 31..28, count = bits 15..0).
- Per descriptor, it accumulates into the structure:
  - **Columns:**
    - code 5 (visible) switches to "after visible";
    - code 3, or a 4-byte code of 4, adds to black left +0x08;
    - code 4, or a 4-byte code of 3, adds to black right +0x09;
    - other codes before visible add to dummy left +0x10, after visible to dummy2 +0x18 (+0x14 = 1);
    - the same pattern applies on the right: +0x11 / +0x19 (+0x14 = 2).
  - **Rows:**
    - code 1 (embedded) sets top +0x00 / bottom +0x01;
    - codes 3/4 add to black top +0x0A / bottom +0x0B;
    - other codes add to dummy top +0x12 / bottom +0x1A, or +0x18.
  - +0x04/+0x0C hold flags.
  - `[S]` The codes follow the SMIA frame-format pixel codes: 1 embedded, 2 dummy, 3 black, 4 dark, 5 visible.
- **Mode entry** (`FUN_00406b20`, refined by `FUN_00407bc8` from the library's `config_feedback`):
  - `+0x880/+0x884` = output W/H;
  - `+0x898` = record bytes +0x10 + +0x18 + +0x20 (left black + dummy + dummy2);
  - `+0x89C` = +0x12 + +0x1A + +0x22;
  - `+0x888` = output W + all left/right black/dummy columns;
  - `+0x88C` = output H + all top/bottom black/dummy rows;
  - `+0x890/+0x894` = line length / frame length minus those.
  - Embedded rows (+0x08/+0x09) are **not** in the window; they become the RDI channels (DT 0x12 / 0x36).

**Conclusion:** the CAMIF window depends on the **sensor's own frame-format descriptors (0x0040–0x00xx)**. We have never read those registers. If the sensor reports no black/dummy columns or rows, the window is `0..2671 × 0..1503`, but that is an assumption until the registers are read.

## 4. Proposed v0.4.18 (needs approval)

1. **cmd 0x10:** `{3, 0}` (`VFE_OPERATION_CONFIG.md`), plus pixel-channel csiDT 3.
2. **New read-only CCI read** at sensor detection, in the same powered window as the existing identity reads:
   - SMIA++ 0x0040, 0x0041, and the descriptors (2-byte from 0x0042, or 4-byte from 0x0060, as 0x0040 says);
   - **parsed by a line-for-line port of `FUN_004107d8`**;
   - raw bytes and parsed counts written to the registry for verification.
   - No writes.
3. **cmd 0x16** (Out exactly 0x44):
   - +0x00 frame length 4106 (`[HW]` read-back; W10M used its runtime library value);
   - +0x04 line length 6024 (DCC);
   - +0x08..+0x1C computed with the W10M formulas from 2672×1504 and the parsed black/dummy counts;
   - the rest zero, because the ARM64 position is unverified.
   - If the descriptor read failed, keep the current zero reply and record why.
4. **cmd 0x17** (Out exactly 0x38): `{1, 1, 2, 2, 0…}`.
5. 0x15 stays zero for now; it is the next item to review because of the divide-by-zero hazard.

**Expected:** ConfigureOperation and ConfigureCAMIF both pass, and AVS moves on to CDS, scalers, clamp and black level.

## 5. v0.4.18 built (2026-12-01; not yet tested on the phone)

- **`source/sensor/frameformat.c`** (new) ports `FUN_004107d8` line for line, checked against the ARM32 assembly.
  - It reads 0x0041 and 0x0040, then the descriptors: 0x0042 + 2i for type 1, or the overlapping 16-bit pairs from 0x0060 for type 2.
  - Read-only: one `LumiaSensorCciRead` helper and no write path. W10M's 0x00C1 scan and its 0x0101 orientation writes are not ported.
  - The W10M quirks are kept: after the visible block, "black right" is detected by **count == 4**; a dummy row after the visible block adds to +0x18; type 2 reads overlap.
  - It runs right after identity detection, rear node only. A read failure invalidates the result, so cmd 0x16 falls back to zeros.
  - The registry gets `FrameFormatStatus/Stage/ModelType/Subtype/FailedRegister/Sums/Info/Descriptors/DescriptorCount`. `LastCci*` now reflect the last frame-format read.
- **Replies:**
  - **cmd 0x10:** `{3, 0}`.
  - **cmd 0x16:** +0x00..+0x1C from `LumiaFrameFormatWindow`, using the W10M mode-entry formulas, 2672×1504, line length 6024 (generated `LUMIA_DCC_MODE_LINE_LENGTH_PCK`) and frame length 4106 (`LUMIA_DCC_MODE_FRAME_LENGTH_LINES`, `[HW]` read-back). The served window and counts go to the registry (`AvsWindow*`).
  - **cmd 0x17:** `{1, 1, 2, 2, 0…}`.
  - **Pixel channel csiDT:** 3.
- **Package:**
  - Release, test-signed, DriverVer 12/01/2026 0.4.18.0.
  - `.sys` SHA-256 `A8F3640C81B38AB9358A29D7507E79E78697455EF063366214F0EED2028802EF`.
  - The verifier passes for Debug and Release, including new rules: read-only frame-format code, handler wiring and field values.
- **Decoder:** `decode_probe_dump.py` prints each descriptor (code and count), the parsed counts and the served CAMIF window. `Dump-AvsProbe.cmd` also queries `FrameFormat*`.

## 6. HARDWARE RESULT: v0.4.18, 2026-12-01 `[HW]`

Evidence: `testing/logs/camtrace-2026-11-30/avs-probe-dump-v0418.log`, `decoded-probe18.txt`, `camtrace-live16.etl`, `decoded-live16.txt`.

- **Install:** pnputil rc=0, oem199.inf. Unarmed reboot healthy; armed boot 2026-12-01 01:15. Camera opened three times. **No crash**, no new event 41/1001/6008, no new minidump.
- **First read of the sensor's own SMIA++ frame format (read-only):**
  - model type **2**, subtype 0x12 (1 column descriptor, 2 row descriptors);
  - columns: `0x500014E0` = visible × 5344;
  - rows: `0x10000004` = embedded × 4, then `0x50000FB0` = visible × 4016;
  - no black or dummy pixels; embedded top = 4 lines.
  - ⇒ CAMIF window **0..2671 × 0..1503**. Cmd 0x16 served it 490 times (`AvsWindowServed 0x1EA`, zero fallback 0).
- **ConfigureOperation passes:** the ISP processes `VFE_CMD_ID_OPERATION_CONFIG` with no error. The `ConfigureOperation failed = 1` error is gone.
- **CAMIF receives the window:** AVS logs `width=2672, height=1504` twice (`FUN_1400ad720`, called from `FUN_1400946e8` and `FUN_140094310`).
- **New stop, three times out of three:** `CPin::SetState() failed: 0xC0000094` = **STATUS_INTEGER_DIVIDE_BY_ZERO**.
  - AVS's own exception handler caught it, so there was no bugcheck.
  - It happens after the second width log and before the "CAMIF Config" summary, so inside the CAMIF fill.
- **Site `[V]`:** the only divide traps (`brk #0xF004`) on that path are in **`FUN_140094310`**:
  - **0x1400944A0:** the smallest **width** of the enabled VFE outputs is 0;
  - **0x1400944B4:** the smallest **height** is 0.
  - `FUN_140094cf0`, `FUN_140094ae8` (CAMIF vt+0x20), `FUN_1400946e8` and `FUN_1400948f8` have no trap; their other divisors are constants.
  - `FUN_140094310` asks settings vt+0xA90 (`FUN_14004da08`) for output records 0, 1, 2, 3 and 8: an enable flag, then format at +4, width at +8, height at +0xC.
  - When outputs 0 and 8 are off, it divides the CAMIF width and height by the smallest enabled width and height among outputs 1–3.
  - **One enabled output therefore reports width or height 0.**
- `[H]` **Candidates:** an output whose size comes from sensor data we still return as zero: cmd 0x16 +0x20/+0x24 (output W/H), +0x2C/+0x30 (crop), or cmd 0x15. The AVS output formats themselves were set to 2560×1440 (channel 10) and 800×480 (channel 3).
- **Next:** RE settings vt+0xA90 → vt+0x448 / +0xAB0 / +0xAB8 to find which output record is zero and where its size comes from.
