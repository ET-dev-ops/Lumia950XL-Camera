# Camera Driver Reverse Engineering

## Status and evidence rules

Status: **REVERSE ENGINEERING / DEVELOPMENT IN PROGRESS**. This report covers static analysis of the original MainOS ARM32 drivers and the downloaded WOA ARM32/ARM64 package. No original or WOA binary was modified, installed, or executed. Ghidra pseudocode is generated evidence, not original source. No physical-camera result is claimed.

Evidence locations:

- Original binaries: `C:\Users\USER\Desktop\woa\MainOS-drivers` (read-only).
- WOA package: `C:\Users\USER\Desktop\Lumia\WOA.Deployer\Downloaded\HARDWARE.CAMERA.MMO_8994\Drivers\Camera` (read-only).
- Independent Ghidra project: `reverse-engineering/ghidra/Lumia950XL-Camera.gpr`.
- REA evidence records: `reverse-engineering/rea/`.
- PE/string/INF reports: `reverse-engineering/reports/`.
- Analysis-input copies and their origin hashes: `reverse-engineering/analysis/ghidra-input/manifest.json`.

## Component inventory

The original extraction has **36 camera-classified files**: 12 SYS files, one UMDF DLL, and 23 DCC/DFC data files. The WOA camera package directory has 95 files; its package metadata JSON is outside that directory. The table lists the functional stack, not just same-name matches.

| Component | Original MainOS evidence | WOA ARM64 evidence | INF binding / role |
|---|---|---|---|
| AVStream front end | `qccamavs8994.sys`, 738,816 bytes, ARM32, imports `ks.sys` | 2,317,824 bytes, ARM64, 34 `ks.sys` imports | `VIDEO\QCOM_AVStream_8994`; INF calls it a pin-centric Camera AVStream mini driver |
| Camera core/device manager | `qccamcore8994.sys`, 2,523,648 bytes, ARM32, KMDF | **7,936-byte null placeholder** | `ROOT\CORE`; ARM64 INF description explicitly says `(Null)` |
| Rear sensor | `qccamrearsensor_primarySMIApp8994.sys`, 409,600 bytes, ARM32, KMDF | **7,936-byte null placeholder** | `ACPI\QCOM2434`; ARM64 INF says `(Null)` |
| Front sensor | `qccamfrontsensor_secondarySMIApp8994.sys`, 409,600 bytes, ARM32, KMDF | **Same null placeholder hash** | `ACPI\QCOM2439`; ARM64 INF says `(Null)` |
| Tertiary/iris sensor | `qccamsensor_tertiarySMIApp8994.sys`, 410,112 bytes, ARM32, KMDF | **Same null placeholder hash** | `ACPI\QCOM2436`; ARM64 INF says `(Null)`; iris role comes from the WOA path |
| ISP | `qccamisp8994.sys`, 403,456 bytes, ARM32, KMDF | 474,112 bytes, ARM64, substantial implementation | `ACPI\QCOM2432` |
| Platform/CCI/power | `qccamplatform8994.sys`, 127,488 bytes, ARM32, KMDF | 152,576 bytes, ARM64, substantial implementation | `ACPI\QCOM245E` |
| Rear flash | `qccamflash8994.sys`, 258,048 bytes, ARM32, KMDF | 57,344 bytes, ARM64 | `ACPI\QCOM244B` |
| Tertiary flash | `qccamflashtertiary8994.sys`, 254,464 bytes, ARM32, KMDF | 57,344 bytes, ARM64; byte-identical to the ARM64 rear-flash file | `ACPI\QCOM244C`; identity does not prove independent functionality |
| JPEG encoder | `qccamjpege8994.sys`, 121,344 bytes, ARM32, imports `ks.sys` and KMDF loader | 139,264 bytes, ARM64 | `ACPI\QCOM2467`; package also installs WIC encoder DLLs |
| Camera ESP | `icaros_cam_esp.sys`, ARM32 KMDF | 24,960 bytes, ARM64 | `ACPI\MSHW1010` |
| Camera thermal | `icaros_cam_esp_thermal.sys`, ARM32 KMDF | 20,832 bytes, ARM64 | `ACPI\MSHW1011` |
| Camera authentication | `umdf/CameraAuthentication.dll`, 118,784 bytes, ARM32 | 24,416 bytes, ARM64; INF says `(Null)` | `umdf2\CameraAuthentication`, UMDF 2.15, WUDFRd |
| Calibration/configuration | 21 DCC files plus `06002000.dfc`; `FE000700.dfc` is an additional original-only DFC | 22 DCC/DFC files are byte-identical to MainOS counterparts | `camcalibration.inf` copies them using dirid 12 and supplies camera registry configuration |

