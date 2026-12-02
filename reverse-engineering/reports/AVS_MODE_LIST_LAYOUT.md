# qccamavs8994 (ARM64) — sensor command 0x1C / 0x14 / 0x11 output layouts

Target: `reverse-engineering/analysis/ghidra-input/qccamavs8994.arm64.sys`
(sha256 f5b1542d1302d52a0612d1cc1ac322d1c1917da16b202e889e3111b079231439). Static analysis only.

Legend: **[V]** = seen in decompiled/disassembled code (function + offset cited). **[H]** = inference.

## Method note

The REA Ghidra session leaves many functions in this binary undefined. MSVC ARM64 puts literal pools
(for example `ldr x8, =0x144b0`) between functions, and Ghidra's function discovery fails around them.
The sensor-service vtable slot 16 (0x14003abe0) and all the `CCameraSettings` thunks that forward to the
sensor service were "not in a procedure". To recover them I imported a **copy** of the binary into a
throw-away headless Ghidra 12.1.4 project in the session scratchpad. That project is outside the
workspace and nothing in the workspace was touched. I used small scripts (create a function at an
address and decompile it, find virtual-call offsets, find scalar constants, list call arguments) and a
Python PE parser to read vtables and literal pools.

## 1. Call chain (who issues 0x1C and 0x14)

| Layer | Object / vtable | Slot | Function | Effect |
|---|---|---|---|---|
| Sensor::CService | vt 0x140177c30 | +0xF8 | FUN_14003afc0 | cmd 0x1C, in u32 (0→1, 1→4, 2→2), out 0x1DA8 [V] |
| Sensor::CService | vt 0x140177c30 | +0xB8 | FUN_14003ae10 | cmd 0x14, out 0x0C [V] |
| Sensor::CService | vt 0x140177c30 | +0xA0 | FUN_14003acd8 | cmd 0x11, out 0x240 [V] |
| CCameraSettings | vt 0x140179ee0 | +0x748 | thunk @0x14004b438 | `p = *(this+0x144b0)` (literal at 0x14004b460 = 0x144b0); if NULL returns 0xD; otherwise tail-calls `p->vt[+0xF8]` [V] |
| CCameraSettings | vt 0x140179ee0 | +0x6E0 | thunk @0x14004acc8 | same pattern, tail-calls sensor +0xB8 (cmd 0x14) [V] |
| CCameraSettings | vt 0x140179ee0 | +0x6D8 | thunk @0x14004ac98 | same pattern, tail-calls sensor +0xA0 (cmd 0x11) [V] |

- `this+0x144b0` is the sensor-service pointer kept by CSensorData. FUN_1400458ac stores `param_2` there and
  then calls sensor slot 16 (+0x80) with output `this+0x144b8` [V].
- Sensor slot 16 (+0x80) is FUN_14003abe0. It calls FUN_14003bb28, which is **cmd 0x0C, out 0x3C**. This is
  `CSensorData::Init` (0x1400458ac) [V].

### Consumers of the mode list (settings +0x748)

Only two functions call settings vtable +0x748. Both belong to the VFE service: the object of size 0x1FB0
created by FUN_140091700, whose primary vtable is 0x14017d570. Both pass the **same output buffer:
VFE+0x50** [V].

1. **FUN_140093598** (called from FUN_1400ad958, the VFE "load session manager" state step).
   - If `VFE+0x1fa8 == 0`, it calls +0x748 with mode = 0, 1, 2 in turn. The loop stops at the first error [V].
   - For each mode entry it counts the streams whose type is 1 and whose type is 2. It keeps the maximum of
     each count over all entries and over the three calls [V].
   - If max(type-2) ≥ 4 it returns 0xE [V].
   - It sends `{maxType1, maxType2, ?, VFE+0x1fa4}` to the VFE session (dispatcher cmd 1000 = 0x3E8). Then it
     issues cmd 0x3EC once per type-2 stream [V].
   - FUN_1400ad958: if FUN_140093598 fails, it closes the session (`FUN_1400df110`) and fails [V]. This matches
     what was seen on hardware: 0x1C returned 0x14, so VFE init failed and the sensor was closed.
