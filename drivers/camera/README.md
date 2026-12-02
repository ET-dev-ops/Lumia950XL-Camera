# Independent Lumia 950 XL Camera Driver

## Current status

**Stage 1 foundation only.** The current `Lumia950XLCamera.sys` is an independently written WDM AVStream minidriver that implements driver/device lifecycle callbacks, power-state tracking, and read-only PnP resource discovery. It deliberately registers **no capture filter**, maps **no registers**, issues **no sensor/ISP commands**, and supplies **no firmware**. It is not a functional camera driver.

Microsoft's universal camera model specifies a WDM AVStream minidriver. UMDF is not the capture-front-end architecture, and KMDF alone would not provide the Kernel Streaming filter/pin pipeline required by Windows Camera Frame Server and Media Foundation. Later stages may add a hardware-control component if the verified original stack requires one.

## Source layout

- `include/lumia_camera.h` — shared declarations and device context.
- `source/driver.c` — `DriverEntry`, AVStream initialization, device descriptor.
- `source/device.c` — Add/Start/Stop/Remove, surprise removal, power callbacks, resource logging.
- `source/Lumia950XLCamera.rc` — version resource.
- `Lumia950XLCamera.vcxproj` — ARM64 WDM build using MSVC v143 and explicit WDK 10.0.26100 props/targets.
- `inf/Lumia950XLCamera.inf` — **root-enumerated Stage 1 load-test INF**, not a physical-camera binding.
- `build-driver.ps1` — reproducible build, AA64 verification, API validation, INF stamping, CAT generation, optional test signing.
- `create-test-certificate.py` — workspace-local test certificate generation using the already installed Python `cryptography` package.

The explicit WDK imports are intentional: the kit is installed, but the optional Visual Studio `WindowsKernelModeDriver10.0` toolset integration is absent. Compiler and linker warnings remain errors. ARM64 universal-driver API validation uses the installed `universalDDIs/arm64` XML files.

## Build

From the workspace root:

```powershell
.\drivers\camera\build-driver.ps1 -Configuration Debug
```

For a Release build:

```powershell
.\drivers\camera\build-driver.ps1 -Configuration Release
```

To rebuild the workspace-local test certificate (overwrites the previous test identity) and create a test-signed package:

```powershell
python .\drivers\camera\create-test-certificate.py
$signing = Resolve-Path .\drivers\camera\build\signing
$pfx = Join-Path $signing 'Lumia950XLCamera-Test.pfx'
$password = (Get-Content (Join-Path $signing 'pfx-password.txt') -Raw).Trim()
.\drivers\camera\build-driver.ps1 -Configuration Debug -TestSign -PfxPath $pfx -PfxPassword $password
```

Never distribute the PFX or password file. Only the public `.cer` belongs in the test package. A self-signed test certificate is not production signing, attestation signing, or evidence that a kernel driver is safe.

## Verified build result

On 2026-11-29, both Debug and Release builds completed successfully with:

- PE machine `AA64` (ARM64), PE32+, Native subsystem.
- Entry point `GsDriverEntry`.
- Imports limited to `KsInitializeDriver`, pool allocation/free, `DbgPrintEx`, and `KeGetCurrentIrql`.
- ARM64 Windows Driver API validation passed.
- `stampinf` and `Inf2Cat /os:10_GE_ARM64` passed with zero errors and zero warnings.
- SYS and CAT were test-signed; embedded signatures were present and intact. The test root is intentionally not trusted on the build host.

Packages: `packages/Lumia950XLCamera-Stage1-Debug-ARM64` and `packages/Lumia950XLCamera-Stage1-Release-ARM64`.

## Reverse-engineering references

The current evidence package includes an independent 28-program Ghidra project, REA import/export Evidence, exact observed private IOCTL constants, and decoded UEFI ACPI camera resources. Start with `camera/CAMERA_DRIVER_REVERSE_ENGINEERING.md` and `reverse-engineering/reports/README.md`. These findings do not change Stage 1's non-capture status.

## Next implementation gates

1. Verify the physical camera's ACPI IDs and original/WOA installation relationships.
2. Establish the exact sensor, ISP, flash/OIS, power/clock, and firmware dependencies from binary evidence.
3. Add only verified resource mapping and bus transactions, with timeout/error handling.
4. Add an AVStream capture filter and pin descriptors only when real formats and frame delivery can be implemented.
5. Test lifecycle first, then sensor communication, ISP initialization, streaming, and image capture on the physical device.

No hardware functionality is claimed.
