# Rear sensor CSI receiver (CSID / CSIPHY) programming — ARM32 original (2026-11-30)

Source: `qccamrearsensor_primarySMIApp8994.arm.sys` (ARM32 Thumb-2, SHA-256
`14230b5b…6a99`), the read-only copy in `analysis/ghidra-input/`. Ghidra 12.1.4 via REA;
no PDB, so all names below are Ghidra `FUN_`/`DAT_` labels. Labels: `[V]` decompiled from
the shipped binary; `[S]` public documentation; `[H]` hypothesis.

## 1. Headline findings

1. **The sensor driver owns the CSI receiver.** `[V]` A CSID/CSIPHY register library is compiled into
   the sensor driver (functions 0x0041D82C–0x0041F248). PrepareHardware maps the node's two MEM
   resources (`DAT_00832060` = CSID, `DAT_00832064` = CSIPHY). For CAMS these are `0xFDA08000` and
   `0xFDA0AC00` `[V ACPI]`, which match msm8994 CSID0/CSIPHY0 `[S]`. The library supports
   4 CSIDs (pointer slots `DAT_00832060/74/68/78`) and 3 CSIPHYs (`DAT_00832064/6C/70`).
2. **No CSI register is touched at open or during AVS OnInitialize.** `[V]` Open (cmd 0x00) only
   allocates the CSI properties block and fills software shadow defaults. All CSID/CSIPHY writes
   happen at **stream start (cmd 0x02)**, which AVS issues only after initialization succeeds.
   ⇒ **The ISPIF reset failure is not caused by missing CSI setup.** That leaves clocks/power
   (being measured by v0.4.5) as the remaining explanation for the reset.
3. **ConfigResolution (cmd 0x3D) computes the CSI parameters** from the DCC mode table: lane count,
   PHY settle count and DDR clock, plus per-virtual-channel and per-channel configuration. Cmd 0x11
   returns the per-channel table (0x240 bytes), which our probe currently answers with zeros.

## 2. Sensor command map (dispatcher `FUN_00402138`) `[V]`

| Cmd | Handler | Meaning |
|---|---|---|
| 0x00 | `FUN_00402e0c` | `CCameraSensorDriver_SMIApp_PowerOn` (open) |
| 0x01 | `FUN_00402f60` | close / power off |
| **0x02** | **`FUN_00403044`** | **stream start: CSID+CSIPHY configure, sensor stream-on** |
| 0x03 | `FUN_0040323c` | stream stop |
| 0x04 | 0x01 then 0x00 | reset (power cycle) |
| 0x11 | copy 0x240 B from handle+0xBC | per-channel CSI table (filled by 0x3D) |
| 0x16 / 0x17 | copy 0x4C / 0x38 B | frame geometry blocks (filled by 0x3D) |
| 0x3D | `FUN_00403a10` | ConfigResolution (opMode, width, height, max frame interval, zoom) |
| 0x4F | setter/getter | CSID index (0–3) → `DAT_00461564`, sensor ctx+0x20 |
| 0x51 | setter/getter | CSIPHY ID → `DAT_00461554`; combo mode (0/1) → `DAT_00461558` |
| 0x52 | setter/getter | interface index (0–3) → `DAT_0046155C` |
| 0x53 | `FUN_0041f184` | CSID diagnostics read (16 B) |

The setters 0x4F/0x51/0x52 are the "config: index, interface, orientation" calls that
`SENSOR_AVS_CONTRACT.md` lists as made during PrepareHardware.

## 3. Open (cmd 0x00) `FUN_00402e0c` `[V]`

1. Sensor power-up checks, then platform **DeviceActivate `0x23201B`** (`FUN_0041fb94`), then power
   helpers and the sensor's power/init callbacks (ctx+0x2E748/4C/50/60).
2. `FUN_0041d82c(…, csid)`: allocates the 0x1F8-byte **CSI properties block** (`DAT_00461560`),
   sets `+0x1D0 = csid`, `+1 = 4` (max lanes), then `FUN_0041dd08(csid)` writes **shadow defaults
   only** (no MMIO): `0x32103`, `9`, `1`, `0x800`, `0xA06436`, `0x4008001C`, `0x1A2B3C4D`,
   `0x400040` ×4, others 0.

## 4. ConfigResolution (cmd 0x3D) `FUN_00403a10` `[V]`