2. **FUN_1400903e0**, VFE vtable slot +0x60 = `GetSupportedOutputFormats(outputChannel, mode, out[0x148])` [V].
   - CCameraEngine wrapper: FUN_140023598. Ghidra mis-split its start at 0x1400235a4; the function pointer is at
     0x140175af0 [V].
   - The only AVStream caller is `CCaptureFilter::Is4KVideoEnabled` (FUN_1401d81d8). It calls with
     `(channel=1, mode=1)` and compares `out+0x0C` (max W) and `out+0x10` (max H) against the requested
     >1920×1080 size [V].
   - If `mode == 3`, it returns VFE-local limits and does not query the sensor [V].

AVStream pin formats are static tables (FUN_1401d34f0 fills them from constant data), not built from the
mode list [V]. Apart from the 4K check, the mode list drives VFE resource setup and output-capability
calculation only.

## 2. cmd 0x1C output layout (0x1DA8 = 7592 bytes)

The size checks out exactly: `4 + 7 × 0x43C = 0x1DA8` [V arithmetic]. FUN_140091700 zeroes `VFE+0x50`
for 0x1DA8 bytes [V].

### Header

| Off | Type | Meaning | Evidence |
|---|---|---|---|
| 0x0000 | u32 | `numModes`: number of mode entries; loop bound in both consumers | [V] FUN_140093598 (`*(VFE+0x50)`), FUN_1400903e0 (`*(param_1+0x50)`) |
| 0x0004 | Mode[7] | entries, stride **0x43C** | [V] stride constant 0x43C (FUN_1400903e0 at 0x14009060c and others; FUN_140093598 `add x9,x9,#0x43c` at 0x140093670) |

Maximum 7 entries [V by size]. Neither consumer bounds-checks `numModes`. FUN_1400903e0 writes one
10-dword output slot per mode into a 0x148-byte buffer that has 7 slots, so **numModes must be ≤ 7** [H].

### Mode entry (0x43C bytes; entry base M = buf + 4 + i·0x43C)

| Off in M | Type | Meaning | Evidence |
|---|---|---|---|
| 0x000 | u32 | `numStreams` in this mode; loop bound | [V] FUN_140093598 (`*piVar5`, VFE+0x54), FUN_1400903e0 (`lVar20+0x54`) |
| 0x004 | Stream[16] | stream records, stride **0x40** | [V] stride 0x40 (`uVar16*0x40`, `add x9,x20,x8,LSL#6`) |
| 0x404 | u32 | mode output **width** (sensor output width) | [V] FUN_1400903e0 reads VFE+0x458. It is the output W for channels 0/8, and the input W divided by the VFE downscale limits for channels 1–4 / 10–12 |
| 0x408 | u32 | mode output **height** | [V] VFE+0x45C, used the same way as the width |
| 0x40C–0x423 | — | not read by any consumer found | unknown |
| 0x424 | u32 (int load) | value X: copied to `out[5]`; `out[6]` = X (channels 0/8) or X·0x20 (channels 1–4) | [V] VFE+0x478; meaning unknown [H: rate or clock related] |
| 0x428–0x433 | — | not read | unknown |
| 0x434 | 32-bit, moved through FP register `s16` | copied to `out[7]` | [V] `ldr s16,[x10,#0x488]` at 0x140090b9c. [H] float, plausibly min fps |
| 0x438 | 32-bit, moved through FP register `s17` | copied to `out[8]` | [V] `ldr s17,[x10,#0x48c]` at 0x140090ba4. [H] float, plausibly max fps |

The mode summary at M+0x404 has the **same field layout as a stream record**: W at +0x00, H at +0x04,
X at +0x20, f1 at +0x30, f2 at +0x34. It reads like a 17th record truncated to 0x38 bytes
(`0x404 + 0x38 = 0x43C`) [H, strong]. So a mode is:
`u32 numStreams; StreamRec streams[16]; StreamRec_first0x38bytes summary;`

### Stream record (0x40 bytes; S = M + 4 + j·0x40, j < numStreams ≤ 16)

