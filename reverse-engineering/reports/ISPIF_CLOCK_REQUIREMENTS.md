# ISPIF reset: clock and power-domain requirements (2026-11-30)

Context: v0.4.4 showed `ISPIF_CMD_ID_RESET` never completes in hardware: status0 bit 27
was never latched, and the ISP's timeout path does not clear status (see CAMERA_ROADMAP.md).
This report identifies which clocks and power domains the ISPIF depends on, which
Windows component turns each one on, and where its enable/status register is.
Labels: `[V]` verified from a shipped artifact or hardware; `[S]` public source,
cross-checked; `[H]` hypothesis.

## 1. Who turns which clock on: the device's own DSDT PEP configuration `[V]`

Source: `reverse-engineering/analysis/acpi/DSDT-table.ASL`, `\_SB.PEP0` methods `CPMD`
(package `CPCC`: JPGE, CAMP, VFE0) and `CPMX` (package `CPXC`: CAMS, CAMF, CAMT).

| PEP device | Windows node | Power state | Clocks / domains switched on |
|---|---|---|---|
| `\_SB.CAMS` | rear sensor `ACPI\QCOM2434` (our driver) | **DSTATE 0** (line ~23863) | LDO23/LDO29/LDO25/LVS1 votes, then clocks `camss_csi0_clk`, `camss_phy0_csi0phytimer_clk`, `camss_mclk0_clk`, **`camss_csi_vfe0_clk`**, `camss_csi_vfe1_clk`, `camss_csi0phy_clk`, `camss_csi0pix_clk`, `camss_csi0rdi_clk`, `camss_csi0_ahb_clk`, **`camss_ispif_ahb_clk`**, then TLMM GPIO 0xD (MCLK pad) |
| `\_SB.CAMS` | rear sensor | DSTATE 3 | the same clocks off in reverse order, then the rails |
| `\_SB.CAMF` / `\_SB.CAMT` | front / tertiary sensor | DSTATE 0 | same pattern for CSI2 / CSI2+CSI3 (also `camss_csi0_clk` and `camss_ispif_ahb_clk`) |
| `\_SB.VFE0` | ISP `ACPI\QCOM2432` | COMPONENT 0, FSTATE 0 | footswitch `VDD_CAMSS_VFE` (+`VDD_FD`), `camss_vfe_vfe0_clk`, `camss_vfe_vfe_axi_clk`, `camss_top_ahb_clk`, `camss_vfe_vfe_ahb_clk`, `camss_ahb_clk` |
| `\_SB.VFE0` | ISP | COMPONENT 2, FSTATE 0 | `VDD_CAMSS_CPP` + CPP clocks |
| `\_SB.CAMP` | camera platform `QCOM245E` | COMPONENT 0, FSTATE 0 | `VDD_CAMSS_TOP`, `camss_top_ahb_clk`, `camss_ahb_clk`, `camss_cci_cci_ahb_clk`, `camss_csi0_ahb_clk`, `camss_cci_cci_clk` |

Consequences:
- **The ISPIF interface clock (`camss_ispif_ahb_clk`) and the CSI-to-VFE / CSI0 pixel and RDI
  clocks are owned by the rear sensor node's D0 state**, not by the ISP. On a working
  Lumia the sensor device is in D0 whenever AVS uses it, so these clocks are on before
  `ISPIF_CMD_ID_RESET`. `[V]` (config) / `[H]` (runtime behaviour on Windows 11).
- The VFE0 component-0 clocks and the VFE footswitch were activated in v0.4.3
  (`IOCTL_KMD_ISP_ACTIVATE_CLOCKS`), and the reset still failed. So the VFE side alone is not enough.
- Our sensor driver never idles (no `WdfDeviceAssignS0IdleSettings`), so the node should
  be in D0 while started. Whether the PEP actually applies the CAMS DSTATE 0 package on
  this Windows 11 install is **unverified** `[H]`. That is what the next diagnostic measures.

## 2. Register locations `[S]`, cross-checked against hardware `[V]`

Source: mainline Linux `drivers/clk/qcom/mmcc-msm8994.c` (fetched 2026-11-30). This is the
same source as the existing `LUMIA_MMCC_*` constants. **Cross-check:** `camss_mclk0_clk`
0x3384, `camss_cci_cci_clk` 0x3344 and `camss_cci_cci_ahb_clk` 0x3348 from this file
are the offsets that returned live CBCR values (0x1) on the phone in v0.2.17/v0.2.20.
MMCC base 0xFD8C0000. All entries below are in the already-validated page 0xFD8C3000–0xFD8C3FFF.

