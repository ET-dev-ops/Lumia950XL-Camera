# Rear camera: end-to-end plan (as of 2026-11-30, after v0.3.0)

Labels: `[V]` verified (binary or hardware) · `[H]` hypothesis · `[U]` unknown.

## Where we are
| Layer | Status |
|---|---|
| Platform channel, power rails, MCLK, CCI open | ✔ `[V]` on hardware |
| Sensor identity (module 0x0A/0xEACA rev 5, sensor 0x0230) | ✔ `[V]` on hardware |
| Init + mode tables (0AEACA05.dcc), stream on/off | ✔ `[V]` on hardware (v0.3.0: frame counter 1→11 in 0.55 s) |
| Exposure / gain / frame length | ◻ the registers are known (0x0202/0x0204/0x0340, inside a 0x0104 hold); the original math is not yet recovered |
| CSIPHY / CSID (CSI-2 receive) | ◻ programmed by the **sensor** driver in the original stack `[V]`: the CSIPHY/CSID strings are only in the ARM32 SMIApp sensor libraries |
| VFE / ISPIF / CPP (image pipeline) | ✔ exists as a **real ARM64** binary `[V]`: `qccamisp8994.sys` (1350 VFE, 328 CPP, 48 ISPIF strings) |
| Camera core + Windows interface (AVStream) | ✔ exists as a **real ARM64** binary `[V]`: `qccamavs8994.sys` contains `Camera::Core`, `CameraDeviceManager`, sensor info/OIS/HDR queries and per-sensor CSID/RDI config. On ARM64 the core is built into AVStream, which is why `qccamcore8994.arm64` is an empty stub. |
| Sensor drivers that AVStream can talk to | ✘ the ARM64 sensor drivers are LumiaNull stubs. **Ours replaces them, but does not yet expose the interface AVStream expects.** |

## The key finding
The 64-bit Windows-facing driver (AVStream + core) and the image pipeline (ISP) already exist in real ARM64 form. The missing piece is a sensor driver that speaks AVStream's private sensor contract. The contract recovered so far, from `qccamavs8994.arm64` `[V]`:
- `CameraDeviceManagerRegisterDevices` (FUN_1400deb10) registers up to 5 device kinds; slot 0 is the flash. Each kind is identified by a device-interface GUID plus three non-null fields. An API-version mismatch flag aborts registration ("Mismatched APIs").
- `CameraDeviceOpen` (FUN_1400dee68):
  - calls `IoGetDeviceInterfaces(<kind GUID>)` and then `IoGetDeviceObjectPointer`;
  - sends **IOCTL `0x2326AB`** (GETFNTABLE, function 0x9AA) with an **8-byte output** that receives the **function-table pointer**.
- The sensor is then driven through that table: `Camera::Core::SensorDevices1::GetSensorInfo`, `GetAvailableSensorDevices`, mode/stream/exposure calls `[H]`.
- The original ARM32 SMIApp sensor library is the reference **provider** of that table. Its handler 0x0041CBDC accepts function 0x9AA.

So the shortest path to the Camera app is to make our sensor driver a drop-in for the original sensor driver:
1. Register the same device-interface GUID.
2. Answer `0x2326AB` with a compatible function table.
3. Implement the table's functions on top of what already works (power, CCI, DCC tables, stream on/off).
4. Add CSIPHY/CSID programming.

AVStream and the ISP then handle buffers, the VFE and the Camera app interface.

## Work plan (in order)
1. **Phone device check: DONE `[V]` 2026-11-30.** All of these report "Driver is running":
   - `DISPLAY\QCOM_AVSTREAM_8994\3&24FD9F5C&0&UID32768` (Qualcomm Camera AVStream Mini Driver). The display driver creates it.
   - `ACPI\QCOM2432\16` (ISP)
   - `ACPI\QCOM2467\17` (JPEG)
   - `ACPI\QCOM244B\19` and `ACPI\QCOM244C\1D` (flash, flash tertiary)
   - `ACPI\QCOM245E\1B` (platform)
   - `ROOT\CORE\1000` (null core)
   - our three sensor nodes

   AVStream is therefore live and waiting for sensor devices.
2. **RE the sensor contract: IN PROGRESS.** Recovered so far, all `[V]`: the rear interface GUID `{5E34E1C5-C5BC-4C7F-B6FC-E2443E45BE67}`, the GETFNTABLE handle, the 7-argument numbered-command dispatcher, and the provider's ~70-command switch. See [SENSOR_AVS_CONTRACT.md](../reverse-engineering/reports/SENSOR_AVS_CONTRACT.md). Remaining:
   - the 5 device-kind GUIDs and names;
   - the GETFNTABLE output and function-table layout, including the API version;
   - the call order AVStream uses (open, power, get modes, config, stream).
3. **RE CSIPHY/CSID programming** from the ARM32 sensor library: the two memory resources mapped in PrepareHardware, the "[CSIPHY Config]"/"[CSID Config]" code paths, and lane/data-type settings for mode 4.
4. **Implement** the function table in our sensor driver. Expose the interface only behind a registry switch, so a bad contract cannot crash AVStream on boot.
5. **First end-to-end test**: the Camera app opens the rear camera and AVStream streams raw/processed frames.
6. Then: exposure/gain math, OIS/AF, NVM calibration, the front and iris sensors, power management, release signing.

## Not available to us
- 3A tuning (AE/AWB/AF) and ISP tuning blobs: the 0xFE9B/0xFE9C DCC blocks are proprietary. If AVStream's own 3A consumes them through the sensor interface, we may be able to pass them through unchanged `[H]`.
- Production (non-test) signing.