| Off in S | Type | Meaning | Evidence (FUN_1400903e0, RDI channels 5/6/7, 0x140090a98–0x140090b30) |
|---|---|---|---|
| 0x00 | u32 | stream **width** → `out[1]` and `out[3]` | [V] `ldr w9,[x12,#0x58]` |
| 0x04 | u32 | stream **height** → `out[2]` and `out[4]` | [V] `#0x5c` |
| 0x08 | u32 | `out[10] = S+0x08 − height` → **frame length (total lines)** [H]; `out[10]` = vertical blanking [H] | [V] `sub w9,w10,w8` (0x60 − 0x5c) |
| 0x0C | u32 | `out[9] = S+0x0C − width` → **line length (total pixel clocks)** [H]; `out[9]` = horizontal blanking [H] | [V] (0x64 − 0x58) |
| 0x10–0x1F | — | not read | unknown |
| 0x20 | u32 | X → `out[5]` and `out[6]` | [V] `#0x78`; meaning unknown |
| 0x24–0x2F | — | not read | unknown |
| 0x30 | 32-bit (moved through `s16`) | → `out[7]` | [V] `ldr s16,[x12,#0x88]`; [H] float |
| 0x34 | 32-bit (moved through `s17`) | → `out[8]` | [V] `ldr s17,[x12,#0x8c]`; [H] float |
| 0x38 | u32 | stream **data format**: 5 → FourCC `RGB2`, 7 → `FJPG`, anything else → `MIPI` (written to `out[0x48+k]`) | [V] 0x140090b04–0x140090b2c; FourCC literals at 0x140090cf8/cfc/d00 |
| 0x3C | u32 | stream **type**: 1 or 2. FUN_140093598 counts both. FUN_1400903e0 channels 5/6/7 take the 1st/2nd/3rd type-2 stream. Type-2 count must be ≤ 3 | [V]. Meaning [H, strong]: 1 = pixel (ISP path), 2 = RDI. Channels 5/6/7 map to RDI0/1/2 in FUN_140093820 and FUN_1400a22f0 ("Set RDI0/1/2 intfType"); the ISPIF table uses the same 1 = PIXEL / 2 = RDI enumeration [V] |

### How FUN_1400903e0 fills its output (for interpretation)

`out` is 0x148 bytes, zeroed. `out[0]` = number of entries. Per entry k, `out[1+10k .. 10+10k]` is
`{minW, minH, maxW, maxH, X, X', f1, f2, hblank, vblank}` [V for the assignments; names H]. `out[0x47]`
(+0x11C) = FourCC count; `out[0x48..0x4F]` = FourCCs [V].

- Channel 0 or 8 (raw/preview path): min = max = mode W×H; FourCC chosen from the cmd 0x14 format
  (section 3) [V].
- Channels 1–4 and 10–12 (VFE-scaled outputs): min = max(ceil(W/maxDownscale), pathMin), aligned;
  max = min(W, pathMax); FourCCs = {NV12, NV21, R2LP, B2LP, YUY2, YVYU, UYVY, VYUY}, count 8, or
  ARGB / IJPG for channels 4 and 8 [V].
- Channels 5/6/7 (RDI0/1/2): the per-stream fields above, plus the FourCC from S+0x38 [V].

### Calling details

- Input u32 to cmd 0x1C: wrapper `mode` 0→1, 1→4, 2→2 [V]. Is4KVideoEnabled uses mode 1, so sensor input
  4 = video [H]. Hardware saw input 1 first, consistent with FUN_140093598 starting at mode 0 → 1
  (preview) [V/H].
- The wrapper fails only if the dispatcher status ≠ 0 or `retLen > 0x1DA8`. A shorter `retLen` is accepted
  [V FUN_14003afc0].
- A status of 0x14 (unsupported) from 0x1C is **fatal** to VFE init [V FUN_140093598 → FUN_1400ad958].
- Each call overwrites the whole VFE+0x50 buffer. Unwritten bytes keep whatever the last call left [V/H].

## 3. cmd 0x14 output (12 bytes)

Issued by settings +0x6E0. Main caller: **FUN_1400ad688(dst, settings)**, which is called from about 23
VFE/ISP functions. It fills a 0xA4-byte aggregate and stops at the first failure [V]:

| dst off | settings slot | sensor slot | cmd | size |
|---|---|---|---|---|
| +0x00 | +0x6E0 | +0xB8 | **0x14** | 0x0C |
| +0x0C | +0x6E8 | +0xC0 (FUN_14003bc18) | 0x15 | 0x14 (`GetSensorOutputRate`, u32 @+0 possibly overridden by AFR) |
| +0x20 | +0x6F0 | +0xC8 (FUN_14003bc68) | 0x16 | 0x44 |
| +0x64 | +0x6F8 | +0xD0 (FUN_14003aee0) | 0x17 | 0x38 |
| +0x9C | +0x6D0 | +0x98 (FUN_14003ac40) | 0x10 | 0x08 (status 0x14 is turned into `*out = 1`) |

Fields of the 12-byte struct:

| Off | Type | Meaning | Evidence |
|---|---|---|---|
| 0x00 | u32 | **sensor output format**. 6/7/8/9 = YUV order: FUN_1400903e0 maps 6→`YUY2`, 7→`YVYU`, 8→`UYVY`, 9→`VYUY`; any other value → `BA81` (8-bit Bayer). 1..4 go into the RAW header format | [V] FUN_1400903e0 (literals 0x140090d14–0x140090d2c); [V] FUN_14002d4a0 maps 1,2,3,4 → 1..4, else 0; [V] FUN_1400b82b0/FUN_1400b87b8 halve the width when the value is in 6..9 (2 bytes per YUV pixel). [H] 1..4 = Bayer phase (RGGB/GRBG/GBRG/BGGR order unknown) |
| 0x04 | u32 | no consumer found | unknown |
| 0x08 | u32 (read as a byte in RAW header code) | **bits per pixel / bit depth** [H]. Goes to RAW-header byte +0x25 (FUN_14002d2f0) and to `*param_3` in FUN_14002d4a0. FUN_140093aa0/FUN_140093b50 copy it into a stream descriptor at +0x38 next to W/H | [V] for the uses; meaning [H] |

**Why 17 calls of 0x14 and no 0x15:** each FUN_1400ad688 call issues 0x14 first and returns on failure [V].
On hardware, 17 consecutive 0x14 calls with no 0x15/0x16/0x17/0x10 in between means 0x14 **failed** each
time: a nonzero status, or `retLen > 12` [H, strong]. Each of the 17 calls is a different VFE/ISP module
running FUN_1400ad688 during init. They are not a loop over an index [H]. FUN_1400ad688's result is
ignored by several callers, so init continued and reached 0x1C [V]. **A new driver should answer 0x14
with status 0 and retLen ≤ 12, and then also implement 0x15 (0x14 B), 0x16 (0x44 B), 0x17 (0x38 B) and
0x10 (8 B).**

## 4. cmd 0x11 output (GetISPIFInfo, 0x240 bytes = 16 × 0x24)

Callers:
- OnInitialize FUN_14001dc10: zeroes engine+0x1A64 for 0x240 bytes, calls sensor +0xA0, then passes u32 @+0
  (record 0 CSID) to `param_1[0xC]->vt[+0x18]` [V].
- VFE/ISP, through settings +0x6D8: FUN_1400a22f0 (ISPIF/RDI config), FUN_1400abf40 / FUN_1400ac170 (HDR
  stats), FUN_140093c00 / FUN_140093d08, FUN_1400a14c8, FUN_1400a1950, FUN_1400a21d8 [V].

Record r (base r·0x24), from the FUN_1400a22f0 log format string "RDI Info from Sensor …" and its arguments [V]:

