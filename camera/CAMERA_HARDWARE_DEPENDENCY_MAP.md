# Lumia 950 XL Camera Hardware Dependency Map

This map is derived from PE imports, INF text, strings, and Ghidra xrefs. Arrows show software dependencies or data flow inferred from those observations; they are not runtime proof.

```text
Windows Camera / Media Foundation / Camera Frame Server
                         |
                    AVStream / KS
                         |
          VIDEO\QCOM_AVStream_8994
             qccamavs8994.sys (real ARM64)
             |              |              |
       Back/front       Camera profiles   Thermal callback
       filter factories / device classes   |
             |                             +--> icaros_cam_esp_thermal.sys
             |                                  ACPI\MSHW1011
             |
             +--> Camera device manager / KMD interfaces
             |         |
             |         +--> qccamcore8994.sys at ROOT\CORE
             |              Original: full ARM32; WOA ARM64: NULL
             |
             +--> ISP registration / VFE notifications / frame buffers
             |         |
             |         +--> qccamisp8994.sys at ACPI\QCOM2432
             |              |-- VFE0/VFE1 and ISPIF session/resource management
             |              |-- PoFx clocks/power and contiguous/MDL buffers
             |              +--> SMMU/graphics allocation interactions in AVS
             |
             +--> Sensor PnP interface notifications
                       |
          +------------+-------------+----------------+
          |                          |                |
  Rear / primary              Front / secondary   Tertiary / iris path
  ACPI\QCOM2434               ACPI\QCOM2439       ACPI\QCOM2436
  Original ARM32 SMIApp       Original ARM32      Original ARM32
  WOA ARM64: NULL             WOA ARM64: NULL     WOA ARM64: NULL
          |                          |                |
          +------------+-------------+----------------+
                       |
             qccamplatform8994.sys
               ACPI\QCOM245E
               |-- CCI / I2C transport
               |-- GPIO / reset (XSHUTDOWN)
               |-- PoFx / clocks / regulators
               |-- ACPI methods and other io-targets
               +-- Gyro service for OIS
                       |
             +---------+----------+
             |                    |
      Sensor DCC/NVM/OIS     Flash drivers
      data and register      qccamflash8994.sys / ACPI\QCOM244B
      sequences              qccamflashtertiary8994.sys / ACPI\QCOM244C
             |                    |
             |                    +--> PMIC/SPMI/GPIO and DFC data
             |
             +--> MIPI CSI-2 data to ISP/VFE

Still/JPEG path:
  AVStream still pin --> ISP/JPEG path --> qccamjpege8994.sys / ACPI\QCOM2467
                                      --> QcWicEncoder*.dll + L*VCR120.dll

Other components:
  icaros_cam_esp.sys / ACPI\MSHW1010
  CameraAuthentication.dll / umdf2\CameraAuthentication (WOA ARM64 labelled Null)
```

## Verified installation identifiers

| Device | Hardware ID | Service/binary |
|---|---|---|
| AVStream | `VIDEO\QCOM_AVStream_8994` | `QCCamAvs`, `qccamavs8994.sys` |
| Core | `ROOT\CORE` | `qccamcore`, `qccamcore8994.sys` |
| ISP | `ACPI\QCOM2432` | `qcISP`, `qccamisp8994.sys` |
| Rear sensor | `ACPI\QCOM2434` | `CameraRearSensor`, original MainOS ARM32 / WOA ARM64 null |
| Tertiary sensor | `ACPI\QCOM2436` | `CameraTertiarySensor`, original MainOS ARM32 / WOA ARM64 null |
| Front sensor | `ACPI\QCOM2439` | `CameraFrontSensor`, original MainOS ARM32 / WOA ARM64 null |
| Rear flash | `ACPI\QCOM244B` | `qcFlash`, `qccamflash8994.sys` |
| Tertiary flash | `ACPI\QCOM244C` | `qcFlashTertiary`, `qccamflashtertiary8994.sys` |
| Platform | `ACPI\QCOM245E` | `qcCameraPlatform`, `qccamplatform8994.sys` |
| JPEG | `ACPI\QCOM2467` | `JpegE`, `qccamjpege8994.sys` plus WIC/CRT DLLs |
| ESP | `ACPI\MSHW1010` | `CameraESP`, `icaros_cam_esp.sys` |
| Thermal | `ACPI\MSHW1011` | `Icaros_KMD_ESP_Thermal`, `icaros_cam_esp_thermal.sys` |
| Authentication | `umdf2\CameraAuthentication` | WUDFRd / UMDF 2.15 |

## Installation and initialization order

Most camera INFs use demand-start services and PnP IDs; the two thermal INFs specify `StartType = 1`. They do **not** define a complete chronological hardware initialization order. A safe evidence-based order for investigation is:

