# Chromatix tuning data (sensor commands 0x09 / 0x06 / 0x08 / 0x4D / 0x07 / 0x21), recovered 2026-12-01

Labels: `[V]` decompiled/disassembled from the shipped binary or computed from its bytes; `[HW]` observed on the phone;
`[H]` hypothesis; `[U]` not recovered.
Tools: Ghidra 12.1.4 headless, `-readOnly -noanalysis`, with `reverse-engineering/ghidra/scripts/CameraDefineDecompile.java`
and the new `CameraXrefs.java` (lists references to an address). Exports:
`reverse-engineering/reports/ghidra/targeted/qccamrearsensor_primarySMIApp8994.arm.sys/chromatix/` and
`reverse-engineering/reports/ghidra/targeted/qccamavs8994.arm64.sys/chromatix/`.

## 1. Why this matters now `[HW]`

With v0.4.11 the ISPIF reset completes (see `CSI_CLOCK_MUX_CONFIG.md` section 7). Camera-app init now stops in
`CCameraEngine::SelectTuningData`: `GetChromatixDataFromDriver failed with result 20` → `OnInitialize` 0xE8010014.
Result 20 = 0x14 = our probe's canned "unsupported". In all three attempts AVS sent 0x21 (out 8), then 0x09
(in 16 `01000000 00000000 04030100 …`, out 0xE854), then the 0x06 fallback (in 12 `01000000 00000000 04030000`,
out 0xE854), then closed (`avs-probe-dump-v0411.log`).

## 2. What AVS asks for (ARM64 `qccamavs8994.arm64.sys`) `[V]`

`SelectTuningData` = `FUN_14002c3a0(engine, 0)`, then `(engine, 1)`. Most of the sequence was already traced in
`AVS_VFE_INIT_REQUIREMENTS.md` section 5d; the wrappers are re-confirmed here.

| Order | Sensor-service slot | Cmd (wrapper) | Input | Output | Rule |
|---|---|---|---|---|---|
| 1 | +0x48 GetChromatixData | **0x09** (`FUN_14003b940`) | 16: `{u32 a, u32 b, u16 0x0304, u16 1, u8 0}` | **0xE854** | status 0 needs ReturnedLen == 0xE854 exactly, else 1 (fatal). Only status **0x14** falls back to 0x06 |
| 1b | (fallback) | **0x06** (`FUN_14003b8a0`, logs "GetChromatixDataFromDriver") | 12: `{u32 a, u32 b, u16 0x0304, u8 0}` | **0xE854** | status 0 and ReturnedLen == 0xE854, else fatal |
| 2 | +0x60 GetChromatixAFData | **0x07** | 0x10 | 0xBC8 | only if NOT HasInternalAF and NOT FixedFocus. Our all-zero cmd 0x0C caps make FixedFocus TRUE, so it is **skipped** |
| 3 | +0x68 GetChromatixVFECommonData | **0x08** | 0x10, header 0x0304/0x0304 | **0xAC6C** exactly | fatal on error |
| 4 | +0x70 GetChromatixCPPData | **0x4D** | 0x10 | **0x884C** exactly | fatal on error |

- `a` = BestShot mode (engine vt+0x20), `b` = 0 / 1 for pass 0 and 2 for pass 1.
- **0x21** (`FUN_14003b0d8`, out 8, exact, only in state 3/4) runs before this, in the configurer chain, which tolerates
  0x14 `[V]`. The phone confirms it: after our 0x14 reply AVS carried on `[HW]`.

## 3. What the W10M sensor answers (ARM32 `qccamrearsensor_primarySMIApp8994.sys`, SHA-256 `14230b5b…6a99`) `[V]`

Dispatcher `FUN_00402138` (exported 2026-12-01). The copy helper `FUN_00401580(dst, src, len)` is an optimized memmove.

| ARM32 cmd | Checks | Copies | Size |
|---|---|---|---|
| **6** | ReturnedLen := 0xE854; In, Out non-NULL; InLen == 0x0C; OutLen == 0xE854; `(u16)In[+8] == table[0]` (0x0304), else 0x0E | `DAT_004524f8` | 0xE854 |
| **9** | same, with InLen == 0x10; returns 0 (not an error) on a size mismatch, 0x0E on a version mismatch | `DAT_004524f8` | 0xE854 |
| **8** | ReturnedLen := 0xAC6C; In, Out non-NULL; InLen == 0x10; OutLen == 0xAC6C | `DAT_0043f038` | 0xAC6C |
| **0x72** | ReturnedLen := 0x884C; same checks, InLen == 0x10 | `DAT_00449ca8` | 0x884C |
| 0x07 | no case → default 0x14 | – | – |
| 0x21 | no case → default 0x14 | – | – |

