# "ConfigureOperation failed = 1": sensor cmd 0x10, recovered 2026-12-01

Labels:
- `[V]` decompiled;
- `[HW]` phone evidence;
- `[H]` hypothesis.

Exports:
- `reverse-engineering/reports/ghidra/targeted/qccamavs8994.arm64.sys/configop/`;
- `reverse-engineering/reports/ghidra/targeted/qccamrearsensor_primarySMIApp8994.arm.sys/configop/` (including `grep-0x6c.txt`).

## 1. Failure `[HW]` (v0.4.17, `camtrace-live15.etl`)

- ConfigureISPIF passes: `VFE PIX interface frequency set 460800000 success`, then ISPIF `INTF_CFG`.
- The next step fails, three times out of three:
  - `CPreviewConfigurer::ConfigureOperation failed = 1` (PreviewConfigurer.cpp:101);
  - Configurer Type 42 → 1;
  - `StartVideo` 0xE8010001.
- No ISP line follows, and no `VFE_CMD_ID_OPERATION_CONFIG` is processed.

## 2. ConfigureOperation `[V]`

`FUN_1400ae510` (CPreviewConfigurer) runs these steps in order:
1. StripeBufferOffset;
2. SessionManager;
3. ISPIF;
4. **Operation `FUN_1400af6d0`**;
5. CAMIF `FUN_1400af5f8`;
6. CDS, MainScaler, …

`FUN_1400af6d0` builds a 0x20-byte block with `FUN_1400c65a8` and sends it with `FUN_1400c6868`. The send is AVS→ISP **cmd 8 = `VFE_CMD_ID_OPERATION_CONFIG`** (ISP string table).

`FUN_1400c65a8` (the asm gives the real return paths; the decompiler dropped two of them):

| Step | Source | Fails with |
|---|---|---|
| `FUN_1400ad688(this+0x10, settings)` | sensor cmds 0x14, 0x15, 0x16, 0x17, 0x10 → 0xA4-byte aggregate | its status |
| +0x08 bit depth | settings vt+0xA90 (`FUN_14004da08`), 8/10/12 → 0/1/2 | its status, or 0x10 |
| +0x10 pixel order | aggregate +0x00 = **cmd 0x14 format**: 1..4 → 3..0, 6..9 → 4..7 | **1** for any other value |
| `FUN_1400c6790` | aggregate +0x9C/+0xA0 = **cmd 0x10 reply** | **1** unless +0x00 ∈ 1..4 |
| `[block+0x30]` vt+0x818 | flag → +0x24 | its status |

**`FUN_1400c6790`:**

| cmd 0x10 +0x00 | +0x04 | block +0x14 | block +0x0C |
|---|---|---|---|
| 1 | – | 1 | 0 |
| 2 | – | 2 | 0 |
| 3 | 0 (or ≠ 1) | 3 | 0 |
| 3 | 1 | 4 | 0 |
| 4 | – | 0 | 1 |
| other | | **return 1** | |

After that, settings→vt+0xAA8 may set +0x0C = 2.

**Cause `[V+HW]`:**
- Since v0.4.1 the probe answers cmd 0x10 with **8 zero bytes and status 0**. Its +0x00 = 0, so `FUN_1400c6790` returns 1.
- Our cmd 0x14 format (1..4) passes the earlier switch.
- Before v0.4.1, 0x10 returned 0x14, and the wrapper `FUN_14003ac40` turned that into `*out = 1`.

## 3. What W10M returned `[V]`

