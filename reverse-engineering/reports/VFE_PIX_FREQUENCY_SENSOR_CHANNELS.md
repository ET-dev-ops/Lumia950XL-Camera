# "VFE PIX interface frequency 0 invalid": the sensor per-channel table (cmd 0x11), recovered 2026-12-01

Labels: `[V]` decompiled from the analysed binaries; `[HW]` observed on the phone; `[S]` public standard; `[H]` hypothesis.
Exports: `reverse-engineering/reports/ghidra/targeted/{qccamavs8994.arm64.sys,qccamisp8994.arm64.sys,qccamrearsensor_primarySMIApp8994.arm.sys}/pixelrate/`.

## 1. Failure `[HW]` (v0.4.16)

`OnConfigureVideo` → "Configure Sensor" now passes. "Configure VFE" fails in VFEService `CPreviewConfigurer::ConfigureISPIF`:
- ISP: "VFE0: VFE PIX interface frequency 0 invalid";
- VFE cmd 0xB7 → 0x0E;
- `StartVideo` → 0xE801000E.

## 2. ISP check (`qccamisp8994` `FUN_14007c370`) `[V]`

VFE cmd 0xB7 input `{u32 interface, u32 rdiIndex, u32 value}`:
- **Pixel interface 0/1:** `value` must be **non-zero and ≤ `ctx+0x1B0C`** (VFE maximum clock). It is stored as the interface frequency.
- **RDI interfaces 2–4:** frequency = `(value >> 5) × 1000`, with the same bound.