| Off | Field | Evidence |
|---|---|---|
| 0x00 | `nCSIDIndex` | [V] FUN_1400a22f0 +0x160; OnInitialize uses record 0 |
| 0x04 | `nCID` (virtual channel / CID, < 16; used to index a per-CID byte flag) | [V] +0x164 |
| 0x08 | `nRDIDataRatekbps` | [V] `(i+10)*0x24` = +0x168 |
| 0x0C | type: 1 = PIXEL, 2 = RDI (anything else: record ignored) | [V] +0x16C, log strings "PIXEL nCID", "RDI  nCID" |
| 0x10 | `rdiInterface` | [V] +0x170 |
| 0x14 | `rdiFrameInfo.W` | [V] +0x174; FUN_140093c00 `puVar3[-1]` |
| 0x18 | `rdiFrameInfo.H` | [V] +0x178; FUN_140093c00 `*puVar3` |
| 0x1C | `csiDT` (driver enum, **not** a raw MIPI DT): mapped by FUN_1400a2850 to RDI interface 5/6/7; value 6 → FUN_140093c00 path; 9 → HDR-stats path (FUN_1400abf40, FUN_140093d08) | [V] |
| 0x20 | `stereoCamera` | [V] +0x180 |

Limits enforced in FUN_1400a22f0: at most 3 pixel records, at most 3 RDI records, and pixel + RDI ≤ 5;
otherwise result 0x14 [V]. Its log prints `FrameSize` from +0x14 (W) again, which is a source bug, so there
is no separate FrameSize field [V].

If the sensor returns status 0x14 for cmd 0x11, the wrapper FUN_14003acd8 sets `+0x0C = 1` and returns
success [V]. Because the caller zeroed the buffer, this means "one PIXEL stream on CSID 0, CID 0" [H].

## 5. Suggested C layout for a new sensor driver ([V] layout, [H] names)

```c
#pragma pack(push,1)
typedef struct {            // 0x40
    UINT32 Width;           // +0x00 [V]
    UINT32 Height;          // +0x04 [V]
    UINT32 FrameLengthLines;// +0x08 [H] (VFE computes +0x08 - Height)
    UINT32 LineLengthPclk;  // +0x0C [H] (VFE computes +0x0C - Width)
    UINT32 Unk10[4];        // +0x10 unread
    UINT32 X20;             // +0x20 [V copied], meaning unknown
    UINT32 Unk24[3];        // +0x24 unread
    UINT32 F30;             // +0x30 [V copied via FP reg] float? (min fps?)
    UINT32 F34;             // +0x34 [V copied via FP reg] float? (max fps?)
    UINT32 DataFormat;      // +0x38 [V] 5=RGB2, 7=FJPG, else MIPI
    UINT32 StreamType;      // +0x3C [V] 1=pixel, 2=RDI (<=3 RDI)
} AVS_SENSOR_STREAM;
typedef struct {            // 0x43C
    UINT32 NumStreams;              // +0x000 [V] (<=16)
    AVS_SENSOR_STREAM Streams[16];  // +0x004 [V]
    UINT8  Summary[0x38];           // +0x404 [V]: W@+0, H@+4, X@+0x20, F@+0x30, F@+0x34
} AVS_SENSOR_MODE;
typedef struct {            // 0x1DA8
    UINT32 NumModes;                // [V] (<=7)
    AVS_SENSOR_MODE Modes[7];
} AVS_SENSOR_MODE_LIST;
#pragma pack(pop)
C_ASSERT(sizeof(AVS_SENSOR_MODE_LIST) == 0x1DA8);
```

## 6. Unknowns

- Meaning of X (+0x20 / summary +0x424). It is copied, and multiplied by 0x20 for ISP channels; its
  consumers live behind the CCameraEngine `GetSupportedOutputFormats` interface, and only `maxW`/`maxH`
  are read in AVStream.
- Whether +0x30 and +0x34 really are floats (only FP-register moves were seen) and what they mean
  (fps min/max is a guess).
- Stream +0x10..0x1F, +0x24..0x2F and summary +0x40C..0x423 / +0x428..0x433: no reader found. They may be
  used by the sensor driver itself, or by code paths not found here.
- The mode → sensor-input mapping semantics (1 = preview, 4 = video, 2 = snapshot) is inferred, not proven.
- 0x14 field +0x04, and the exact Bayer-phase meaning of formats 1..4.
- Contents of 0x15 / 0x16 / 0x17 / 0x10, which the new driver must also answer (sizes listed in section 3).
- What CSensorData (cmd 0x0C, 0x3C bytes at settings+0x144b8) contains. It was not analysed here.