1. PnP enumerates platform, ISP, sensors, flash, JPEG, thermal, and AVS devices.
2. Platform/core services must be available before sensor operations.
3. AVS AddDevice creates its context and registers thermal dispatch.
4. AVS Start initializes its device, registers for sensor interface changes, detects/registers sensors with the ISP, and dynamically creates filter factories.
5. Sensor open/power-on uses platform services, DCC selection, and NVM handling.
6. Pin acquisition/streaming allocates buffers and configures ISP/VFE; only then can frames be delivered.

This is a software dependency ordering inferred from callbacks and diagnostics, **not a verified register-level power sequence**. Do not use it as a hardware programming script.

## Configuration data

`camcalibration.inf` installs 21 DCC files and `06002000.dfc` (22 data files total) using destination dirid 12, plus registry settings under `SOFTWARE\OEM\MMO\Camera`:

- Rear `CameraI2C\I2cFreqKhz = 1000`.
- Rear/front rotation, ISO/exposure capabilities, resolution selections, high-resolution and hidden resolutions.
- Rear hidden still resolutions include `4992x3744` and `5344x3008`; these are configuration strings, not proof of current streaming support.
- Tertiary module/PMIC settings.

The original-only `FE000700.dfc` is not installed by the WOA calibration INF. Its header contains `FE000700, v2`; its exact consumer is unresolved. The original core references `FlashDriver.DFC` and `dfsmap.bin`, so missing data outside the camera package must also be considered.

## Firmware-verified resource map

The downloaded UEFI DSDT/SSDT contain the camera devices and their `_CRS`/`_DEP` data. The complete decoded map and provenance are in `reverse-engineering/reports/CAMERA_ACPI_RESOURCE_MAP.md`.

| Device | Verified firmware resources | Dependencies |
|---|---|---|
| CAMP / QCOM245E | Memory `0xFDA0C000`/`0x3FFF`, `0xFDA00000`/`0x47`; interrupt `0x52`; ten GPIO resources | PEP0, PMIC |
| CAMS / QCOM2434 | Memory `0xFDA08000`/`0x3FF`, `0xFDA0AC00`/`0x3FF`; interrupt `0x53` | CAMP, PEP0 |
| CAMF / QCOM2439 | Memory `0xFDA08800`/`0x3FF`, `0xFDA0B400`/`0x3FF`; interrupt `0x55` | CAMP, PEP0, CAMS |
| CAMT / QCOM2436 | Memory `0xFDA08C00`/`0x3FF`; interrupt `0x56` | CAMP, PEP0, CAMF |
| VFE0 / QCOM2432 | Eight memory regions; interrupts `0x59`, `0x57`, `0x51`, `0x5A`, `0x15C` | MMU1, PEP0, CAMP |
| JPGE / QCOM2467 | Four memory regions; interrupts `0x5B`, `0x5C`, `0x150` | CAMP, MMU2, PEP0 |
| AVS0 / VIDEO\QCOM_AVStream_8994 | Graphics child `_ADR = 0x24321`; empty local `_CRS` | MMU1, VFE0 |
| FLHT / QCOM244C | PM02 GPIO/interrupt resources `0xE9F` and `0xE9E` | CAMT, PEP0, FLSH |

These values establish firmware resources only. They do not identify register offsets, sensor bus addresses, power sequences, or safe hardware operations. Live `_CRS` readback remains a required compatibility check.

## Hardware details that must not be guessed

- Sensor I2C addresses and register addresses.
- Semantic GPIO roles, reset polarity beyond the diagnostic meaning of XSHUTDOWN, regulator IDs, and voltages. The ACPI report lists firmware GPIO resource numbers but does not assign their functions.
- Clock IDs/frequencies and exact power-on/off delays.
- CSI-2 lane configuration for the detected module.
- VFE/ISPIF/SMMU register addresses and command layouts.
- Unrecovered private IOCTL numeric values and all function-table structures. Exact values already verified are catalogued separately; no missing values are inferred.
- OIS firmware blob boundaries and NVM write operations.

The independent driver currently logs PnP resource descriptors without mapping or writing them.

## External component inventory

Supporting KS/KMDF/UMDF, SMMU, graphics, I2C/GPIO, PMIC/SPMI, PEP, ACPI, IPC/ADSP, sensor, CRT, logging, and authentication dependencies are inventoried with architectures, hashes, source paths, and evidence classifications in `reverse-engineering/reports/CAMERA_EXTERNAL_DEPENDENCIES.md` and `camera_external_dependencies.json`. Notably, the original authentication imports `Icaros.dll`, `MFPlat.DLL`, and (in MainOS) `MSVCR120.dll`; those exact files were not found in the supplied reference roots. The ARM64 null authentication image instead imports `WppRecorderUM.dll`, which is present only in the separate USB package in these references.
