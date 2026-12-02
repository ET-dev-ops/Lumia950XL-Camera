# VFE bandwidth vote rejected: ISP/PEP component-count mismatch

Date: 2026-12-01. Status: static RE complete. The root cause is a strong hypothesis `[H]`. It is not yet observed directly on the device.

Labels: `[V]` verified from binaries or firmware. `[HW]` observed on the phone. `[H]` hypothesis. `[D]` vendor documentation.

## 1. Symptom `[HW]`

v0.4.23 MediaCapture test (`testing/logs/camtrace-2026-11-30/decoded-live23.txt`, lines 1825–1846):

```
VFE CLK transitioning to state 1
vfe clock request: nVfeCoreClkFreq = 506880000, approvedClk = 533000000
vfe bw request: approvedClk = 533000000 ... totalBytesPerSec = 0x346b5790
VFE_BW transitioning to state a
(Error) VFE0: Failed to request bandwidth for start precapture.   vfe_drv_utils.c(3079)
(Error) VFE0: VFE start failed, with result = -1073741637          (0xC00000BB STATUS_NOT_SUPPORTED)
```

The result: `WPB_VIDEO` Start failed, and the recording is 0 bytes.

## 2. ISP side: `qccamisp8994.arm64.sys` `[V]`

- **Binary:** the phone's DriverStore copy is SHA-256 `22E946413ACED6C7…0C14FAB4`, identical to WOA.Deployer `HARDWARE.CAMERA.MMO_8994/Drivers/Camera/ISP/arm64`.
- **Decompile:** `reports/ghidra/targeted/qccamisp8994.arm64.sys/bandwidth/all-decompiled.txt` (636 functions).

### Vote path

| Function | Role |
|---|---|
| `FUN_140032778` | VFE clock (mode 2) and bandwidth (mode 3) request. The BW figure is Σ over write masters of `bpp × approvedClk / 8`, plus 10%. |
| `FUN_140001348` | VFE clock: frequency → state via the table at `0x1400014b8`, then `FUN_140008d28(comp, state, set 0)`. **Its return value is discarded by the caller.** |
| `FUN_1400014d8` | VFE bandwidth: bytes/s → state via the u64 table at `0x140001618`, then `FUN_140008d28(comp, state, set 1)`. Its status is returned and checked. |
| `FUN_140001678` / `FUN_140001788` | CPP bandwidth / clock, component 2. |
| `FUN_140008d28` | Requires the component to be active (`DAT_140060d58[comp]`), then calls `PoFxPowerControl(handle, &GUID, req, 0x20, out, 0x18, …)`. |

The bandwidth thresholds are 3.6e9, 3.3e9, … 300e6 bytes/s, in steps of 300 MB/s. The request of 879,450,000 bytes/s is above 600e6, so it maps to **state 10 (0xA)**. The VFE component is the VFE index, so VFE0 is component 0.

- **Request block (0x20 bytes):** `+0x00` = 2, `+0x04` = component, `+0x08` = 0, `+0x10` = pointer to the block itself when IRQL > 0 (otherwise 0), `+0x18` = perf-state set, `+0x1C` = state.
- **Control GUID:** `9942B45E-2C94-41F3-A15C-C1A591C70469` (at `0x140043520`).

### PoFx registration (`FUN_1400087b0`, "Camera_Register_PowerManager")

- `PO_FX_DEVICE` version 1, **ComponentCount = 4**, each component with IdleStateCount = 2.
- Component IDs, from the table at `0x140051160`:
  - 0 `E884ABFB-E436-40BA-8B30-C47743826167`
  - 1 `81D5BC0A-6C69-4546-AC6F-3610347A8A61`
  - 2 `B8BB2011-8101-48D2-9B7C-81B939914A02`
  - 3 `CFE3EAE8-3786-4390-A16D-9C6C76A138B9`
- Component 3 is activated and idled in the CPP path (`FUN_1400216c8`/`FUN_1400216e8`) and by the power-up routine `FUN_1400070c0`, together with components 0 and 2. Its intended PEP resources are unknown.

### Logging limit

Lines logged with category 9 (`[POWER]`, which includes "PoFxPowerControl failed- status=…") have no case in the ETW switch of the logger `FUN_140008308`. They reach only DbgPrint, so our ETW trace cannot show the clock vote's status.

