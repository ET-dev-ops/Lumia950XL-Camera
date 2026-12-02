# Original Camera Stack vs Downloaded WOA Implementation

## Executive finding

The downloaded WOA camera package is a **mixed implementation**, not a complete ARM64 port. It contains substantial ARM64 AVStream, ISP, platform, JPEG, flash, and thermal binaries, but its ARM64 camera core and all three ARM64 sensor drivers are the same 7,936-byte `LumiaNull` placeholder. The ARM64 camera-authentication INF also labels its device `(Null)`.

This is the strongest static explanation for missing camera functionality: the real ARM64 AVStream front end expects to detect/register sensors and obtain camera-core/KMD interfaces, while the package supplies null core/sensor devices. A runtime trace is still required to identify the first failing call on the physical Lumia.

## Side-by-side architecture

| Layer | Original Windows Phone / MainOS | Downloaded WOA ARM64 | Independent-development implication |
|---|---|---|---|
| Windows camera pipeline | AVStream/KS front end, Media Foundation-facing camera categories/profiles | Same general model; `qccamavs8994.sys` imports current-style KS profile APIs | Use WDM AVStream for the public Windows camera interface; UMDF alone cannot supply the capture front end |
| AVStream device | Full ARM32 `qccamavs8994.sys` | Full ARM64 implementation, dynamic back/front filter factories | Potentially reusable as a reference/compatibility target, not as independently developed source |
| Core/device manager | Full 2.52 MB ARM32 KMDF core | Null placeholder | Replacement core or a different integration architecture is required |
| Rear/front/tertiary sensors | Full ~400 KB ARM32 KMDF SMIA/SMIApp drivers | Three identical null placeholders | Real ARM64 sensor support is absent; direct hardware access cannot be inferred from the null files |
| ISP/VFE/ISPIF | ARM32 KMDF implementation | Substantial ARM64 implementation | Could supply ISP services if its private interfaces and OS compatibility are satisfied |
| Platform/CCI/PoFx | ARM32 KMDF implementation | Substantial ARM64 implementation | Could supply power/CCI/GPIO services if verified; sensor/core must use the correct private contracts |
| Flash | ARM32 white-LED/PMIC/DFC implementation | ARM64 binaries present | Flash is downstream of sensor/ISP operation; identical rear/tertiary ARM64 hash needs further review |
| JPEG/WIC | Kernel JPEG driver plus WIC/CRT DLLs | ARM64 and ARM32 DLLs installed by INF | Preserve registration and dependencies if this path is reused |
| Thermal/ESP | ARM32 KMDF drivers | ARM64 drivers present | Thermal callbacks are integrated into AVStream; not optional for sustained safe operation |
| Authentication | ARM32 UMDF with Icaros/MFPlat/CRT dependencies | ARM64 `(Null)` UMDF component | Determine whether basic capture requires authentication before replacing it |
| Calibration/NVM/OIS | DCC/DFC files, sensor NVM, OIS loading logic | Most DCC/DFC payloads are preserved byte-for-byte | Data presence does not compensate for missing sensor/core code; per-module selection remains necessary |

## What WOA implements

Verified statically:

- INFs for ARM32 and ARM64, hardware IDs, services, catalogs, camera categories, back/front reference GUIDs, and camera profiles.
- A real ARM64 AVStream driver importing 34 KS functions, including dynamic filter creation, stream-pointer processing, pin/filter management, and camera-profile publication.
- ARM64 ISP and platform drivers with substantial VFE/ISPIF, buffer, PoFx, GPIO, ACPI, CCI, and gyro code.
- ARM64 JPEG, flash, ESP, and thermal artifacts.
- Twenty-two calibration files byte-identical to original MainOS copies.

## What is missing or unsupported

