# Windows 10 Mobile vs WOA boot environment: firmware and ACPI comparison (2026-12-01)

Labels: `[V]` verified from bytes/hardware, `[S]` public documentation, `[H]` hypothesis.

## 1. Sources

- **Phone eMMC, read-only raw copies** (over SSH, `CreateFile(\\.\PhysicalDrive0, GENERIC_READ)`), kept in
  `reverse-engineering/analysis/phone-partitions/`:
  - Partition 19 (GPT type `400ffdcd-…`, 2 MB): **the original Microsoft Lumia UEFI**, codename "Cityman",
    `FW_VER 3.0.Jun 11 2016.10780053.M8994RELTTNWZA10780053`, signed with "Nokia Windows Bootloader
    Trustroot CA". SHA-256 `9b9483fd…3e11e7`. Its LZMA firmware volume was decompressed to
    `part19-decompressed.bin` (8,989,064 bytes).
  - Partition 34 (GPT type `543c031a-…`, 8 MB FAT12): **PLAT**, holding the Windows 10 Mobile ACPI tables in `/ACPI/` (extracted
    to `phone-partitions/plat/`), plus the PLAT packages `MMO.SOC_QC8994` / `MMO.DEVICE_CITYMAN_LTE_ROW_DSDS`
    version 1078.53.16236.35005.
  - Partition 1 (DPP) was identified as device provisioning (certificates, SIM lock, device keys). It is **not
    kept**: the copies were deleted on the PC and the phone.
- WOA ACPI: the community `Lumia950XLPkg` UEFI sections (`woa/Downloaded/MSM8994.UEFI.Lumia.950.XL`), already
  decoded in `analysis/acpi/`.

## 2. Boot path `[V]`

The phone still boots the **original Microsoft UEFI** (partition 19). It then chain-loads the community `Lumia950XLPkg` UEFI,
which installs its own ACPI tables. On Windows 10 Mobile, Microsoft's `ACPIPlatformDXE` instead loads the tables as files from PLAT
("Successfully read ACPI tables from plat partition in eMMC GPP") and patches named AML variables at
boot (`SetAmlVariable` callbacks).

## 3. ACPI comparison `[V]`

| Table | Original (PLAT) | WOA | Result |
|---|---|---|---|
| DSDT | 184,851 | 184,851 | 56 bytes differ, all in 14 boot-patched variables (below) |
| SSDT | 4,736 | 4,736 | **identical** |
| FACS | 64 | 64 | **identical** |
| CSRT, DBG2, FPDT, GTDT, MCFG | | same size | only the checksum byte (offset 9) differs |
| APIC (MADT) | 732 | 732 | 74 bytes (CPU/GIC entries) |
| FACP | 244 | 276 | newer FADT revision on WOA |
| TPM2 | 84 | 84 | 4 bytes |
| PPTT | – | present | WOA only |

The 14 DSDT variables, original placeholder → WOA value:
- `SOID` 0xFFFFFFFF → **0xCF** (MSM8994 chip ID)
- `SIDS` "899400000000000" → "MSM8994"
- `SIDV` → 0x00020001 (v2.1)
- `SVMJ`/`SVMI`/`SDFE`/`SIDM`
- `PSCI` "000" → "003"
- the modem remote-FS/RFSA buffers `RMTB`/`RMTX`/`RFMB`/`RFMS`/`RFAB`/`RFAS`

**No camera device, resource, PEP DSTATE/FSTATE package or `_DEP` differs.** For the camera, the WOA ACPI is the
Windows 10 Mobile ACPI. Side result: SOID 0xCF → the original sensor's chip-family code is **0x15**
(`FUN_0041fb14`).

## 4. Lead: CAMSS access protection (XPU2 / VMIDMT) `[V]` strings, `[H]` interpretation

The Microsoft UEFI contains a register-region name table that includes `MMSS_A_CAMSS_XPU2`,
`MMSS_A_CAMSS_VMIDMT`, `MMSS_A_ISPIF`, `MMSS_A_CSID_0..3`, `MMSS_A_CSI_PHY_0..2`, `MMSS_A_CCI` and the VBIF/MMU
context banks for VFE/CPP/JPEG/FD.

`[H]` On Qualcomm SoCs these XPU/VMIDMT units gate bus access to the CAMSS registers and are programmed by
secure firmware. Their configuration is lost when the CAMSS power domain collapses unless it is restored
(Linux msm kernels ask TrustZone to "restore secure config" after an MMSS power-collapse `[S]`, recalled, not yet re-checked).
If HLOS **writes** to the ISPIF are being dropped, every observation so far fits:
- reads work (mask, status, reset-command words all read back)
- the reset-command registers read **0x1 at boot, before any reset, and never change**, i.e. we never saw the ISP's `0xF1FFF` write
- the IRQ mask already reads **0x08000000 at the boot baseline**, before the Camera app ran any reset
- the reset never completes, whatever is clocked

## 5. Next test (needs approval: hardware write)

**ISPIF write-landing test.** Write a harmless, documented ISPIF register to a different value, read it back, and
restore it. Candidate: the IRQ mask word +0x208 (the ISP itself writes it; its current value is 0x08000000). Toggle
one bit while the ISP is idle (boot, before any Camera app use), then restore.
- Reads back changed: writes land, so the XPU idea is dead.
- Reads back unchanged: HLOS writes are dropped. Next, find who restores the CAMSS secure
  configuration on Windows 10 Mobile (SMMU/PEP/TZ call) and replicate it.

## 6. Result of the write-landing test (v0.4.10, 2026-12-01) `[V]` hardware

Run once at boot (first GETFNTABLE, ISP idle, ISPIF AHB clocks verified on):

| Step | ISPIF +0x208 |
|---|---|
| original read | 0x08000000 |
| written (bit 27 flipped) | 0x00000000 |
| read back | **0x00000000** |
| original written back, read | 0x08000000 |

The armed boot was clean (no event 41/1001, no new dump). Source: `testing/logs/camtrace-2026-11-30/avs-probe-dump-v0410.log`.

**Conclusion:** HLOS writes to the ISPIF page land, so section 4's XPU2/VMIDMT write-blocking hypothesis is refuted.
- The reset-command words +0x8/+0xC are in the same 4 KB page. `[H]` A finer-grained register-protection partition inside the page is not excluded by this test alone, but nothing points to one.
- The constant 0x1 in +0x8/+0xC is now best read as bits 1–19 self-clearing after the ISP's write, with bit 0 a persistent control bit (`[H]`, as noted for v0.4.6).
- The reset-done bit still never latches.

Next lead (from the core comparison): `Sensor::CService::ConfigureCsiClockMuxes()` (ARM32 sensor vtable +0xE4) has no ARM64 counterpart. Recover its register writes from the ARM32 sensor driver before any further hardware test.

Update 2026-12-01: recovered. See `CSI_CLOCK_MUX_CONFIG.md`. The sensor's open sends the mux config before the reset on W10M, and nothing does on WOA.

Update 2026-12-01: v0.4.11 (built, not yet on device) mirrors the W10M open/close mux calls and retires this write test.