The ARM32 WOA versions of the AVS, core, ISP, JPEG, platform, flash, and sensor SYS files are byte-identical to their MainOS counterparts where shown in `CAMERA_BINARY_INVENTORY.md`. ARM64 same-name files are not byte-equivalent and must be assessed individually.

## Critical WOA finding: null ARM64 core and sensors

The following four ARM64 files have the same SHA-256, `252FDF025383D8165D229DB26219892F438315EC3C45103EA5D2EF2E3301B2BA`:

- `Core/arm64/qccamcore8994.sys`
- `Sensors/Rear/arm64/qccamrearsensor_primarySMIApp8994.sys`
- `Sensors/Front/arm64/qccamfrontsensor_secondarySMIApp8994.sys`
- `Sensors/Iris/arm64/qccamsensor_tertiarySMIApp8994.sys`

Verified supporting evidence:

1. Each is 7,936 bytes and imports only `RtlCopyUnicodeString` plus the four WDF loader bind/unbind functions.
2. The embedded PDB path is `C:\Users\gus33000\Documents\GitHub\LumiaNull\ARM64\Release\LumiaNull.pdb`.
3. Their ARM64 INFs label the installed devices `(Null)`.
4. Ghidra identifies only 18 small functions in the core image, mostly WDF/runtime support; the entry is at `0x140001170` and reaches WDF binding through `0x1400011a0`.
5. In contrast, the original ARM32 core is 2.52 MB and each original sensor is about 400 KB with extensive camera, I2C, power, NVM, and mode-management code.

**Assessment (high confidence):** these are deliberate nonfunctional placeholders, not ports of the original core/sensor implementations. This establishes missing functionality in the static WOA package. It does not, by itself, prove which runtime failure occurs on a particular device.

## AVStream ARM64 binary analysis

Target: WOA `VideoStream/arm64/qccamavs8994.sys`, SHA-256 `F5B1542D1302D52A0612D1CC1AC322D1C1917DA16B202E889E3111B079231439`.

### Entry and device descriptor

- PE entry RVA: `0x24E000`; Ghidra VA `0x14024E000`.
- Entry calls runtime initialization at `0x14024E030`, then `0x140018568`.
- `0x140018568` calls `KsInitializeDriver(DriverObject, RegistryPath, 0x14016FD80)`.
- The `KSDEVICE_DESCRIPTOR` at `0x14016FD80` has dispatch pointer `0x14016FDA0`, zero static filter descriptors, version `0x110`, and flags `4` (`KSDEVICE_FLAG_ENABLE_QUERYINTERFACE`). Filters are created dynamically later.

### Device dispatch recovered from the descriptor

| AVStream callback | Ghidra VA | Verified behavior from decompilation/xrefs |
|---|---:|---|
| Add | `0x1401F0948` | Allocates/initializes a `0xF8`-byte device context, stores it in the KSDEVICE context, and calls `KsDeviceRegisterThermalDispatch`; logs `CaptureDevice::OnPnpAddDevice()` on failure |
| Start | `0x1401F0AC0` | Validates the context and calls the initialization routine at `0x1401F0DF0` when the device is not already started |
| Stop | `0x1401F0BC0` | Acquires the device and calls cleanup at `0x1401F0EC0` |
| Remove | `0x1401F0D48` | Cleans up and frees the device context |
| SurpriseRemoval | `0x1401F0CE8` | Delegates to the Remove routine |

Relevant generated files are under `reverse-engineering/reports/ghidra/qccamavs8994.arm64.sys/decompiled/` and `reverse-engineering/reports/ghidra/targeted/qccamavs8994.arm64.sys/`.

### Filter, sensor, and frame architecture evidenced by strings/xrefs