- Both In[0] branches of cmd 6 copy the same table: W10M serves one chromatix set whatever the mode/pass.
- **Numbering differs** (known API revision gap): ARM64 AVS asks for the 0x884C CPP table as **0x4D**, while the ARM32
  provider serves it as **0x72**. ARM32 0x4D is `ConfigMultipass`.

### The three tables `[V]`

| Table | VA (`.data`) | Size | SHA-256 | Header bytes |
|---|---|---|---|---|
| chromatix main (6/9) | 0x004524F8 | 0xE854 (59476) | `3872f6fa69432fcbaa0a551a3a3e67acde17ffdbb0b2208c03ed2d2987148d1a` | `04 03 06 01 00 00 00 00 01 00 00 00` |
| VFE common (8) | 0x0043F038 | 0xAC6C (44140) | `2bf5a9492ac44b53c0cd9a7a05db5cb34b33e03f06c40a68816f2d8b915acda2` | `04 03 06 01 00 00 00 00 01 00 00 00` |
| CPP (0x72 / ARM64 0x4D) | 0x00449CA8 | 0x884C (34892) | `c1a677823e8cbdccb9590272239a989f1558807c87111135d6af93c2f338a722` | `04 03 06 01 00 00 00 00 01 00 00 00` |

- All three sit back to back in initialized `.data`, fully backed by raw file bytes.
- No base relocation falls inside any table, so they hold no pointers and are plain data.
- The only references are the reads in `FUN_00402138` (`CameraXrefs`), so the driver serves them unmodified. A
  computed pointer into the middle of a table would not show up; nothing suggests one.
- First u16 = **0x0304**, the chromatix version AVS writes into its 0x09/0x06/0x08 requests. The next bytes `06 01` are
  `[H]` the chromatix app version (AVS's own tuning dump has fields for ChromatixAppVersionMajor/Minor/…).
- **Not present anywhere on WOA:** the ARM64 rear sensor is a 7,936-byte stub, and AVS itself contains no copy. A sensor
  driver has to supply them.
- The front ARM32 sensor carries the same 64-byte table prefix; its full tables were not compared.

### Compatibility `[V]` sizes / version, `[H]` layout

The ARM64 AVS demands exactly 0xE854 / 0xAC6C / 0x884C bytes and version 0x0304. The W10M tables have exactly those
sizes and that version. Chromatix structs are fixed-size scalar data with no pointers (confirmed: no relocations), so
an identical layout on both architectures is the strong expectation `[H]`. The phone will confirm it.

## 5. v0.4.12 built (2026-12-01, not yet on device)

- `drivers/camera/tools/gen_chromatix_tables.py` performs every check in section 4 and refuses any other source file.
- `avsprobe.c` `LumiaAvsChromatix` serves 0x09/0x06/0x08/0x4D.
- The three tables are byte-exact, once each, in the Release driver's `.rdata`.

## 4. Proposed v0.4.12 (approved and built; see section 5)

- **Build-time generator** (like the DCC tables): read the read-only reference
  `C:\Users\USER\Desktop\woa\MainOS-drivers\qccamrearsensor_primarySMIApp8994.sys` and verify its SHA-256. Map the
  three VAs to file offsets through the section table, then check sizes, header 0x0304, absence of relocations and the
  per-table SHA-256 above. Emit `build/generated/lumia_chromatix_tables.h`. This is proprietary module data: it stays
  under `build/` and is never redistributed.
- **Probe replies** (avsprobe.c, canned data, no hardware), mirroring the ARM32 checks:
  - **0x09**: InLen 0x10, OutLen 0xE854, `(u16)In[+8] == 0x0304`. Copy the main table, ReturnedLen 0xE854.
  - **0x06**: the same with InLen 0x0C.
  - **0x08**: InLen 0x10, OutLen 0xAC6C. Copy VFE common.
  - **0x4D**: InLen 0x10, OutLen 0x884C. Copy CPP.
  - Size query (Out NULL): ReturnedLen only. Wrong sizes give 0x0E, wrong version 0x0E.
  - 0x07 and 0x21 stay 0x14, exactly like W10M.
- Expected result: `SelectTuningData` passes for both passes and init moves to the next stage. Watch AvsLog for the
  new commands and the trace for the next error.