| Clock / domain | Offset | Owner (DSDT) |
|---|---|---|
| `camss_ispif_ahb_clk` CBCR | 0x3224 | CAMS D0 |
| `camss_csi_vfe0_clk` CBCR | 0x3704 | CAMS D0 |
| `camss_csi_vfe1_clk` CBCR | 0x3714 | CAMS D0 |
| `camss_csi0_clk` CBCR | 0x30B4 | CAMS D0 |
| `camss_csi0_ahb_clk` CBCR | 0x30BC | CAMS D0 / CAMP |
| `camss_csi0phy_clk` CBCR | 0x30C4 | CAMS D0 |
| `camss_csi0rdi_clk` CBCR | 0x30D4 | CAMS D0 |
| `camss_csi0pix_clk` CBCR | 0x30E4 | CAMS D0 |
| `camss_phy0_csi0phytimer_clk` CBCR | 0x3024 | CAMS D0 |
| `camss_mclk0_clk` CBCR | 0x3384 | CAMS D0 (validated) |
| `camss_top_ahb_clk` CBCR | 0x3484 | VFE0 c0 / CAMP |
| `camss_ahb_clk` CBCR | 0x348C | VFE0 c0 / CAMP |
| `camss_vfe_vfe0_clk` CBCR | 0x36A8 | VFE0 c0 |
| `camss_vfe_vfe_ahb_clk` CBCR | 0x36B8 | VFE0 c0 |
| `camss_vfe_vfe_axi_clk` CBCR | 0x36BC | VFE0 c0 |
| `camss_top_gdsc` GDSCR | 0x34A0 | `VDD_CAMSS_TOP` (CAMP) |
| `vfe_gdsc` GDSCR | 0x36A4 | `VDD_CAMSS_VFE` (VFE0 c0) |
| `csi0_clk_src` CMD_RCGR | 0x3090 | — |
| `vfe0_clk_src` CMD_RCGR | 0x3600 | — |

CBCR semantics (clk_branch2, as already used): bit 0 = CLK_ENABLE, bit 31 = CLK_OFF. GDSCR
bit 31 = PWR_ON status `[S]`: the same convention as Linux `gdsc.c`. It is not yet validated on this phone.

## 2a. Result and ARM32/ARM64 ISP comparison (2026-11-30)

- **v0.4.5 on hardware `[HW]`:** all 15 clocks above run and both GDSCs are on throughout the
  2.0 s reset wait. The reset-done bit still never sets.
- **ARM32 vs ARM64 `qccamisp8994` `[V]`:** the ISPIF code is functionally identical.
  - Command handler (ARM32 `FUN_004142dc`): POWER_ON (500) and POWER_OFF (501) **only log, in
    both builds**. RESET (502) calls `DAL_ispif_reset`.
  - `DAL_ispif_reset` (ARM32 `FUN_00466f7c` vs ARM64 `FUN_14001ee40`): same steps. Mask write at
    `ISPIF + vfe*0x200 + 0x208` (`FUN_0041560c`), `0xF1FFF`→+0x8 and `0xF1FF9`→+0x0C
    (`FUN_00415adc`), 2000 ms wait, mask restored afterwards. ARM32 additionally calls
    "set/release default clocks" (`FUN_00416050`), but that function is a stub that returns 0.
  - ⇒ **The WOA ARM64 ISP port is not the cause.** The same code worked on Windows 10 Mobile,
    so the hardware state at the time of the reset must differ.
- **Clocks not yet sampled** (offsets `[S]` mmcc-msm8994.c, same page 0xFD8C3000):

  | Clock | Offset | Turned on by (DSDT) |
  |---|---|---|
  | camss_csi1_clk / csi1_ahb / csi1rdi / csi1pix | 0x3124 / 0x3128 / 0x3144 / 0x3154 | **nothing** (no csi1 entry in the DSDT) |
  | camss_csi2_clk / csi2rdi / csi2pix | 0x3184 / 0x31A4 / 0x31B4 | CAMF (front) and CAMT D0 |
  | camss_csi3_clk / csi3rdi / csi3pix | 0x31E4 / 0x3204 / 0x3214 | CAMT (tertiary) D0 |
  | camss_vfe_vfe1_clk | 0x36AC | VFE0 component 1, which `IOCTL_KMD_ISP_ACTIVATE_CLOCKS` does **not** activate (0, 2, 3 only) |
  | camss_vfe_cpp_clk | 0x36B0 | VFE0 component 2 |

  `[H]` The reset command `0xF1FFF` resets several ISPIF sub-blocks, possibly including the VFE1
  path. If one of them has no clock, that sub-block may never acknowledge the reset. VFE1 core is
  the strongest candidate: no step before the reset turns it on. The DSDT never turns on csi1, so
  it is less likely to be required.
- **Proposed v0.4.6 (read-only, same page/gating):** add these 12 CBCRs, plus ISPIF +0x000
  (version) and the reset-command registers +0x008/+0x00C during the wait. That shows whether the reset bits
  stay set, i.e. which sub-block is stuck.

## 3. Proposed v0.4.5 diagnostic (read-only)

- **Map:** reuse the MMCC page mapping pattern (0xFD8C3000, 4 KB). Reads only, no writes;
  the verifier enforces that.
- **Correct timing** (from the v0.4.4 analysis): AVS sends sensor **open (cmd 0x00) about 45 ms before**
  `ISPIF_CMD_ID_RESET`, and sends close only after the 2.0 s timeout. Start the window at open:
  +50 ms, then every 100 ms, 20 samples (covers +50…+1950 ms of the reset wait).
- **Per sample:** the 15 CBCRs + 2 GDSCRs above, plus ISPIF status0/1/2 and mask, now actually inside the wait.
- **Also one baseline sample** at the first GETFNTABLE (boot, before any Camera-app use).
- **How to read it:**
  - `camss_ispif_ahb_clk` / `csi_vfe0` / `csi0pix` / `csi0rdi` show CLK_OFF during the wait:
    the CAMS DSTATE 0 package is not applied. Next: find out why (PEP device acceptance /
    D-state reporting for our node). Fixing it does not need any register writes.
  - All on, but the reset is still not latched: the clocks are fine, and the reset depends on something
    else (e.g. the CSID/CSIPHY setup that the stubbed ARM64 core would do).
- **Risk:** low. Same page and read type as v0.2.17/v0.2.20; the ISPIF reads were validated live in v0.4.4.
