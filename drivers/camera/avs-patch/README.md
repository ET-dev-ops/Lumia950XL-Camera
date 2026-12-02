# Patched WOA AVS driver (qccamavs8994.sys): CPP temporal denoise off

## Why

On this phone the CPP reports temporal-denoise (TNR) support: cmd 0x13D reply byte 0 = 1, CPP version 0x50000000. AVS then turns TNR on. Every CPP `PROCESS_FRAME` fails its "Next State Buffer" check, and no frame leaves the CPP. W10M never ran TNR on this phone.

The patch changes one instruction in `FUN_1400a4928`, at VA `0x1400a4988`, file offset `0xA3D88`:

- `68 02 00 39` (`strb w8,[x19]`) becomes `7f 02 00 39` (`strb wzr,[x19]`).
- The PE checksum is updated too.

After the patch, a successful capability query always reports "no HW TNR" to:

- ConfigureTemporalDenoise (`FUN_1400a3920`);
- IsTemporalDenoiseByPassed (`FUN_1400a4998`).

CPP wavelet denoise reads the same reply through its own function (`FUN_14009c700`), so it keeps working.

The INF has three changes:

- One added line, `Reboot`, in `[QCCamAvs.NTarm64]`. With it, the device switch waits for the next boot instead of restarting the AVS stack live.
- **Camera profile subkey names without padding** (since 1.0.0.2):
  - The Qualcomm INF writes keys such as `"KSCAMERAPROFILE_HighQualityPhoto      , 0\PINNAME_IMAGE"`. This affects 14 keys and 127 lines.
  - Windows' INF profile parser opens the exact names listed in `OEMCameraProfiles` (`KSCAMERAPROFILE_HighQualityPhoto,0`). The open fails, so no sensor group or frame-source group is built.
  - The INF's own reference comment uses the format without spaces.
  - The build checks that every `OEMCameraProfiles` entry then has subkeys of exactly that name.
  - Evidence: `reverse-engineering/reports/FRAME_DELIVERY_AND_CAMERA_APP.md` §3.
- DriverVer is bumped to `12/02/2026, 1.0.0.2`. The first package, 1.0.0.1, had only the Reboot line.

Evidence for the binary patch: `reverse-engineering/reports/CPP_TNR_FIX_OPTIONS.md` (option B) and `CPP_TEMPORAL_BF_AEC_SENSORINFO.md`.

The WOA ARM64 source binary's header checksum is stale: it says 0x00245D91, but the file sums to 0x0023699F (`MapFileAndCheckSum` agrees). The phone loads it anyway. The patched file carries a correct checksum.

**This is a modified Qualcomm binary. Use it only for testing on this phone, and never redistribute it.**

## Build (PC)

```powershell
.\drivers\camera\build-avs-patch.ps1
```

- The script reads the test PFX password from `drivers/camera/build/signing/pfx-password.txt`.
- It writes `drivers/camera/build/avs-patch/package/`, containing:
  - the INF;
  - `arm64/qccamavs8994.sys` (patched and signed);
  - a new catalog `qccamavs8994.arm64.cat`;
  - the test certificate;
  - these scripts;
  - `manifest.json`.
- Last, it runs `tests/verify_avs_patch.py`.

## Phone (elevated Windows PowerShell)

Copy the package folder to `C:\Data\Lumia950XLSensor-Stage2\avs-patch`. When updating, copy over the existing folder, so the `rollback.json` from the first install stays.

Installing the INF writes the exact-name profile keys under the camera interface's `Device Parameters`. The padded keys from earlier installs stay; Windows ignores them, because it opens only the listed names.

| Script | Effect |
|---|---|
| `Check-AvsPatch.ps1` | Read-only. Shows:<br>• which AVS binary the `QCCamAvs` service loads (ORIGINAL or PATCHED, by SHA-256);<br>• the status of the AVS device (the `QCCamAvs` device with hardware ID `VIDEO\QCOM_AVStream_8994`; on this phone its instance is `DISPLAY\QCOM_AVSTREAM_8994\3&24FD9F5C&0&UID32768`);<br>• `EnableCppByPass` under both Qualcomm camera keys. |
| `Install-AvsPatch.ps1` | Checks that the original WOA build, or an earlier patched package, is loaded and that the test certificate is trusted. On the first install it writes `rollback.json`. Over an earlier patched package (e.g. 1.0.0.1) it keeps the existing `rollback.json`, which must still point to the original WOA INF. It then runs `pnputil /add-driver` and `devcon updateni` for `VIDEO\QCOM_AVStream_8994`. **No reboot.** It warns if `EnableCppByPass` is still set, but does not change it. |
| `Rollback-AvsPatch.ps1` | Runs `devcon updateni` back to the original DriverStore INF recorded in `rollback.json`. The original INF has no Reboot directive, so devcon may restart the camera device right away. Reboot afterwards. |

`EnableCppByPass` = 1 bypasses the whole CPP, and then the patch has no visible effect. To test the CPP path, remove it first:

```powershell
reg delete HKLM\Software\Qualcomm\Camera /v EnableCppByPass /f
```

## Recovery if the phone does not boot

This is unlikely: the patch changes one store, on a path that only decides whether TNR is used. If it happens:

1. Put the phone in mass-storage mode and open an elevated prompt on the PC.
2. Note the phone's OS volume letter (`X:` below).
3. Load the phone's SYSTEM hive:

```powershell
reg load HKLM\LUMIA_SYS X:\Windows\System32\config\SYSTEM
```

4. Point the service back at the original binary. The folder name is the one seen on this phone (crash dump of 2026-12-02); `rollback.json` records the exact path.

```powershell
reg add HKLM\LUMIA_SYS\ControlSet001\Services\QCCamAvs /v ImagePath /t REG_EXPAND_SZ /d "\SystemRoot\System32\DriverStore\FileRepository\qccamavs.wp638994.inf_arm64_139fe99a0c75b2ae\arm64\qccamavs8994.sys" /f
```

Or disable the AVS service instead:

```powershell
reg add HKLM\LUMIA_SYS\ControlSet001\Services\QCCamAvs /v Start /t REG_DWORD /d 4 /f
```

5. Unload the hive:

```powershell
reg unload HKLM\LUMIA_SYS
```

Check `HKLM\LUMIA_SYS\Select\Current` first if the ControlSet is not 001.