- **Copy:** ARM32 cmd 0x10 copies 8 bytes from handle+0xB4. `FUN_00404790` (open) fills it with `{ctx+0x6C, ctx+0x20}`; ctx+0x20 is the CSID index (the same field as the cmd 0x11 table's CSID).
- **The value 3:** `FUN_0040a4b8` (after `cam_drv_init` succeeds) sets **`ctx+0x6C = 3`** unconditionally. No other function writes the sensor-context field: the full-decompile search `grep-0x6c.txt` finds only writes to other objects.
- **What it gates:**
  - In ConfigResolution (`FUN_00403a10`), `ctx+0x6C == 3` enables the **MIPI CSI** setup: DDR clock `+0x98`, lanes `+0x80`, "MIPICsiPropSettleCount".
  - Stream start (`FUN_00403044`) and stream stop (`FUN_0040323c`) test the same field.
  - `[H]` 3 = MIPI CSI-2 sensor interface.
- ⇒ **The W10M reply is `{3, 0}`** (CSID 0 for the rear). In the ARM64 AVS that becomes operation-config +0x14 = 3, +0x0C = 0.

## 4. Fix (proposed v0.4.18; needs approval)

- **Cmd 0x10:** In none, Out ≥ 8, reply `{3, LUMIA_CSI_MUX_REAR_CSID}`, Ret 8. Canned, no hardware.
- **Pixel channel csiDT:** change it from 0 to **3**, the W10M value.
  - W10M mode-entry channel 0 `+0x108 = 3` (`REAR_SENSOR_CSI_PROGRAMMING.md` §8a). The chip-family-10/11 branch of `FUN_00404790` also writes 3 there.
  - The ARM64 PIXEL path ignores it `[V]`, so this only makes the reply match W10M.

## 5. Next blocker, already visible statically: ConfigureCAMIF `[V]`

CAMIF = `FUN_1400af5f8` → `FUN_140094508`. It runs only when settings vt+0x760 is set, and it reuses the same aggregate:
- **Sync (cmd 0x17, 0x38 B) — `FUN_1400946e8` returns 1 unless:**
  - +0x0C ∈ {1, 2};
  - +0x08 ∈ {1, 2};
  - +0x00 syncMode ∈ {1, 2, 3} (otherwise it logs "syncMode=0x%x").
  - Bytes +0x10/+0x14/+0x18/+0x1C are copied as well.
  - **Our reply is all zeros, so CAMIF will fail with 1.**
- **Window (cmd 0x16, ARM64 0x44 B), as fields of the CAMIF config:**
  - linesPerFrame = +0x08, pixelsPerLine = +0x0C;
  - firstPixel = +0x14, lastPixel = +0x1C − 1;
  - firstLine = +0x10, lastLine = +0x18 − 1.
  - The other configs (YUV halving, stripes) are left aside.
- **W10M fill, ConfigResolution, handle+0x34C (cmd 0x16, ARM32 0x4C B):**
  - +0x00 = mode `+0x88C + 0x894`, +0x04 = `+0x888 + 0x890`;
  - +0x08 = `+0x88C`, +0x0C = `+0x888`;
  - +0x10 = `+0x89C`, +0x14 = `+0x898`;
  - +0x18 = `+0x884 + 0x89C`, +0x1C = `+0x880 + 0x898`;
  - +0x20 = `+0x880`, +0x24 = `+0x884`.
- **W10M fill for cmd 0x17** (handle+0x398, 0x38 B): `{1, mode+0x84, mode+0x88, mode+0x8C, 0…}`.
- **Mode-entry geometry** (`FUN_00407bc8`) comes from the SMIA++ library's `config_feedback->p_mode` frame format:
  - +0x898 first pixel = black + dummy + dummy2 pixels on the left;
  - +0x89C first line = the same, for the top rows;
  - +0x888 CSI line width = active width + left/right black/dummy pixels;
  - +0x88C height = the same, for the rows;
  - +0x890/+0x894 = line length / frame length minus those;
  - +0x880/+0x884 and +0x84/+0x88/+0x8C are set elsewhere.
  - **Not decoded yet:** the p_mode values for mode 4 (black/dummy counts) and the writer of +0x84/+0x88/+0x8C. That is the next RE item.
- **W10M channel table for our module:**
  - **3 channels** (§8a): PIXEL (csiDT 3), top embedded RDI (csiDT 6, DT 0x12), bottom embedded RDI (csiDT 7, DT 0x36).
  - v0.4.17 returns only the PIXEL entry. That is enough for ConfigureISPIF `[HW]`. `[H]` The RDI entries matter once embedded-data statistics are needed.