`[V DSDT]` The VFE0 clock P-states are 80/100/200/320/400/480/533/**600 MHz**. `[H]` The bound is 600 MHz.

## 3. Where AVS gets the value `[V]`

- VFEService `CPreviewConfigurer` (`FUN_1400ae510`) → ConfigureISPIF = `FUN_1400a2050` (fill) + `FUN_1400a2978` (send 0xB7, 0x1F8, optionally 0x1FE per interface).
- The fill zeroes a **0x240-byte** table and copies it from camera settings vt `+0x6D8`. That is the **sensor per-channel table returned by sensor
  cmd 0x11** (16 entries × 0x24).
- `FUN_1400a22f0` walks the entries. Entry layout, with field names from AVS's own log string ("nCSIDIndex, nCID, nRDIDataRatekbps, rdiInterface,
  rdiFrameInfo.W/H, csiDT, stereoCamera"):

| Off | Field | Use |
|---|---|---|
| +0x00 | CSID index | interface CSID |
| +0x04 | CID | per-CID enable |
| **+0x08** | **data rate** (pixel: pixels/s; RDI: kbps) | **pixel entry → VFE 0xB7 frequency word** |
| +0x0C | type: 1 = PIXEL, 2 = RDI | other values skipped |
| +0x10 | RDI interface | |
| +0x14 / +0x18 | width / height | |
| +0x1C | csiDT: an AVS **enum**, not a raw MIPI DT (`AVS_MODE_LIST_LAYOUT.md` §4) | RDI records only |
| +0x20 | stereo | |

- **Phone `[HW]` (v0.4.16 call list):** AVS sends 0x11 twice per session.
  - Seq 974, after open: the OnInitialize query (`FUN_14001dc10`).
  - Seq 992/993, at ConfigureISPIF: **0x22, then 0x11**.

  Our probe answered 0x14 to both. On 0x14 the wrapper `FUN_14003acd8` sets record 0's type to 1 (PIXEL) and returns success. The result is one PIXEL record with rate 0, hence frequency 0.

### 3a. Settings methods behind ConfigureISPIF (2026-12-01) `[V]`

Settings vtable base 0x140179EE0 (exports: `qccamavs8994.arm64.sys/pixelrate2/`, `pixelrate3/`).
- **+0x6D8 = `FUN_14004ac98`** → sensor service +0xA0 → `FUN_14003acd8` → **cmd 0x11** (In none, Out 0x240; success if retLen ≤ 0x240; requires sensor state 3/4). The table is fetched fresh at configure time; there is no cached copy.
- **+0xBC8 = `FUN_14004f340`** → sensor +0x110 → `FUN_14003b490` → **cmd 0x22** (out 4). If the reply is 0x14, the value comes instead from a VFE-side object (`this+0x15890` vt+0x48, field +0x44). This is the **dual-VFE split threshold**:
  - A pixel record whose rate exceeds it is split over two interfaces (`FUN_1400a2260`).
  - The split happens only when a settings flag (`+0x4C`) is 1.
  - W10M does not handle 0x22, so it stays 0x14.
- **Other table consumers:**
  - `FUN_1400a21d8` takes the **highest PIXEL rate**. `[H]` It drives the VFE clock vote.
  - `FUN_140093c00`/`FUN_140093d08` read only RDI records with csiDT 6/9.
  - `FUN_1400a14c8` (RAW output path) needs an RDI record and otherwise returns 0x27; it is not on the preview path.
  - The PIXEL branch of `FUN_1400a22f0` reads only CSID, CID and rate.

## 4. What the W10M sensor returned (ARM32 `FUN_00403a10` = ConfigResolution, filling handle+0xBC; cmd 0x11 copies it) `[V]`

For each stream of the selected DCC mode:
- `+0x00` CSID = `ctx+0x20`;
- `+0x04` CID = channel counter;
- `+0x0C` type = channel `+0x10C`, `+0x10` = channel `+0x110`;
- `+0x14` width = mode `+0x888`, `+0x18` height = mode `+0xA8`;
- `+0x1C` DT = channel `+0x108`, `+0x20` = 0.

**Data rate (pixel channel):**
```
nPIDataRatePPS = (DDR_clock / bits_per_pixel) * lanes * 2         (mode +0x98, +0x8B4, +0x80)
on most chip revisions:  nPIDataRatePPS *= (width + 32) / (width + mode+0x890)   ("Setting nPIDataRatePPS from %d to %d")
on others ("CSID Linebuffer doesn't exist"): unscaled
```

RDI: `(DDR / 1000) * lanes * 2` kbps.

## 5. Values for our mode (DCC `0AEACA05.dcc`, mode 4) `[V]` DCC, `[S]` MIPI CSI-2

- 2672×1504, CSI format 0x0A0A (RAW10, 10 bpp), 4 lanes, line length 6024.
- `requested_link_bit_rate` (SMIA++ 0x0820) = **4608 Mbps** total (1152 Mbps/lane, DDR clock 576 MHz).
- Unscaled pixel data rate = 4608e6 / 10 = **460,800,000 pixels/s**, i.e. `(576e6/10)·4·2`, the W10M formula.
- Independent check: the generator's PLL-derived pixel rate is 460,688 kHz.
- 460.8 MHz ≤ 600 MHz, so it passes the ISP bound. The W10M line-buffer scaling needs mode `+0x890` (DCC metadata, not decoded) and would give a lower
  value. Unscaled is the conservative choice: the VFE gets clocked for the full burst rate.
- **Correction (2026-12-01):** +0x1C is an AVS enum read only on RDI records, so the raw MIPI RAW10 DT (0x2B `[S]`) does not belong there. W10M's runtime
  value (channel +0x108 from the parsed DCC) is not decoded. v0.4.17 uses 0 `[H]`, which matches none of the special values (6, 9).
- `[H]` The CSID line-buffer scaling would give ≈ 460.8·(2672+32)/6024 ≈ 207 Mpx/s if mode `+0x890` were the horizontal blanking (6024 − 2672). That is
  not decoded either. If the ISP rejects 460.8 MHz, that scaling is the next candidate.

## 6. v0.4.17 (built 2026-12-01; not yet tested on the phone)

- **Generator** (`tools/gen_dcc_tables.py`) exports:
  - `LUMIA_DCC_MODE_BITS_PER_PIXEL 10`, `LUMIA_DCC_MODE_LINK_MBPS 4608`, `LUMIA_DCC_MODE_PIX_RATE_PPS 460800000`.
  - It rejects a fractional link rate, compressed formats, a mismatch of more than 1% against the PLL rate (460,687,500), and anything above 600 MHz.
- **Probe replies to 0x11** (In none, Out exactly 0x240; anything else → 0x0E):
  - Entry 0 = `{CSID 0, CID 0, 460800000, PIXEL, 0, 2672, 1504, 0, 0}`; entries 1–15 are zero.
  - 0x22 stays 0x14 like W10M.
  - Canned; no hardware.
- **Package:**
  - Release, test-signed, DriverVer 12/01/2026 0.4.17.0.
  - `Lumia950XLSensor.sys` SHA-256 `550913A18037CFE4C3809B266E7D0BECEB3BB394F315C4677E3212E2D7E3327A`.
  - The verifier passes for Debug and Release.
- **Expected:**
  - `ConfigureISPIF` passes and "Configure VFE" completes.
  - AVS then likely issues stream start (sensor cmd 0x02, still answered OK with no real stream) and waits for frames.
  - That is the point where real streaming (DCC mode programming, CSID/CSIPHY setup at 0x02, AEC 0x46) becomes the next work item.
- `[H]` Risk: with the VFE started and no CSI input, expect frame or SOF timeouts, not a crash.

## 7. HARDWARE RESULT: v0.4.17, 2026-12-01 `[HW]`

Evidence: `testing/logs/camtrace-2026-11-30/avs-probe-dump-v0417.log`, `decoded-probe17.txt`, `camtrace-live15.etl`, `decoded-live15.txt`.

- **Install:** pnputil rc=0, oem198.inf, bound to QCOM2434/2436/2439. Unarmed reboot healthy; armed boot 2026-12-01 00:33. Camera opened three times. No crash, no new event 41/1001/6008, no new minidump.
- **Sensor side:**
  - Cmd 0x11 → 0 at OnInitialize (seq 986) and at ConfigureISPIF (seq 1005); cmd 0x22 → 0x14 as intended.
  - The FD power-up, CSI mux open/close and 0x3C preview request behaved as in v0.4.16.
- **The fix worked, three times out of three:**
  - AVS logs `PIXEL nCID = 0` and `DATA RATE CONFIG 0.vfeInterface = 0, intfNum= 0, datatRate=460800000`.
  - The ISP logs `VFE0: VFE PIX interface frequency set 460800000 success`, so the 600 MHz bound accepts it.
  - ISPIF `INTF_CFG` (uidControl 504 = VFE cmd 0x1F8) runs: `DAL_ispif_intf_cfg intf 0x1 vfe 0`.
  - All four v0.4.16 ISP errors are gone, and **ConfigureISPIF now passes**.
- **New blocker:**
  - **`CPreviewConfigurer::ConfigureOperation failed = 1`** (PreviewConfigurer.cpp:101) → Configurer Type 42, result 1 → `StartVideo` 0xE8010001.
  - `[V]` ConfigureOperation = `FUN_1400af6d0`: it fills (`FUN_1400c65a8`) and sends (`FUN_1400c6868`) **VFE cmd 8, 0x20 bytes** (the operation config).
  - The fill uses the sensor output-format chain (`FUN_1400ad688`: cmds 0x14/0x15/0x16/0x17/0x10, all answered at seq 1011–1015). From it:
    - +0x08 is the bit depth from settings vt+0xA90 (8/10/12 → 0/1/2);
    - +0x10 is the Bayer order from the cmd 0x14 format (1..4 → 3..0).
    - The fill then calls `FUN_1400c6790`.
  - The ISP never logs processing a cmd 8, so **the fill fails before the send** `[HW+V]`. The step that returns 1 is not identified yet; the candidates are `FUN_1400c6790` and the settings queries.
