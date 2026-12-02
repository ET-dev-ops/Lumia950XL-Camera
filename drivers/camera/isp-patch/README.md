# Patched WOA ISP driver (qccamisp8994.sys): debug register dump disabled

## Why

The WOA ARM64 ISP's debug register dump (`FUN_140031178`) truncates the VFE register pointer to 32 bits and faults. `DAL_vfe_start` calls it on every PIX-path start, right after the bandwidth vote. AVS catches the fault, the ISP's global command mutex leaks, and the system bugchecks with 0x1 APC_INDEX_MISMATCH.

The patch makes that function return immediately: one instruction at file offset 0x30578, plus the PE checksum. Evidence: `reverse-engineering/reports/ISP_MUTEX_LEAK_APC_MISMATCH.md`.

**This is a modified Qualcomm binary. Use it only for testing on this phone, and never redistribute it.**

## Build (PC)

```powershell
.\drivers\camera\build-isp-patch.ps1
```

- The script reads the test PFX password from `drivers/camera/build/signing/pfx-password.txt`.
- It writes `drivers/camera/build/isp-patch/package/`: the INF (DriverVer bumped to 1.0.1067.1), `arm64/qccamisp8994.sys` (patched and signed), a new catalog, the test certificate, these scripts, and `manifest.json`.

## Phone (elevated Windows PowerShell)

Copy the package folder to `C:\Data\Lumia950XLSensor-Stage2\isp-patch`.

| Script | Effect |
|---|---|
| `Check-IspPatch.ps1` | Read-only. Shows which ISP binary the `qcISP` service loads (ORIGINAL or PATCHED, by SHA-256) and the device status. |
| `Install-IspPatch.ps1` | Checks that the original WOA build is loaded and the test certificate is trusted. Writes `rollback.json`, then runs `pnputil /add-driver` and `devcon updateni` for `ACPI\QCOM2432`. **No reboot.** |
| `Rollback-IspPatch.ps1` | `devcon updateni` back to the original DriverStore INF recorded in `rollback.json`. **No reboot.** |

## Recovery if the phone does not boot

The patch changes one instruction in a logging routine, so this is unlikely. If it happens, put the phone in mass-storage mode, open an elevated prompt on the PC, and note the phone's OS volume letter (`X:` below).

```powershell
reg load HKLM\LUMIA_SYS X:\Windows\System32\config\SYSTEM
```

Point the service back at the original binary:

```powershell
reg add HKLM\LUMIA_SYS\ControlSet001\Services\qcISP /v ImagePath /t REG_EXPAND_SZ /d "System32\DriverStore\FileRepository\qccamisp8994.inf_arm64_37ba7c91d172fad8\arm64\qccamisp8994.sys" /f
```

Or disable the ISP instead:

```powershell
reg add HKLM\LUMIA_SYS\ControlSet001\Services\qcISP /v Start /t REG_DWORD /d 4 /f
```

```powershell
reg unload HKLM\LUMIA_SYS
```

Check `HKLM\LUMIA_SYS\Select\Current` first if the ControlSet is not 001.
