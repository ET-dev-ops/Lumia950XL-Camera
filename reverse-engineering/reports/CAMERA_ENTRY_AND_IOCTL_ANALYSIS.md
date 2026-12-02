# Camera entry-point, dispatch, and IOCTL analysis

## Evidence status

All addresses and constants below are **VERIFIED STATIC OBSERVATIONS** from the independent Ghidra 12.1.4 project, unless explicitly marked otherwise. Pseudocode is decompiler output, not original source. Function names such as `FUN_...` are Ghidra names; semantic names in prose come from referenced diagnostic strings and descriptor layouts. No driver was loaded or executed and no runtime behavior is claimed.

Primary generated evidence:

- `reverse-engineering/reports/ghidra/<program>/program.properties`
- `reverse-engineering/reports/ghidra/<program>/functions.tsv`
- `reverse-engineering/reports/ghidra/<program>/string_xrefs.tsv`
- `reverse-engineering/reports/ghidra/<program>/decompiled/`
- `reverse-engineering/reports/ghidra/targeted/<program>/` (targeted pseudocode and assembly)

## Entry points and hardware initialization

| Image | Entry and framework transition | AddDevice / initialization evidence |
|---|---|---|
| ARM32 `qccamcore8994.sys` | PE/Ghidra entry `0x0055D9F4`; KMDF-bound implementation at `0x00670000` | `CoreControlDeviceAdd` at `0x0062A038` assigns `\Device\CoreDriver`, creates `\DosDevices\CoreDriver`, creates a KMDF device and I/O queue. `CoreFileObjectContext::HandleIoControll` is at `0x00405DCC`. |
| ARM64 `qccamcore8994.sys` | Entry `0x140001170`; WDF binder `0x1400011A0`; WdfDriverCreate wrapper `0x140001050` | Device-add callback `0x1400010D0` makes a framework device-create call, but no camera-core initialization, device-manager, VFE, sensor, or camera IOCTL implementation was found. This is a null replacement, not an ARM64 core port. |
| ARM32 rear sensor | Entry `0x00420A14`; KMDF-bound implementation `0x0083E000` | AddDevice `0x0083D058`; PrepareHardware `0x0083D220`; ReleaseHardware `0x0083D408`; queue setup `0x0083D470`; internal control handler `0x0041CBDC`. PrepareHardware maps two memory resources, parses vendor resources, initializes platform/sensor services, and issues internal control operations `0x4F`, `0x51`, and `0x52`. Those three values are internal calls in this routine, **not** claimed as Windows IOCTLs. |
| ARM64 `qccamplatform8994.sys` | Entry `0x140016FE8`; KMDF-bound implementation `0x14003D000` | AddDevice `0x14003B004` -> device creation `0x14003B040`; PrepareHardware `0x14003B374`; ReleaseHardware `0x14003B63C`; internal control handler `0x1400029A8`. PrepareHardware contains mapping paths for memory resources at indices 0, 1, and 2, parses GPIO vendor resources, obtains ACPI information, registers power management, and opens the gyro device. The supplied CAMP firmware resource list has two memory regions before its interrupt/GPIO resources. |
| ARM64 `qccamisp8994.sys` | Entry `0x1400329D8`; KMDF-bound implementation `0x140086000` | AddDevice `0x140074004` -> device creation `0x140074040`; PrepareHardware `0x140074ABC`; internal control handler `0x1400070C0`. PrepareHardware maps memory resources by resource index, registers power management, and initializes session-manager/CPP paths. |
| ARM64 `qccamjpege8994.sys` | Entry `0x1400140D8`; KMDF-bound implementation `0x140024000` | AddDevice `0x140022A54` -> device creation `0x140022000`; PrepareHardware `0x140022474`; queue handler `0x14000281C`; core request handler `0x140002C90`. PrepareHardware maps memory resources at resource indices 0, 1, 3, and 5, registers interrupts at indices 2, 4, and 6, and accepts one through three detected JPEG cores. |
| ARM64 `qccamflash8994.sys` | Entry `0x140006918`; KMDF-bound implementation `0x140018000` | Device/queue setup `0x1400168E8`; PrepareHardware `0x140016678`; ReleaseHardware `0x140016864`; control handler `0x140002158`. The tertiary ARM64 flash file is byte-identical and has the same addresses. |
| ARM64 `qccamavs8994.sys` | Entry `0x14024E000`; implementation `0x140018568` calls `KsInitializeDriver` with descriptor `0x14016FD80` | Descriptor dispatch table `0x14016FDA0`: Add `0x1401F0948`, Start `0x1401F0AC0`, Stop `0x1401F0BC0`, Remove `0x1401F0D48`, SurpriseRemoval `0x1401F0CE8`. Add allocates a `0xF8`-byte context and registers thermal dispatch. Start reaches initialization at `0x1401F0DF0`. |
| ARM32 `qccamavs8994.sys` | Entry `0x004C9000` calls `KsInitializeDriver` with descriptor `0x00446DB8` | Confirms the same public AVStream architecture; ARM32 code cannot be loaded into an ARM64 kernel. |
| ARM32 `CameraAuthentication.dll` | CRT entry `0x10010D14`; UMDF driver initialization `0x10003790` | AddDevice path `0x10003898`; biometric I/O handler `0x10003A64`. |
| ARM64 `CameraAuthentication.dll` | CRT entry `0x180002700`; exported `FxDriverEntryUm` at `0x180001EA0`; driver initialization `0x180001778` | Device-add path `0x180001970` creates a framework device, but the image contains no biometric IOCTL/camera-authentication implementation strings and has a `LumiaNull.pdb` provenance. It is a null replacement. |