- `CaptureDevice::CreateFilterFactory` at `0x140018580` calls `KsCreateFilterFactory`, obtains the symbolic link, sets device-interface properties, enables device classes, and publishes camera profiles.
- `CaptureDevice::RegisterBackSensor` at `0x140018C28` and `RegisterFrontSensor` at `0x140018FC8` log sensor counts and call ISP registration methods.
- `CameraDeviceManagerRegisterDevices` is referenced at `0x1400DEB10`; it logs API mismatch and registration failures. `CameraDeviceOpen` at `0x1400DEE68` calls `IoGetDeviceInterfaces`/`IoGetDeviceObjectPointer` and sends **IOCTL `0x002326AB`** with an 8-byte output buffer to obtain a KMD interface. This numeric value is directly present in the decompiled call at `0x1400DEE68`; its structure is not yet known beyond that output size.
- AVS Start calls `CaptureDevice::Initialize` at `0x1401F0DF0`; that routine creates VCM state, initializes device state at `0x14001B2E0`, and registers sensor-interface notifications at `0x140019258`. The engine initialization path at `0x14001DB28` calls `CameraDeviceManagerRegisterDevices`, performs sensor detection, and logs `Sensor Detection Failed.` on failure.
- `CCaptureFilter::ProcessVfeFrame` at `0x1400029E8` handles video/still/raw completion through ISP callbacks.
- `CDispatchHandler::GetIspNotification` at `0x1400166C0` parses VFE messages and dequeues ISP notifications.
- `CPin::CopyFrameData` at `0x140016F30` handles whole-frame and Y/CbCr plane copies; `CPin::CompleteFrame` at `0x140017498` handles preview/still/confirmation frames.
- The driver imports stream-pointer, pin, filter, event, profile, memory-mapping, PnP-notification, and file/registry APIs. This is a real AVStream capture implementation, not a null driver.
- Observed format strings include NV12, NV21, YUY2, YVYU, UYVY, VYUY, MIPI, FJPG, META, and others. Their presence does not establish which formats the Lumia sensor currently negotiates.

The INF supplies back/front reference GUIDs `{5584F823-3830-4CFD-947F-78DE17A8B14C}` and `{4FAEAFD4-041B-4E46-85FD-400473891182}`, registers video-camera/capture/video categories, and declares camera profiles. These values are useful for future compatibility work but are not sufficient to implement streaming.

## Original rear-sensor implementation

The original ARM32 rear-sensor PE entry is `0x00420A14`; it reaches the KMDF-bound DriverEntry at `0x0083E000`. String xrefs identify `CameraSensorEvtDeviceAdd` at `0x0083D058`, PrepareHardware at `0x0083D220`, and ReleaseHardware at `0x0083D408`. PrepareHardware logs sensor control/orientation configuration, sensor open, and `CameraPlatformInit()` failures. The power/DCC routines include `0x00408528` (peripheral controller/power-on) and `0x00408BE8` (sensor config read and second power-on attempt).

The original ARM32 rear-sensor binary contains source-path and diagnostic evidence for a generic SMIA/SMIA++ sensor wrapper plus module-specific DCC data:

- `SMIAppWrapper\src\CameraSensorDriver_SMIApp.c`, `SMIApp\src\cam_drv.c`, `cam_drv_common.c`, and `cam_drv_sens_SMIApp.c`.
- Power-on order is described by adjacent diagnostics: voltages on, camera clock on, then XSHUTDOWN/reset released. Power-off applies reset, disables clock, then voltages. **The log order is evidence of intended sequencing, but exact delays, GPIOs, regulators, and voltages remain unverified and are not implemented.**
- I2C helpers log 8/16-bit reads/writes and asynchronous writes. Registry paths include `SOFTWARE\OEM\MMO\Camera\RFC\CameraI2C`; the calibration INF sets `I2cFreqKhz` to 1000.
- Sensor detection reads manufacturer/model/revision and selects a `<camera ID>.dcc` file. The binary does not hard-code one simple Lumia sensor name in the observed strings; `Sensor ID: 0x0298` and model `0x022E` special cases exist, but these must not be treated as a complete device identity.
- DCC data supplies sensor modes, register blocks, PLL/frame configuration, OIS initialization/deinitialization, and firmware-loading data. NVM/OTP is read from the sensor or from `C:\DPP\MMO\CameraNVM\`.
- OIS firmware loading uses synchronous/asynchronous I2C writes and can continue preview without OIS if loading is incomplete. No standalone OIS firmware file was identified in the camera package; DCC-embedded data is a hypothesis requiring format-level confirmation.

## Platform and ISP dependencies

The ARM64 platform binary contains `CameraKMDPlatformEvtDeviceAdd`, Prepare/ReleaseHardware, self-managed I/O, PoFx registration/power control, GPIO, ACPI IOCTL, CCI, and gyro diagnostics. Its control handler references `IOCTL_KMD_CAMERA_PLATFORM_GET_PVT_INTF` and `IOCTL_KMD_CAMERA_PLATFORM_GET_FUNCTION_TABLE`.

The ARM64 ISP binary contains VFE/ISPIF session management, buffer queues, contiguous-memory allocation, SMMU-related handling in the AVS stack, PoFx, and clock controls. Strings name `IOCTL_KMD_ISP_ACTIVATE_CLOCKS` and `IOCTL_KMD_ISP_DEACTIVATE_CLOCKS`.

These are **private Qualcomm interfaces**, not documented Windows camera contracts. The AVS device-open request is verified as IOCTL `0x002326AB` with an 8-byte output. ARM64 platform handler `0x1400029A8` verifies `0x002326A7` (`GET_PVT_INTF`) and `0x002326AB` (`GET_FUNCTION_TABLE`). ARM64 ISP handler `0x1400070C0` verifies `0x00232003`, `0x00232007` (activate clocks), `0x0023200B` (deactivate clocks), and `0x002326AB` (get function table). Structure layouts, function-table versions, and calling conventions remain insufficiently verified for an independent compatible implementation. Additional exact ARM32 core, ARM64 JPEG, and ARM32 authentication constants are catalogued in `reverse-engineering/reports/CAMERA_ENTRY_AND_IOCTL_ANALYSIS.md`; no missing value is guessed.

## Firmware and configuration dependencies

| Dependency | Evidence | Status |
|---|---|---|
| Sensor DCC files | Sensor selects `<camera ID>.dcc`; calibration INF installs 21 DCC files plus one DFC | Required by the original design; exact per-module selection not yet mapped |
| DFC configuration | `06002000.dfc` and original-only `FE000700.dfc`; flash/core strings reference DFC data | Role of each DFC requires format analysis; do not discard the unmatched original file |
| NVM/OTP calibration | Sensor reads sensor NVM or `C:\DPP\MMO\CameraNVM\` | Device-specific data may be required for full image quality/calibration |
| OIS firmware/data | OIS FW loading diagnostics and DCC OIS blocks | Source blob and format not yet isolated |
| `dfsmap.bin` | Original core contains `\SystemRoot\System32\Drivers\dfsmap.bin` | Not present under that name in the MainOS inventory; purpose and requirement unresolved |
| WIC/JPEG components | `QcWicEncoder8994.dll`, `LAVCR120.dll`, and ARM32 equivalents | User-mode encoding/registration dependencies, not sensor drivers |
| Camera authentication | UMDF driver and Icaros/MFPlat dependencies in the original | ARM64 WOA version is labelled Null; necessity for basic capture is unresolved |

## Firmware ACPI resources recovered

The UEFI package's DSDT/SSDT were independently copied, hash-checked, and unassembled with the existing Microsoft ASL tool. This supplies the physical resource evidence that the INFs alone do not contain:

- Rear CAMS: memory `0xFDA08000`/`0x3FF`, `0xFDA0AC00`/`0x3FF`, interrupt `0x53`.
- Front CAMF: memory `0xFDA08800`/`0x3FF`, `0xFDA0B400`/`0x3FF`, interrupt `0x55`.
- Tertiary CAMT: memory `0xFDA08C00`/`0x3FF`, interrupt `0x56`.
- Platform CAMP: two memory regions, interrupt `0x52`, and ten GPIO resources.
- ISP VFE0: eight memory regions and five interrupts; dependencies on MMU1, PEP0, and CAMP.
- JPEG JPGE: four memory regions and three interrupts; dependencies on CAMP, MMU2, and PEP0.
- AVS0 is a graphics-child descriptor with `_ADR = 0x24321`, dependencies on MMU1/VFE0, and a `CHDV` device string matching the AVS INF.

These are firmware resources, not register-offset maps or a safe initialization sequence. Full addresses, lengths, GPIOs, dependencies, hashes, and extraction steps are in `reverse-engineering/reports/CAMERA_ACPI_RESOURCE_MAP.md`. Live-device readback is still required.

## Unresolved questions and confidence

1. **High:** WOA core and all three sensor ARM64 binaries are identical null placeholders.
2. **High:** The WOA ARM64 AVS driver is a genuine AVStream implementation with dynamic filter creation and ISP/sensor registration paths.
3. **High:** Original sensors require platform/CCI, power/clock/reset, DCC, and NVM-related services; a standalone sensor SYS cannot replace the stack.
4. **Medium:** Reusing real ARM64 AVS/ISP/platform components may reduce work, but only after their private interfaces and Windows 11 API compatibility are verified.
5. **Unresolved:** Exact sensor module IDs, physical I2C addresses, regulator identifiers, delays, ISP register maps, remaining private IOCTL values and all private structures, required authentication, and runtime Windows 11 failure point. Firmware now identifies the GPIO resources listed in the ACPI report, but does not assign their semantic roles.
6. **Unresolved:** Whether current Windows 11 ARM64 supplies every legacy camera/profile/graphics interface imported or dynamically requested by these binaries.

The independent Stage 1 driver under `drivers/camera/` therefore implements only safe AVStream lifecycle/resource discovery. It does not claim sensor or capture functionality.