1. **Real ARM64 camera core:** replaced by `LumiaNull`.
2. **Real ARM64 rear, front, and tertiary sensor drivers:** all replaced by the same `LumiaNull` image.
3. **Complete private interface contract:** several exact IOCTL values are now verified, including the shared AVS/platform/ISP `0x002326AB`, but function-table layouts, device-interface GUIDs, API-version negotiation, and most callback semantics remain unresolved. See `reverse-engineering/reports/CAMERA_ENTRY_AND_IOCTL_ANALYSIS.md`.
4. **Complete physical programming model:** the UEFI DSDT now supplies camera memory regions, interrupts, GPIO resources, and `_DEP` relationships, but live readback, semantic GPIO roles, I2C addresses, regulators, clocks, delays, and register-level sequences remain unverified. See `reverse-engineering/reports/CAMERA_ACPI_RESOURCE_MAP.md`.
5. **Verified Windows 11 compatibility:** the presence of ARM64 imports and catalogs does not prove that every legacy camera/graphics dependency is present or that the driver loads.
6. **Proven runtime path:** no physical-device logs are available in this session.

## Reuse options

### Option A — Compatibility stack (preferred investigation path)

Develop independent ARM64 replacements for the null core and sensor layers while evaluating the existing real ARM64 AVS/ISP/platform binaries as compatibility references or temporary test components. This could preserve the existing AVStream/Media Foundation integration.

Requirements:

- Recover device-interface GUIDs and API version checks.
- Recover function-table/IOCTL contracts from both callers and providers.
- Implement real sensor detection and DCC selection.
- Verify all Windows 11 dependencies and signing constraints.
- Do not copy/rename the null drivers or claim them as new development.

### Option B — Fully independent stack

Implement new AVStream, core, sensor, platform, and ISP drivers. This avoids private compatibility constraints but requires direct MSM8994 ISP/CCI/SMMU/power programming and a new frame pipeline. It is substantially larger and currently blocked by missing verified hardware contracts.

### Option C — Current Stage 1 foundation

The current independent driver is WDM AVStream with safe lifecycle/resource discovery and no capture filter. It establishes a build/test base without touching hardware or pretending to be a camera. It is not a substitute for Option A or B.

## Additional binary comparison findings

- **Verified:** the ARM64 AVS image contains substantial core/VFE/algorithm code. Among unique extracted strings of at least eight characters, it shares 4,650 with the ARM32 core, versus 462 shared between ARM32 AVS and ARM32 core. This is evidence of substantial integration, not proof of complete core equivalence.
- **Verified:** ARM64 AVS contains the device manager and `CameraDeviceOpen` request to `0x002326AB`, but does not contain the observed ARM32 SMIApp sensor-entry, I2C-wrapper, NVM, or OIS-loading markers. String absence alone is not a completeness proof; combined with the three null sensor binaries, no usable ARM64 sensor provider is supplied.
- **Verified:** the ARM64 Qualcomm AVS/ISP/platform/JPEG/flash images carry 2015 build timestamps, while the MainOS ARM32 camera images carry 2016 timestamps. The INF date of 2021 is packaging metadata, not the PE build timestamp. Cross-architecture private ABI equivalence cannot be assumed.
- **Verified:** ARM64 rear and tertiary flash files are byte-identical and even reference `qccamflash8994.pdb`. Whether this is intentional reuse or a packaging defect is unresolved.
- **Verified:** the downloaded WOA changelog explicitly lists `Cameras are not available` and `Windows Hello Iris Scanner is not available`. This is project-reported status, not a runtime test performed here.

## Technical obstacles

- Kernel-mode ARM32 binaries cannot be loaded as ARM64 drivers.
- Null ARM64 core/sensor files contain no recoverable original sensor implementation.
- Qualcomm camera interfaces are proprietary and mostly dynamically bound through KMDF/device interfaces.
- Sensor configuration is data-driven and module-specific; guessing register sequences could damage hardware or hang the kernel.
- The original stack depends on PoFx, SMMU/VFE, graphics allocation, thermal, NVM, and possibly authentication components outside a single camera SYS.
- Test-signed drivers require an explicitly configured, recoverable physical test environment.

## Next evidence required

1. Reconcile the verified `0x002326AB` caller and providers; recover the output structure, interface GUIDs, version checks, and callback semantics.
2. Analyze original ARM32 core/sensor providers and ARM64 platform/ISP consumers together, preserving architecture-specific structure widths and calling conventions.
3. Recover DCC headers and per-module selection logic before implementing sensor transactions.
4. Capture the live ACPI `_CRS` objects and compare them with the decoded UEFI resources; collect existing driver-load/error logs without replacing system drivers.
5. Implement a minimal core/sensor compatibility milestone only after the corresponding contract is evidenced.