## 3. W10M ISP: `qccamisp8994.arm.sys` `[V]`

- **Decompile:** `reports/ghidra/targeted/qccamisp8994.arm.sys/bandwidth/all-decompiled.txt`.
- `FUN_004076e4` registers **3 components**: both loops run `< 3`. The IDs are the same as ARM64 components 0–2.
- `FUN_00407b60` calls `PoFxPowerControl` with the **same GUID** but a 0x18-byte request.
- The W10M driver never logs `VFE_BW transitioning`.

## 4. ACPI: VFE0 PEP entry `[V]`

- The phone's live DSDT (`HKLM\HARDWARE\ACPI\DSDT\QCOMM_\MSM8994_\00000003`, saved as `analysis/acpi/DSDT-live-2026-12-01.aml`) is byte-identical to the WOA UEFI built-in DSDT (`analysis/acpi/DSDT-table.aml`, SHA-256 `BE6CB0C5…7260FB`).
- The W10M PLAT copy (`analysis/phone-partitions/plat/ACPI/DSDT.AML`) differs only in 56 bytes of SoC-ID placeholders (`SOID`, `SIDS`, `SIDV`, `SVM*`). **W10M ran with the same PEP configuration.**

`DEVICE "\_SB.VFE0"` (`DSDT-table.ASL` lines 22363–23860) has **3 components** and no device-type element:

| Component | F0 / F1 | Set 0 (clock) | Set 1 (BUSARB `ICBID_MASTER_VFE` → `ICBID_SLAVE_EBI1`, ib = ab) |
|---|---|---|---|
| 0 (VFE0) | `VDD_CAMSS_VFE`, `VDD_FD` pulse, vfe0/axi/ahb clocks | 8 states, 600 → 80 MHz (state 1 = 533 MHz) | 14 states, 4.0e9 → 0. **State 10 = 900,000,000** |
| 1 (VFE1) | same with vfe1 | 8 states | 14 states |
| 2 (CPP) | `VDD_CAMSS_CPP`, cpp clocks | 3 states, 620/600/465 MHz | 9 states, 3.4e9 → 0 |

So the state the ISP asked for exists in firmware. The config itself is not the problem.

## 5. PEP: `qcpep8994.sys` (WOA ARM64) `[V]`

- **Binary:** phone's DriverStore `qcpep8994.inf_arm64_602a86710a9ab897`, SHA-256 `7C39E699…F620B2DC`, identical to WOA.Deployer `PLATFORM.SOC_QC899X.8994_MINIMAL` (DriverVer 08/17/2021, 1.0.1067.0).
- **Workspace copy:** `analysis/pep/qcpep8994.woa.arm64.sys`. Decompiled in a scratch Ghidra project (the shared project is unchanged) to `reports/ghidra/targeted/qcpep8994.woa.arm64.sys/all-decompiled.txt` (3122 functions).

Findings:

1. **The GUID is handled.** `FUN_140053db8` maps the control GUID (at `0x14010d2d8`) to code 5. The name table at `0x140125e00` gives code 5 = `POWER_CHANGE_P_STATE_V2`.
2. **Dispatch.** `PoFxRegisterPluginEx` registers the device-notification callback `FUN_14004f570`. Its handler table at `0x140125930` routes notification 0xE to `FUN_140056978`, the power-control dispatcher, which always returns TRUE (handled). For code 5 it runs:
   - `FUN_140055d00` (validation: version 2, component below the device's count, buffer ≥ 0x18);
   - then `FUN_1400588c8` → `FUN_140057208` (apply).
3. **This PEP never writes 0xC00000BB.**
   - `FUN_140057208` writes the request Status (`PEP_POWER_CONTROL_REQUEST` +0x38) as 0 or 0xC0000001.
   - Validation failures write 0xC000000D or 0xC000009A.
4. **Device acceptance** (`FUN_140050118`, notification 3, register device):
   - It looks the device ID up in the ACPI-built device list (`FUN_14006f5b8`).
   - It then requires `cfg+0x40 == Register->ComponentCount`, unless the device type `cfg+0x80` is neither 0 nor 2.
   - Otherwise the device is **not accepted** (`DeviceAccepted` = 0, `cfg+0x4C` = 4).
   - With matching counts, a per-component check follows (`Register->Components[i]+0x1C` against a PEP-side value).
5. **What the fields mean.**
   - `cfg+0x40` is incremented once per component by `FUN_140198700`. It builds the same component list (head +0x30, link +0x168) that the acceptance loop walks. Each component is named `<device>.C<n>`.
   - `cfg+0x80` is the device type from the ACPI `DEVICE` package (`FUN_1401983d8` ← `FUN_14018dcc0`).
   - Only one `DEVICE` package in the DSDT has an explicit type (0x81). VFE0 has none, so its type is 0.

## 6. Vendor documentation `[D]`

For `PoFxPowerControl` (learn.microsoft.com, wdm), the STATUS_NOT_SUPPORTED entry reads: "The power engine plug-in (PEP) does not acknowledge support for this device."

## 7. Conclusion

- **`[V]`:**
  - The ARM64 ISP registers its PoFx device with 4 components.
  - The phone's firmware lists 3 for `\_SB.VFE0`.
  - The ARM64 PEP rejects a type-0 device whose component count differs.
  - The PEP's own power-control handler cannot return 0xC00000BB.
- **`[H]`, strong:**
  - The PEP did not accept VFE0 at registration, so PoFx answers every ISP power control with STATUS_NOT_SUPPORTED.
  - The VFE clock vote failed the same way, but unnoticed, because its status is discarded.
  - The PEP also performs none of VFE0's F-state work. The VFE domain is on only because it was left on at boot (`VfeDomainBoot`).
- **Why W10M worked:** its ISP registered 3 components, matching the same DSDT.
- **Not shown yet:** a direct observation of the rejection on the phone. The ISP's `[POWER]` lines are DbgPrint-only.

## 8. Fix options (none applied; each needs explicit approval)

| Option | What | Risk / unknowns |
|---|---|---|
| A. ACPI: add component 3 to VFE0 | Bump `DEVICE "\_SB.VFE0"` from Package(5) to Package(6), with a 4th `COMPONENT` that has two F-states. Delivered by a registry ACPI table override (needs test signing; reversible offline) or a UEFI rebuild. | The content of component 3 is unknown (no firmware evidence). A resource-less component is the minimal guess and must be labelled as such. The per-component acceptance check still has to be decoded. A bad DSDT can stop the phone booting, so plan an offline recovery (SYSTEM hive) first. Whether acpi.sys on this ARM64 build honours registry overrides is unverified. |
| B. Patch the ARM64 ISP to 3 components | Change ComponentCount 4 → 3 and remove the component-3 activate/idle calls. Re-sign with the workspace test certificate. | Modifies a vendor binary (not ours to distribute). An out-of-range component index makes PoFx bug-check, so every component-3 use must go. Replacing a system driver needs approval. |
| C. Find a matching ARM64 ISP or ACPI pair | Look for any build that registers 3 components, or a DSDT with a 4-component VFE0. | No other ARM64 ISP in the reference folders; `Windows11Mobile-Drivers` has none. |

Recommended next step (RE only, no device change):
- Decode the PEP's per-component acceptance check and its F-state parsing rules, so a component-3 definition can be fully specified from evidence.
- Check whether acpi.sys honours registry table overrides on this build.
- Optionally, verify the rejection on the phone with a read-only kernel/PEP trace while the ISP device restarts (that restart needs approval).

## 9. Evidence files

- `testing/logs/camtrace-2026-11-30/decoded-live23.txt`, `avs-probe-dump-v0423.log`
- `reverse-engineering/reports/ghidra/targeted/qccamisp8994.arm64.sys/bandwidth/all-decompiled.txt`
- `reverse-engineering/reports/ghidra/targeted/qccamisp8994.arm.sys/bandwidth/all-decompiled.txt`
- `reverse-engineering/reports/ghidra/targeted/qcpep8994.woa.arm64.sys/all-decompiled.txt`
- `reverse-engineering/analysis/pep/qcpep8994.woa.arm64.sys`, `qcpep8994.w10m.arm.sys` (copies of read-only references)
- `reverse-engineering/analysis/acpi/DSDT-live-2026-12-01.aml`