### AVStream descriptor verification

The ARM64 AVS descriptor contains:

- Dispatch pointer `0x14016FDA0`.
- Zero static filter descriptors.
- Version `0x110` (`KSDEVICE_DESCRIPTOR_VERSION_2`).
- Flags `4` (`KSDEVICE_FLAG_ENABLE_QUERYINTERFACE`, verified against the installed WDK `ks.h`).
- Dynamic filter creation in `CaptureDevice::CreateFilterFactory` at `0x140018580`.

`CameraDeviceOpen` at `0x1400DEE68` calls the device-manager request path with **IOCTL `0x002326AB`**, zero input size, and an 8-byte output buffer. This establishes one exact caller/provider request value and output size, not the returned structure layout.

## Exact private IOCTL observations

### Platform provider — ARM64 `qccamplatform8994.sys`

Handler `0x1400029A8`:

| Value | Verified branch behavior |
|---:|---|
| `0x002326A7` | `IOCTL_KMD_CAMERA_PLATFORM_GET_PVT_INTF` branch; writes a private interface pointer and callback into the output. Layout is not recovered. |
| `0x002326AB` | `IOCTL_KMD_CAMERA_PLATFORM_GET_FUNCTION_TABLE` branch; returns a function-table pointer from the device context. Layout and version are not recovered. |

### ISP provider — ARM64 `qccamisp8994.sys`

Handler `0x1400070C0`:

| Value | Verified branch behavior |
|---:|---|
| `0x00232003` | Reads/updates a device/session-related pointer and stores request state. No public semantic name is assigned. |
| `0x00232007` | Logs `IOCTL_KMD_ISP_ACTIVATE_CLOCKS` and calls clock-activation paths for indices 0, 2, and 3. |
| `0x0023200B` | Logs `IOCTL_KMD_ISP_DEACTIVATE_CLOCKS` and calls clock-deactivation paths for indices 0, 2, and 3. |
| `0x002326AB` | `CAMERA_DEVICE_IRPCMD_GETFNTABLE` branch; returns an interface pointer, context pointer, flag, and callback `0x140005FF0` in the output. Exact structure packing still requires caller/provider reconciliation. |

### JPEG provider — ARM64 `qccamjpege8994.sys`