Inputs: 0x30-byte request (opMode, width, height, …). Uses the DCC mode entry
(`DAT_008390C0 + mode*0x8A4`).
- `lanes = *(u8*)(entry+0x80)`; `ddr = *(u32*)(entry+0x98)` (MIPI DDR clock).
- **PHY settle count:** `settle = ((4e9/ddr + 100) * Ftimer) / 1e9 + 0.5`, where `Ftimer` is
  200 MHz, or 177.78 MHz when chip revision `FUN_0041fb14()` is 10 or 11. Logged as
  "MIPINumOfDataLane = %d, MIPISettleCount in PHYTIMER = %d, MIPIDDRClock = %d".
- CSI properties block (`DAT_00461560`): `+0x00` lanes, `+0x10` settle count, `+0x20` DDR clock,
  `+0x40/+0x84/+0xC8/+0x10C` four 0x44-byte virtual-channel configs (per channel:
  DT `entry+0x11C`, flag `+0x120`, `+0x124`, `+0x128`; VC index `entry+300` ≤ 3),
  `+0x1C4..+0x1C8` combo-mode flag and PHY ID.
- Per-channel table at handle+0xBC (0x24 bytes per channel, returned by cmd 0x11): CSID index,
  channel index, type (`entry+0x10C`: 1 = pixel, 2 = RDI), width/height/DT, and pixel data rate
  (`nPIDataRatePPS`).
- Logs "[CSID Config] CSID = %d, NumOfDataLane(s) = %d" and "[CSIPHY Config] …" (default vs
  combo 2+1).

## 5. Stream start (cmd 0x02) `FUN_00403044` `[V]`

Under the driver mutex, if not already streaming:
1. `FUN_0041ddd4(csid, props)` = **CSID configure**:
   - `FUN_0041d958`: **CSID reset**: `CSID+0x0C = 0xFFFFFFFF`, delay `FUN_0041fa84(1)`, `CSID+0x0C = 1`.
   - Computes and writes **CSID registers +0x04, +0x08, +0x10 … +0x5C** (24 words). `+0x04` = core
     config from lanes etc. (`FUN_0041da00`). `+0x08 = (phy << 17) | 0x1000F`. `+0x10..+0x1C` = packed
     VC/DT/CID bytes. `+0x20..+0x58` = per-CID config (`FUN_0041da98`). `+0x5C` = last word.
   - Then **CSIPHY**: default mode → `FUN_0041e8b4(csid, props)` (not yet decompiled). Combo mode
     writes PHY word indexes 0x00–0x24 or 0x30–0x44 and 0x51, using `FUN_0041dbe8` for the lane config.
2. Sensor stream-on callback (ctx+0x2E778): the DCC stream-on sequence already used by v0.3.0.
3. State := streaming; `FUN_0041ee08` diagnostics snapshot (reads CSID+0x68..+0x98 counters,
   clears CSID+0x60 = 0xFFFFFFFF and CSIPHY+0x164 = 1).

## 6. CSIPHY default mode `FUN_0041e8b4(csid, props)` `[V]`

The PHY index is `min(csid, 2)`, or `props+0x1C8` in combo mode. Settle count:
`props+0x10`, default **7** if 0. Register offsets below are byte offsets from the CSIPHY base
(rear: 0xFDA0AC00), **in the order the original writes them**:

| Step | Offset(s) | Value | Source |
|---|---|---|---|
| reset | +0x140 | `1`, wait ≥1 µs, then `0` | `FUN_0041dae8` (combo: `0x11` then `0x10`) |
| lane cfg A | +0x028 | `0` (default/combo: inputs zeroed) | packed bits |
| | +0x068 / +0x0A8 / +0x0E8 / +0x128 | `FUN_0041db54(1..4, combo)`; default mode = **0x04 / 0x28 / 0x18 / 0x08** | per-lane bit table |
| lane blocks ×5 | +0x000/+0x040/+0x080/+0x0C0/+0x100 | `0` | |
| | +0x004/+0x044/+0x084/+0x0C4/+0x104 | `0x3F` | |
| | +0x008/+0x048/+0x088/+0x0C8/+0x108 | **settle count** | ConfigResolution |
| | +0x00C/+0x04C/+0x08C/+0x0CC/+0x10C | `0xFF` | |
| | +0x010/+0x050/+0x090/+0x0D0/+0x110 | `0x22` | |
| lane enable | +0x144 | `FUN_0041dbe8(lanes, laneMap…, combo, 1, 1)`; 4 lanes, no lane map, default mode = **0x3F** (2 lanes = 0x0F) | |
| | +0x1EC | `1` | |
| lane cfg B | +0x01C/+0x05C/+0x09C/+0x0DC/+0x11C | `0x17` | |

