# Stage 1 Camera Foundation — Controlled Device-Load Test

## Scope and approval

This package is **not a working camera driver** and does not bind to the physical camera. It uses the synthetic root-enumerated ID `Root\Lumia950XLCamera` to test ARM64 driver loading and AVStream lifecycle callbacks without touching camera hardware. No installation or deployment has been performed. Obtain the device owner's explicit approval before running any installation, certificate, boot-configuration, or debugging command.

Package:

```text
drivers/camera/packages/Lumia950XLCamera-Stage1-Debug-ARM64
```

Expected package files: `Lumia950XLCamera.sys`, `.pdb`, `.inf`, `.cat`, `Lumia950XLCamera-Test.cer`, and `manifest.json`. Verify the hashes in `manifest.json` after copying the package to the device.

## Prerequisites

1. Lumia 950 XL already boots a recoverable Windows 11 ARM64 installation.
2. A known-good recovery path and access to existing WOA deployment/recovery tools.
3. Administrator access on the device.
4. ARM64 versions of required utilities. The WDK contains `Tools\10.0.26100.0\arm64\devcon.exe`; verify its availability and licensing before copying it. Do not substitute an x64-only utility.
5. Kernel-debugging or live debug-log capture prepared before loading the driver where possible.
6. No pending firmware, bootloader, partition, or system-driver replacement operations.

## Signing requirements and risk

The SYS and CAT are signed with a workspace-local, self-signed code-signing test certificate. Windows will not trust this identity by default. A normal production/Secure Boot configuration may reject it even after the certificate is installed.

If the target configuration requires test-signing mode, enabling it weakens driver-signature protections and generally requires a reboot. It may be blocked by Secure Boot or the Lumia boot configuration. **Do not permanently disable signature enforcement, disable Secure Boot, flash the bootloader, or change boot configuration without separate explicit approval.** Prefer a disposable test installation over the daily-boot environment.

The public certificate may need to be added to both the local-machine `TrustedPublisher` and `Root` stores for this controlled test. This trusts the test identity until removed. Record its SHA1 thumbprint before installation:

```text
2D1DABBC8F0E77B2E9B6A144D6AE638D1B4F7AAB
```

Example commands, only after approval and only if supported on the target:

```bat
certutil.exe -addstore -f TrustedPublisher Lumia950XLCamera-Test.cer
certutil.exe -addstore -f Root Lumia950XLCamera-Test.cer
```

If test-signing mode is explicitly approved and compatible with the device:

```bat
bcdedit.exe /set testsigning on
```

Reboot only through the normal Windows interface. Record the prior state first. Recovery is `bcdedit.exe /set testsigning off` followed by a normal reboot; do not use this as a substitute for removing the test driver and certificate.

## Mass-storage deployment used for this test

The phone's Windows volume was identified as `\\?\Volume{e0e8808b-2956-4666-9714-26dc43eb10a1}` on the USB `MSFT Phone MMC Stor` disk. The Release package, ARM64 DevCon, and on-device script were copied to:

```text
Data\Lumia950XLCamera-Stage1
```

All 11 copied files were verified against `deployment-manifest.json`. Offline DISM staging is handled by `testing/device/Deploy-Stage1-Offline.ps1`; its log is `testing/logs/stage1-offline-deployment.log`. The script does not change BCD or signature settings.

After offline staging, boot Windows 11 ARM64 and run `Finish-Stage1-Install.cmd` from that Data directory in an elevated command prompt. Mass-storage mode itself cannot load or test the driver.

## Installation (manual online steps)

1. Copy the package to a writable test directory on the Lumia.
2. Verify package hashes and confirm the INF still contains only `Root\Lumia950XLCamera`.
3. Stage the package:

   ```bat
   pnputil.exe /add-driver Lumia950XLCamera.inf
   ```

   Record the published `oemNN.inf` name returned by PnPUtil.
4. Create the root-enumerated test device using an ARM64 DevCon:

   ```bat
   devcon.exe /r install Lumia950XLCamera.inf Root\Lumia950XLCamera
   ```

   If DevCon requests a reboot, postpone it until logs and the recovery path are ready. Device Manager's **Add legacy hardware → Install manually → Have Disk** is an alternative on full Windows ARM64, but may not exist in the Mobile shell.
5. Do not bind this INF to any ACPI camera device. Do not replace an existing camera driver.

## Verification

Expected Stage 1 result:

- PnPUtil accepts the ARM64 package.
- Device Manager shows **Lumia 950 XL Camera Foundation (Stage 1, no capture)** without a start error.
- The service/driver loads and AVStream calls AddDevice and StartDevice.
- Debug output contains `DriverEntry`, `AddDevice`, and `StartDevice complete`; the root device normally has no memory, interrupt, or connection resources.
- No camera appears in the Camera app and no image capture is possible. This is intentional.

Useful commands:

```bat
pnputil.exe /enum-drivers
pnputil.exe /enum-devices /deviceid Root\Lumia950XLCamera
devcon.exe status Root\Lumia950XLCamera
```

Record actual output in `testing/results`; do not infer success from installation alone.

## WinDbg

Use the existing WinDbg 1.2611.4001 or classic 10.0.26100.6584 installation on the host. Network kernel-debug setup changes the device's boot configuration and requires separate approval. Once an approved debug session is active, copy the matching PDB and use commands such as:

```text
lm m Lumia950XLCamera
!drvobj Lumia950XLCamera
bp Lumia950XLCamera!LumiaCameraAddDevice
bp Lumia950XLCamera!LumiaCameraStartDevice
bp Lumia950XLCamera!LumiaCameraRemoveDevice
```

The driver uses `DbgPrintEx(DPFLTR_IHVDRIVER_ID, ...)`. Preserve the exact SYS/PDB pair and all debug output. A successful breakpoint or log message proves only the corresponding code path executed.

## Recovery / removal

If the device becomes unstable, use the established WOA recovery/safe-boot path; do not flash or repartition it. In a working test installation:

1. Remove only the synthetic root device:

   ```bat
   devcon.exe /r remove Root\Lumia950XLCamera
   ```

2. Uninstall/delete only the staged package, replacing `oemNN.inf` with the recorded name:

   ```bat
   pnputil.exe /delete-driver oemNN.inf /uninstall
   ```

3. Remove only the test certificate with the recorded thumbprint:

   ```bat
   certutil.exe -delstore TrustedPublisher 2D1DABBC8F0E77B2E9B6A144D6AE638D1B4F7AAB
   certutil.exe -delstore Root 2D1DABBC8F0E77B2E9B6A144D6AE638D1B4F7AAB
   ```

4. If test-signing was enabled solely for this test and was previously off, restore it only after driver removal:

   ```bat
   bcdedit.exe /set testsigning off
   ```

5. Reboot normally if requested and verify that no `Root\Lumia950XLCamera` device or `Lumia950XLCamera` service remains.

## Known limitations

- No physical-camera hardware ID or ACPI binding.
- No sensor detection, I2C/SPI transaction, GPIO, clock, regulator, or power sequence.
- No ISP configuration or firmware loading.
- No AVStream capture filter, pin, format negotiation, streaming, frame delivery, or image capture.
- No physical-device test has been performed.
