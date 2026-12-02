# VFE0 PEP component-3 DSDT override

## Why

The WOA ARM64 `qccamisp8994.sys` registers 4 PoFx components. The firmware PEP entry for `\_SB.VFE0` lists 3. The PEP (`qcpep8994.sys`) refuses the device, so every ISP clock/bandwidth vote returns STATUS_NOT_SUPPORTED and VFE start fails.

This override adds an empty component 3 with FSTATE 0/1 to that entry. Evidence:
- `reverse-engineering/reports/VFE_BANDWIDTH_VOTE_PEP.md`
- `reverse-engineering/reports/VFE_PEP_FIX_SPEC.md`

## Build (PC)

```powershell
python -I drivers\camera\tools\gen_acpi_override.py
```

The build:
- asserts the source DSDT hash and every patched offset and old value;
- writes `drivers/camera/build/acpi-override/` (patched AML, `.reg`, `manifest.json`, and these scripts);
- re-parses its own `.reg`, and replays acpi.sys's record handling to prove the registry data rebuilds the patched table.

The patched table is a firmware derivative. Keep it under `build/` and do not redistribute it.

## Phone (elevated Windows PowerShell)

Copy the `build/acpi-override` folder to `C:\Data\Lumia950XLSensor-Stage2\acpi-override`.

| Script | Effect |
|---|---|
| `Check-AcpiOverride.ps1` | Read-only. Shows TESTSIGNING, which DSDT is live (original or patched), and whether the override key is present and matches the build. |
| `Install-AcpiOverride.ps1` | Preflight checks: admin, TESTSIGNING, live DSDT = build source, no existing override. Then `reg import`, then a byte-for-byte read-back check. **No reboot.** |
| `Uninstall-AcpiOverride.ps1` | Removes only `…\ACPI\Parameters\DSDT\QCOMM_\MSM8994_\00000003`, plus empty parent keys. **No reboot.** |

acpi.sys (10.0.22000) reads the override only when `SystemStartOptions` contains `TESTSIGNING`. It reads it at boot.

## Recovery if the phone does not boot

1. Put the phone in mass-storage mode and note the drive letter of its main OS volume (`X:` below). Then, in an elevated prompt on the PC:

```powershell
reg load HKLM\LUMIA_SYS X:\Windows\System32\config\SYSTEM
```

```powershell
reg query HKLM\LUMIA_SYS\Select /v Current
```

2. Use the ControlSet number reported (normally 001):

```powershell
reg delete HKLM\LUMIA_SYS\ControlSet001\Services\ACPI\Parameters\DSDT /f
```

```powershell
reg unload HKLM\LUMIA_SYS
```

Alternative: turn test signing off in the phone's BCD. acpi.sys then ignores the override, but test-signed camera drivers will not load either.

## What to expect after a reboot with the override

- `Check-AcpiOverride.ps1` reports the PATCHED live DSDT.
- In a camera trace, the ISP's `VFE_BW transitioning to state a` is no longer followed by `Failed to request bandwidth`.
- **Risk to watch:** component 0's F0 sequence turns `VDD_FD` on and then off. If that collapses the FD domain our driver powered, the earlier MMU6 SMMU fault can return. The probe dump's per-call `fd_gdsc` column shows the FD state.