`FUN_0041dbe8` result: bit0 = enable (arg 11), bits 1–5 = per-lane enables. ConfigPhyReset
(cmd 0x50) rewrites +0x144 with arg 10 = 0 (lanes off, enable kept) for an internal PHY reset.

## 7. CSID word packing `[V]`

- `+0x04` = `FUN_0041da00(lanes, laneMapEnable=props[0x24], map…, combo)`
  = `(lanes-1) | dl0<<4 | dl1<<8 | dl2<<12 | dl3<<16`, roughly. With no lane map and default
  mode: dl = {0, 2, 3, 4} ⇒ **4 lanes → 0x43203**. With a lane map: explicit lane numbers from
  `props+0x28..0x34` (5 → 0). The shadow default at open is 0x32103.
- `+0x08` = `(phy << 17) | 0x1000F` ⇒ rear (PHY 0) = **0x1000F**.
- `+0x20..+0x58` (16 words) = `FUN_0041da98(cidCfg)` = `((dt << 3) | dec1) << 1 | dec2`,
  where `dt = cid+0x08` and the decode format `cid+0x0C` is 1, 2 or 3 (3 sets both bits).
- `+0x10..+0x1C` pack the per-VC CID→DT bytes (value 0xFF in an input means "use the alternate byte").
- `+0x0C` is the CSID reset/command register: reset = `0xFFFFFFFF`, wait ≥1 µs, then `1`.
- Delays: `FUN_0041fa84(us)` spins in 10 µs `KeStallExecutionProcessor` steps below 20 ms, and
  uses `KeDelayExecutionThread` above that. So "1" means ≥1 µs.

## 8. AVS-supplied PHY config: cmd 0x50 `ConfigPhyReset` `[V]`

Input is a full **0x1F8-byte CSI properties block** (same layout as `DAT_00461560`), plus
`[0x1F6]` = external-reset request. It serialises with the driver mutex. An external reset goes through
`FUN_0041d8c8`. An internal reset (while streaming) rewrites CSIPHY+0x144 with lanes disabled.
So **AVS supplies part of the PHY configuration, including the lane map at +0x24..+0x3C**. A
replacement sensor driver must accept this block and keep it, not invent a lane map.

## 8a. Mode entry fill: `FUN_00407bc8` (mode-entry init from the SMIA++ library feedback) `[V]`

Mode entry = `ctx + mode*0x8A4`. Fields used by ConfigResolution and stream start:
- bpp from the data-format code `+0x878`: 1→8, **2→10**, 4→6, 7→8, otherwise 10.
- `+0x874` = vt_pix_clk_kHz×1000; `+0x7C` = op_pix_clk_kHz×1000 ("OPPclk").
- **`+0x98` DDRClk = ((op_pix_clk_kHz × bpp ÷ lanes) >> 1) × 1000** (lanes = `+0x80`), logged
  as "this->SensorMode[%d].DDRClk".
- Channels: 0x7C-byte records starting at `+0xB4`, count `+0xB0`. For a non-multipass
  configuration and a sensor model other than 0x861:
  - **ch0 image:** decode `+0x108 = 3`, type `+0x10C = 1` (pixel), `+0x110 = 0`, `+0x114 = 0`,
    **DT `+0x11C = 0x2B`** (RAW10; RAW8 → 0x2A), `+0x124 = 2`, `+0x128 = 2`, VC `+0x12C = 0`.
  - **ch1 embedded (top):** `+0x184 = 6`, `+0x188 = 2`, `+0x18C = 1` (2 for some ID strings),
    size `+0x190` = top embedded bytes (`+0xA4`), **DT `+0x198 = 0x12`**, `+0x1A0 = 2`, `+0x1A4 = 1`.
  - **ch2, only for module 0xEACA (ours):** `+0x200 = 7`, `+0x204 = 2`, `+0x208 = 1`, size
    `+0x20C`/lines `+0x210` = bottom embedded data, **DT `+0x214 = 0x36`**, `+0x21C = 2`, `+0x220 = 1`.
  - ⇒ 3 channels for this module.