Queue handler `0x14000281C` contains these observed case values:

`0x00232007`, `0x0023200B`, `0x0023200F`, `0x00232013`, `0x00232017`, `0x0023201B`, `0x0023202F`, `0x00232033`, `0x00232037`, `0x0023203B`, `0x0023203F`, and `0x00232043`.

The default path derives a core command as `((IoctlCode >> 2) & 0xFFF) - 0x8FF` and calls `0x140002C90`. That handler selects the JPEG encoder or DMA implementation from device state. Diagnostic strings identify `JPEGHW_ENC_CMD_START` and `JPEGHW_DMA_CMD_START`, but this report does not assign their numeric values without a direct constant-to-name proof.

### Original ARM32 core provider

`CoreFileObjectContext::HandleIoControll` at `0x00405DCC` contains equality branches for:

`0x00232403`, `0x00232407`, `0x0023240B`, `0x0023240F`, `0x00232413`, `0x00232417`, `0x00232433`, `0x002324CB`, `0x002324CF`, `0x002324D3`, `0x002324D7`, `0x00232593`, `0x00232597`, `0x0023265B`, `0x00232723`, `0x002327EB`, `0x002328B3`, `0x0023297B`, and `0x00232A43`.

Directly observed diagnostic associations include:

- `0x0023240B`: video-start path.
- `0x00232407` and `0x0023240F`: video-stop/cleanup paths.
- `0x00232417`: offline-process stop/cleanup path.
- `0x00232433` and `0x002328B3`: production-test path.
- `0x002324CB`: supported-output-format query.
- `0x002324CF`: set video output format.
- `0x002324D7`: image-buffer-size query.
- `0x0023265B`: set total zoom.

The remaining values are deliberately left semantically unassigned. These are ARM32-era private contracts and must not be assumed unchanged on ARM64.

### Sensor and flash providers

- ARM32 rear-sensor handler `0x0041CBDC` accepts a request when `((Code & 0x3FFF) >> 2) == 0x9AA`, identified by its diagnostic as `CAMERA_DEVICE_IRPCMD_GETFNTABLE`.
- ARM64 flash handler `0x140002158` accepts `((Code >> 2) & 0xFFF) == 0x9AA` with the same diagnostic.

Only the function number is verified here. A complete numeric IOCTL is **not** inferred from the mask.

### Original camera authentication

ARM32 handler `0x10003A64` has cases:

`0x00440004`, `0x00440008`, `0x0044000C`, `0x00440010`, `0x00440014`, `0x00440018`, `0x0044001C`, `0x00440020`, and `0x00440024`.

The same function references `IOCTL_BIOMETRIC_GET_ATTRIBUTES`, `RESET`, `CALIBRATE`, `GET_SENSOR_STATUS`, `CAPTURE_DATA`, and `VENDOR`. Exact name-to-value mapping is not claimed solely from string order.

### Thermal/ESP

Strings identify `IOCTL_THERMAL_READ_TEMPERATURE`, `IOCTL_CAM_ESP_TZ_SET_TEMPERATURE`, and `IOCTL_CAM_ESP_TZ_CAMERA_POWER_ON`. Their numeric values were not recovered in this pass and are not guessed.

## Compatibility implications

1. **Verified:** `0x002326AB` is a shared device-manager/function-table request observed in the ARM64 AVS caller and ARM64 platform/ISP providers. It is the best current compatibility anchor.
2. **Verified:** Public camera streaming uses AVStream; private core/sensor/platform/ISP interfaces remain proprietary.
3. **Blocker:** No real ARM64 sensor provider exists in the WOA package, so implementing only the known function-table request cannot detect or configure a sensor.
4. **Blocker:** Output structure layouts, interface GUIDs, API-version negotiation, and callback semantics must be recovered before a compatible replacement can safely call the existing ARM64 components.
5. **Blocker:** ARM32 core/sensor constants and algorithms are reference evidence only; they require an explicit ARM64 port and ABI reconciliation.