- Top/bottom embedded sizes = lines (feedback +8/+9) × full line width, × 5/4 for RAW10.

### Mode 4 (2672×1504 RAW10) values

| Input | Value | Source |
|---|---|---|
| EXTCLK | 9.6 MHz (`0x0136/7 = 0x0999`) | idle list `[V]` |
| PLL | pre_pll_div 1, multiplier 120 (1152 MHz), op_pre_div 1, op_mult 120, dual-PLL (`0x0310 = 1`) | mode 4 list `[V]` |
| op_sys_clk_div / op_pix_clk_div | 1 / 10 | mode 4 list `[V]` |
| lanes / format | 4 (`0x0114 = 3`) / RAW10 (`0x0112 = 0x0A0A`) | mode 4 list `[V]` |
| requested link bit rate | `0x0820 = 4608` Mbps = 4 × 1152 | mode 4 list `[V]`, consistent with the PLL |
| op_pix_clk | 460.8 MHz total (1152 MHz × 4 lanes ÷ 10 bpp) | `[H]` the library reports the total, not per lane. That is the only reading where the original's DDRClk formula gives the physical lane rate. |
| **DDRClk** | (460800 × 10 ÷ 4) >> 1 = **576 MHz** (= 1152 Mbps per lane ÷ 2) | formula `[V]`, op_pix interpretation `[H]` |
| **PHY settle count** | ((4e9/576e6 + 100) × 200e6)/1e9 + 0.5 → **21** | formula `[V]`. The 177.78 MHz branch is unreachable (see below) `[V]` |
| Channels | image DT 0x2B VC0; embedded DT 0x12; bottom DT 0x36 | `[V]` |

### Chip family check `FUN_0041fb14` `[V]`

- Source: `FUN_00420850` maps **TLMM 0xFD510000** and reads the word at **+0x2028**, plus a word at
  **0xFD4A8000**. It decodes them into a chip ID `DAT_0083b2e0` (`FUN_00420788`; fallback 0x7E),
  then looks up a name and attributes in a 59-entry table.
- `FUN_0041fb14` maps the chip ID to a family code: 0x91/200/0xDF/0xE0 → 0x10, 0xCE → 0x11,
  0xF7 → 0x12, 0xFC → 0x13, 0xFB → 0x14, 0xCF → 0x15, 0xF6 → 0x16, 0x108 → 0x17, 0xF5 → 0x0C,
  0x93 → 0x0E, otherwise 0x0F.
- **It never returns 10 or 11**, so ConfigResolution's 177.78 MHz PHY-timer branch is dead code
  in this build. The settle count always uses 200 MHz: **21 for mode 4**, on any chip.
- The family code also picks the "CSID line buffer" branch for the pixel data rate reported to
  AVS (`nPIDataRatePPS`). That affects only the reported rate, not register values. Our chip's code isn't
  determined. A read-only TLMM+0x2028 read would settle it (the TLMM page is already mapped
  read-only in earlier builds).

## 9. What is still open

- ~~DDR clock source~~ / ~~per-channel inputs~~: resolved in §8a (DDRClk 576 MHz, settle 21 or 19,
  3 channels). The chip-revision question is also resolved: the settle count is always 21 (200 MHz timer). Still open:
  confirming that op_pix_clk is reported as the total (one read of the PHY-timer RCG rate, or of the
  library's PLL computation, would settle it).
- (2026-12-02: the second argument of `FUN_0041dae8` is resolved; it is `props+0x1C4`, the combo flag, so default mode resets 1/0 `[V]`. See `CSI_RECEIVER_REGISTER_SPEC.md`.)
- `FUN_0041d8c8` (external PHY reset), `FUN_0041f248` (combo path), and confirming the second
  argument of `FUN_0041dae8` in default mode (the decompiler shows one argument; register r1 at
  that call is `[H]` not 1, so the default reset value 1/0 applies).
- Confirm on ARM64 that AVS sends 0x50/0x3D/0x11 and then 0x02 after a successful OnInitialize.
- None of this is implemented. Every value above comes from the shipped binary, and the
  register writes stay gated behind the same evidence rules as the sensor writes.
