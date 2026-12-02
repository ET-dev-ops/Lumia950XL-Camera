# Driver categories and evidence rules

This taxonomy is an inventory aid, not a support claim. Categories are assigned from verified WOA package paths where available and otherwise from conservative filename rules. The original extraction contains no INF files, so original hardware bindings remain hypotheses unless corroborated by a WOA exact-name/hash correlation.

## Evidence vocabulary

- **Verified PE fact:** COFF machine, PE32/PE32+, subsystem, imported modules, named exports, version resource, or embedded-signature-directory presence.
- **Verified INF fact:** literal parsed INF model, hardware ID, service dependency, catalog, or architecture decoration. It is not proof that installation succeeds.
- **Verified path fact:** a file's actual location in a named WOA package. It does not establish runtime support.
- **Hypothesis:** hardware meaning inferred from a filename or extension without an original INF.
- **Unknown:** no adequate evidence in these two trees. No negative support conclusion is drawn.

## Category totals

| Category | Original FFU | WOA downloaded | Original PE | WOA PE | Interpretation |
|---|---:|---:|---:|---:|---|
| Camera | 36 | 96 | 13 | 31 | Core/sensor/ISP/JPEG/flash/thermal/authentication/calibration artifacts; no camera functionality claim. |
| Sensors | 11 | 37 | 11 | 16 | Non-camera sensor and sensor-framework artifacts; camera sensors remain under Camera. |
| Input/HID/Touch | 34 | 34 | 34 | 4 | HID, keyboard, mouse, buttons, and touch artifacts. |
| Display/Graphics | 12 | 36 | 11 | 5 | Display, graphics, monitor, color, and related artifacts. |
| Audio | 10 | 187 | 10 | 13 | Audio drivers and audio resources. |
| Wi-Fi | 9 | 18 | 7 | 4 | WLAN/Wi-Fi drivers and firmware-like artifacts. |
| Bluetooth | 19 | 9 | 19 | 2 | Bluetooth bus/protocol/audio artifacts. |
| Cellular/Modem | 16 | 134 | 16 | 58 | RIL, modem, IPC, RMNET, and cellular artifacts. |
| NFC | 4 | 8 | 4 | 4 | NFC controller/CX artifacts. |
| USB | 33 | 25 | 33 | 8 | USB host/function/controller/type-C artifacts. |
| Storage | 21 | 6 | 21 | 2 | Disk, SD, storage, volume, and related artifacts. |
| Power/Battery/PMIC | 21 | 48 | 21 | 17 | ACPI, battery, power, PMIC, and SPMI artifacts. |
| Security/Trusted Execution | 18 | 358 | 18 | 17 | Security, cryptography, trusted-runtime, and authentication artifacts other than camera authentication. |
| SoC/Bus/Platform | 27 | 88 | 27 | 34 | Qualcomm SoC, GPIO/I2C/SPI, memory, and platform artifacts. |
| Network | 35 | 14 | 35 | 0 | General networking artifacts not specifically Wi-Fi/cellular. |
| Filesystem | 13 | 0 | 13 | 0 | Filesystem and filter artifacts. |
| System/Kernel | 65 | 355 | 60 | 355 | General Windows/system binaries without a more specific classification. |
| UEFI/Firmware | 5 | 265 | 0 | 3 | UEFI volumes/modules and firmware/data blobs. |
| Deployment/Package | 0 | 252 | 0 | 0 | INF/catalog/package/deployment artifacts not already assigned to a hardware category. |
| Documentation/Metadata | 0 | 31 | 0 | 0 | Text, JSON, XML, maps, and debug/build metadata. |
| Media/Resources | 6 | 16 | 6 | 9 | Media and application resources not already assigned to a hardware category. |
| Other/Unknown | 5 | 22 | 0 | 1 | Insufficient evidence for a more specific category. |

## Category file index

Every file is indexed by category below. Full metadata remains in the CSV inventories.

### Camera — Original FFU (36)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| 06002000.dfc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 06002000.dfc |
| 0A214000.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 0A214000.dcc |
| 0A214001.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 0A214001.dcc |
| 0AEACA01.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 0AEACA01.dcc |
| 0AEACA02.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 0AEACA02.dcc |
| 0AEACA04.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 0AEACA04.dcc |
| 0AEACA05.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 0AEACA05.dcc |
| 0AEACA11.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 0AEACA11.dcc |
| 0AEACA12.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 0AEACA12.dcc |
| 0AEACA14.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 0AEACA14.dcc |
| 0AEACA15.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 0AEACA15.dcc |
| 0C086101.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 0C086101.dcc |
| 10454101.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 10454101.dcc |
| 10454102.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 10454102.dcc |
| 10454103.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 10454103.dcc |
| 10454104.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 10454104.dcc |
| 10454105.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 10454105.dcc |
| 10454106.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 10454106.dcc |
| 10454107.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 10454107.dcc |
| 10454110.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 10454110.dcc |
| 10454111.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 10454111.dcc |
| 10454112.dcc | Unknown (non-PE) | Camera calibration data (cross-source WOA path corroboration; opaque format) | 10454112.dcc |
| FE000700.dfc | Unknown (non-PE) | Opaque DCC/DFC data (camera association initially filename-based) | FE000700.dfc |
| icaros_cam_esp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | icaros_cam_esp.sys |
| icaros_cam_esp_thermal.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | icaros_cam_esp_thermal.sys |
| qccamavs8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qccamavs8994.sys |
| qccamcore8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qccamcore8994.sys |
| qccamflash8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qccamflash8994.sys |
| qccamflashtertiary8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qccamflashtertiary8994.sys |
| qccamfrontsensor_secondarySMIApp8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qccamfrontsensor_secondarySMIApp8994.sys |
| qccamisp8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qccamisp8994.sys |
| qccamjpege8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qccamjpege8994.sys |
| qccamplatform8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qccamplatform8994.sys |
| qccamrearsensor_primarySMIApp8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qccamrearsensor_primarySMIApp8994.sys |
| qccamsensor_tertiarySMIApp8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qccamsensor_tertiarySMIApp8994.sys |
| CameraAuthentication.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/CameraAuthentication.dll |

### Camera — WOA downloaded (96)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| CameraAuthentication.dll | ARM32 | User-mode driver/library (DLL) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Authentication/arm/CameraAuthentication.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Authentication/arm/luvcr120.dll |
| CameraAuthentication.dll | ARM64 | User-mode driver/library (DLL) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Authentication/arm64/CameraAuthentication.dll |
| cameraauth.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Authentication/cameraauth.arm.cat |
| cameraauth.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Authentication/cameraauth.arm64.cat |
| CameraAuthDriver_arm.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Authentication/CameraAuthDriver_arm.inf |
| qccamcore8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Core/arm/qccamcore8994.sys |
| qccamcore8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Core/arm64/qccamcore8994.sys |
| qccamcore8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Core/qccamcore8994.arm.cat |
| qccamcore8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Core/qccamcore8994.arm64.cat |
| qccamcore8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Core/qccamcore8994.inf |
| qccamflash8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Flash/Rear/arm/qccamflash8994.sys |
| qccamflash8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Flash/Rear/arm64/qccamflash8994.sys |
| qccamflash8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Flash/Rear/qccamflash8994.arm.cat |
| qccamflash8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Flash/Rear/qccamflash8994.arm64.cat |
| qccamflash8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Flash/Rear/qccamflash8994.inf |
| qccamflashtertiary8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Flash/Tertiary/arm/qccamflashtertiary8994.sys |
| qccamflashtertiary8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Flash/Tertiary/arm64/qccamflashtertiary8994.sys |
| qccamflashtertiary8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Flash/Tertiary/qccamflashtertiary8994.arm.cat |
| qccamflashtertiary8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Flash/Tertiary/qccamflashtertiary8994.arm64.cat |
| qccamflashtertiary8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Flash/Tertiary/qccamflashtertiary8994.inf |
| qccamisp8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/ISP/arm/qccamisp8994.sys |
| qccamisp8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/ISP/arm64/qccamisp8994.sys |
| qccamisp8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/ISP/qccamisp8994.arm.cat |
| qccamisp8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/ISP/qccamisp8994.arm64.cat |
| qccamisp8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/ISP/qccamisp8994.inf |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/JpegE/arm/luvcr120.dll |
| qccamjpege8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/JpegE/arm/qccamjpege8994.sys |
| QcWicEncoderARM8994.dll | ARM32 | User-mode driver/library (DLL) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/JpegE/arm/QcWicEncoderARM8994.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/JpegE/arm64/lavcr120.dll |
| qccamjpege8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/JpegE/arm64/qccamjpege8994.sys |
| QcWicEncoder8994.dll | ARM64 | User-mode driver/library (DLL) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/JpegE/arm64/QcWicEncoder8994.dll |
| qccamjpege8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/JpegE/qccamjpege8994.arm.cat |
| qccamjpege8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/JpegE/qccamjpege8994.arm64.cat |
| qccamjpege8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/JpegE/qccamjpege8994.inf |
| qccamplatform8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Platform/arm/qccamplatform8994.sys |
| qccamplatform8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Platform/arm64/qccamplatform8994.sys |
| qccamplatform8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Platform/qccamplatform8994.arm.cat |
| qccamplatform8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Platform/qccamplatform8994.arm64.cat |
| qccamplatform8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Platform/qccamplatform8994.inf |
| 06002000.dfc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/06002000.dfc |
| 0A214000.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/0A214000.dcc |
| 0A214001.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/0A214001.dcc |
| 0AEACA01.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/0AEACA01.dcc |
| 0AEACA02.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/0AEACA02.dcc |
| 0AEACA04.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/0AEACA04.dcc |
| 0AEACA05.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/0AEACA05.dcc |
| 0AEACA11.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/0AEACA11.dcc |
| 0AEACA12.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/0AEACA12.dcc |
| 0AEACA14.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/0AEACA14.dcc |
| 0AEACA15.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/0AEACA15.dcc |
| 0C086101.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/0C086101.dcc |
| 10454101.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/10454101.dcc |
| 10454102.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/10454102.dcc |
| 10454103.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/10454103.dcc |
| 10454104.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/10454104.dcc |
| 10454105.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/10454105.dcc |
| 10454106.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/10454106.dcc |
| 10454107.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/10454107.dcc |
| 10454110.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/10454110.dcc |
| 10454111.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/10454111.dcc |
| 10454112.dcc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Camera calibration data (verified WOA package path; opaque format) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/10454112.dcc |
| camcalibration.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/camcalibration.arm.cat |
| camcalibration.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/camcalibration.arm64.cat |
| camcalibration.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Calibration/camcalibration.inf |
| qccamfrontsensor_secondarySMIApp8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Front/arm/qccamfrontsensor_secondarySMIApp8994.sys |
| qccamfrontsensor_secondarySMIApp8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Front/arm64/qccamfrontsensor_secondarySMIApp8994.sys |
| qccamfrontsensor_secondarysmiapp8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Front/qccamfrontsensor_secondarysmiapp8994.arm.cat |
| qccamfrontsensor_secondarysmiapp8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Front/qccamfrontsensor_secondarysmiapp8994.arm64.cat |
| qccamfrontsensor_secondarySMIApp8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Front/qccamfrontsensor_secondarySMIApp8994.inf |
| qccamsensor_tertiarySMIApp8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Iris/arm/qccamsensor_tertiarySMIApp8994.sys |
| qccamsensor_tertiarySMIApp8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Iris/arm64/qccamsensor_tertiarySMIApp8994.sys |
| qccamsensor_tertiarysmiapp8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Iris/qccamsensor_tertiarysmiapp8994.arm.cat |
| qccamsensor_tertiarysmiapp8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Iris/qccamsensor_tertiarysmiapp8994.arm64.cat |
| qccamsensor_tertiarySMIApp8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Iris/qccamsensor_tertiarySMIApp8994.inf |
| qccamrearsensor_primarySMIApp8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Rear/arm/qccamrearsensor_primarySMIApp8994.sys |
| qccamrearsensor_primarySMIApp8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Rear/arm64/qccamrearsensor_primarySMIApp8994.sys |
| qccamrearsensor_primarysmiapp8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Rear/qccamrearsensor_primarysmiapp8994.arm.cat |
| qccamrearsensor_primarysmiapp8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Rear/qccamrearsensor_primarysmiapp8994.arm64.cat |
| qccamrearsensor_primarySMIApp8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Sensors/Rear/qccamrearsensor_primarySMIApp8994.inf |
| icaros_cam_esp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Thermal/arm/icaros_cam_esp.sys |
| icaros_cam_esp_thermal.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Thermal/arm/icaros_cam_esp_thermal.sys |
| icaros_cam_esp.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Thermal/arm64/icaros_cam_esp.sys |
| icaros_cam_esp_thermal.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Thermal/arm64/icaros_cam_esp_thermal.sys |
| icaros_cam_esp.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Thermal/icaros_cam_esp.arm.cat |
| icaros_cam_esp.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Thermal/icaros_cam_esp.arm64.cat |
| icaros_cam_esp.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Thermal/icaros_cam_esp.inf |
| icaros_cam_esp_thermal.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Thermal/icaros_cam_esp_thermal.arm.cat |
| icaros_cam_esp_thermal.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Thermal/icaros_cam_esp_thermal.arm64.cat |
| icaros_cam_esp_thermal.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/Thermal/icaros_cam_esp_thermal.inf |
| qccamavs8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/VideoStream/arm/qccamavs8994.sys |
| qccamavs8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/VideoStream/arm64/qccamavs8994.sys |
| qccamavs.wp638994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/VideoStream/qccamavs.wp638994.inf |
| qccamavs8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/VideoStream/qccamavs8994.arm.cat |
| qccamavs8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.CAMERA.MMO_8994/Drivers/Camera/VideoStream/qccamavs8994.arm64.cat |
| HARDWARE.CAMERA.MMO_8994.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/HARDWARE.CAMERA.MMO_8994.json |

### Sensors — Original FFU (11)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| hall_kmd.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | hall_kmd.sys |
| qchwnhaptics8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qchwnhaptics8994.sys |
| AlsPrxAlphamon.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/AlsPrxAlphamon.dll |
| SensorsCx.dll.mui | x86 | Multilingual resource | umdf/en-US/SensorsCx.dll.mui |
| SensorsHid.dll.mui | x86 | Multilingual resource | umdf/en-US/SensorsHid.dll.mui |
| FusionV2.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/FusionV2.dll |
| LumiaPedometerDriver.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/LumiaPedometerDriver.dll |
| qcSensors8994.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/qcSensors8994.dll |
| SensorsCx.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/SensorsCx.dll |
| SensorsHid.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/SensorsHid.dll |
| wpsensorsclx.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | wpsensorsclx.sys |

### Sensors — WOA downloaded (37)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| cityman_alsprxalphamon.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Sensors/cityman_alsprxalphamon.arm.cat |
| cityman_alsprxalphamon.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Sensors/cityman_alsprxalphamon.arm64.cat |
| cityman_alsprxalphamon.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Drivers/Sensors/cityman_alsprxalphamon.inf |
| alsprxalphamon.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/alsprxalphamon.arm.cat |
| alsprxalphamon.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/alsprxalphamon.arm64.cat |
| AlsPrxAlphamon.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/AlsPrxAlphamon.inf |
| AlsPrxAlphamon.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/AlsPrxAlphamon.dll |
| hall_kmd.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/hall_kmd.sys |
| LumiaPedometerDriver.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/LumiaPedometerDriver.dll |
| LumiaSensorAlgorithmControl.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/LumiaSensorAlgorithmControl.dll |
| qcSensor1UM8994.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/qcSensor1UM8994.dll |
| qcSensors8994.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/qcSensors8994.dll |
| AlsPrxAlphamon.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/AlsPrxAlphamon.dll |
| hall_kmd.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/hall_kmd.sys |
| LumiaPedometerDriver.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/LumiaPedometerDriver.dll |
| LumiaSensorAlgorithmControl.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/LumiaSensorAlgorithmControl.dll |
| qcSensor1UM8994.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/qcSensor1UM8994.dll |
| qcSensors8994.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/qcSensors8994.dll |
| hall_kmd.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/hall_kmd.arm.cat |
| hall_kmd.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/hall_kmd.arm64.cat |
| hall_kmd.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/hall_kmd.inf |
| lumiapedometerdriver.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/lumiapedometerdriver.arm.cat |
| lumiapedometerdriver.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/lumiapedometerdriver.arm64.cat |
| LumiaPedometerDriver.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/LumiaPedometerDriver.inf |
| qcsensors8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/qcsensors8994.arm.cat |
| qcsensors8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/qcsensors8994.arm64.cat |
| qcSensors8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/qcSensors8994.inf |
| qchwnhaptics8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/VibrationMotor/arm/qchwnhaptics8994.sys |
| qchwnhaptics8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/VibrationMotor/arm64/qchwnhaptics8994.sys |
| qchwnhaptics8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/VibrationMotor/qchwnhaptics8994.arm.cat |
| qchwnhaptics8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/VibrationMotor/qchwnhaptics8994.arm64.cat |
| qchwnhaptics8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/VibrationMotor/qchwnhaptics8994.inf |
| MobileHapticsService.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/arm/MobileHapticsService.exe |
| MobileHapticsService.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/arm64/MobileHapticsService.exe |
| mobilehapticsservice.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/mobilehapticsservice.arm.cat |
| mobilehapticsservice.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/mobilehapticsservice.arm64.cat |
| MobileHapticsService.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/MobileHapticsService.inf |

### Input/HID/Touch — Original FFU (34)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| buttonconverter.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | buttonconverter.sys |
| hidbth.sys.mui | x86 | Multilingual resource | en-US/hidbth.sys.mui |
| hidclass.sys.mui | x86 | Multilingual resource | en-US/hidclass.sys.mui |
| hidi2c.sys.mui | x86 | Multilingual resource | en-US/hidi2c.sys.mui |
| kbdclass.sys.mui | x86 | Multilingual resource | en-US/kbdclass.sys.mui |
| kbdhid.sys.mui | x86 | Multilingual resource | en-US/kbdhid.sys.mui |
| mouclass.sys.mui | x86 | Multilingual resource | en-US/mouclass.sys.mui |
| mouhid.sys.mui | x86 | Multilingual resource | en-US/mouhid.sys.mui |
| mshidkmdf.sys.mui | x86 | Multilingual resource | en-US/mshidkmdf.sys.mui |
| mshidumdf.sys.mui | x86 | Multilingual resource | en-US/mshidumdf.sys.mui |
| hidbth.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | hidbth.sys |
| hidclass.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | hidclass.sys |
| hidi2c.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | hidi2c.sys |
| hidinterrupt.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | hidinterrupt.sys |
| HidMessageBroker_G1.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HidMessageBroker_G1.sys |
| HidMessageBroker_G2.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HidMessageBroker_G2.sys |
| HidMessageBroker_G3.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HidMessageBroker_G3.sys |
| HidMessageBroker_G4.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HidMessageBroker_G4.sys |
| hidparse.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | hidparse.sys |
| hidusb.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | hidusb.sys |
| kbdclass.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | kbdclass.sys |
| KbdClassWP.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | KbdClassWP.sys |
| kbdhid.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | kbdhid.sys |
| mouclass.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | mouclass.sys |
| mouhid.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | mouhid.sys |
| mshidkmdf.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | mshidkmdf.sys |
| mshidumdf.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | mshidumdf.sys |
| SynapticsTouch.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | SynapticsTouch.sys |
| TchHID.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | TchHID.sys |
| touch_power.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | touch_power.sys |
| HidBthLE.dll.mui | x86 | Multilingual resource | umdf/en-US/HidBthLE.dll.mui |
| hidscanner.dll.mui | x86 | Multilingual resource | umdf/en-US/hidscanner.dll.mui |
| HidBthLE.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/HidBthLE.dll |
| hidscanner.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/hidscanner.dll |

### Input/HID/Touch — WOA downloaded (34)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| cityman_synapticstouch.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Touch/cityman_synapticstouch.arm.cat |
| cityman_synapticstouch.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Touch/cityman_synapticstouch.arm64.cat |
| cityman_SynapticsTouch.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Drivers/Touch/cityman_SynapticsTouch.inf |
| SynapticsTouch.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/arm/SynapticsTouch.sys |
| SynapticsTouch.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/arm64/SynapticsTouch.sys |
| synapticshid01.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticshid01.arm.cat |
| synapticshid01.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticshid01.arm64.cat |
| SynapticsHid01.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/SynapticsHid01.inf |
| synapticshid02.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticshid02.arm.cat |
| synapticshid02.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticshid02.arm64.cat |
| SynapticsHid02.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/SynapticsHid02.inf |
| synapticshid03.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticshid03.arm.cat |
| synapticshid03.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticshid03.arm64.cat |
| SynapticsHid03.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/SynapticsHid03.inf |
| synapticshid04.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticshid04.arm.cat |
| synapticshid04.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticshid04.arm64.cat |
| SynapticsHid04.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/SynapticsHid04.inf |
| synapticssettings.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticssettings.arm.cat |
| synapticssettings.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticssettings.arm64.cat |
| SynapticsSettings.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/SynapticsSettings.inf |
| synapticstouch.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticstouch.arm.cat |
| synapticstouch.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/synapticstouch.arm64.cat |
| SynapticsTouch.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10/SynapticsTouch.inf |
| HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/HARDWARE.INPUT.SYNAPTICS_RMI4_F12_WIN10.json |
| gripdethid01.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/gripdethid01.arm.cat |
| gripdethid01.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/gripdethid01.arm64.cat |
| gripdethid01.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/gripdethid01.inf |
| touch_power.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO_MINIMAL/Touch/arm/touch_power.sys |
| touch_power.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO_MINIMAL/Touch/arm64/touch_power.sys |
| touch_power.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO_MINIMAL/Touch/touch_power.arm.cat |
| touch_power.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO_MINIMAL/Touch/touch_power.arm64.cat |
| touch_power.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO_MINIMAL/Touch/touch_power.inf |
| KbdPenCharging.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/KbdPenCharging.wav |
| KbdPenDisconnect.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/KbdPenDisconnect.wav |

### Display/Graphics — Original FFU (12)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| BasicDisplay.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | BasicDisplay.sys |
| BasicRender.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | BasicRender.sys |
| ColorData.bin | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | ColorData.bin |
| dxgkrnl.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | dxgkrnl.sys |
| dxgmms1.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | dxgmms1.sys |
| dxgmms2.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | dxgmms2.sys |
| gpuenergydrv.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | gpuenergydrv.sys |
| MiraDispKmd.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | MiraDispKmd.sys |
| monitor.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | monitor.sys |
| oempanel.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | oempanel.sys |
| oempanel_etw.dll | ARM32 | User-mode driver/library (DLL) | oempanel_etw.dll |
| MiraDisp.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/MiraDisp.dll |

### Display/Graphics — WOA downloaded (36)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| cityman_oempanel.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Graphics/OEMPANEL/cityman_oempanel.arm.cat |
| cityman_oempanel.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Graphics/OEMPANEL/cityman_oempanel.arm64.cat |
| cityman_oempanel.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Drivers/Graphics/OEMPANEL/cityman_oempanel.inf |
| cityman_monitor.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN_DESKTOP/cityman_monitor.arm.cat |
| cityman_monitor.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN_DESKTOP/cityman_monitor.arm64.cat |
| cityman_monitor.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN_DESKTOP/cityman_monitor.inf |
| mmographicssetup.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Scripts/mmographicssetup.arm.cat |
| mmographicssetup.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Scripts/mmographicssetup.arm64.cat |
| mmographicssetup.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Scripts/mmographicssetup.inf |
| zMMOGraphicsOOBE.cmd | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment script/signature artifact | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Scripts/zMMOGraphicsOOBE.cmd |
| ColorData.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Source/Graphics/ColorData.bin |
| oempanel.arm.cat_ | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Source/Graphics/oempanel.arm.cat_ |
| oempanel.arm.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Source/Graphics/oempanel.arm.sys |
| oempanel.arm64.cat_ | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Source/Graphics/oempanel.arm64.cat_ |
| oempanel.arm64.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Source/Graphics/oempanel.arm64.sys |
| oempanel.inf_ | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest (compressed/renamed; not parsed as INF) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Source/Graphics/oempanel.inf_ |
| oempanel_etw.arm.dll | ARM32 | User-mode driver/library (DLL) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Source/Graphics/oempanel_etw.arm.dll |
| oempanel_etw.arm64.dll | ARM64 | User-mode driver/library (DLL) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Source/Graphics/oempanel_etw.arm64.dll |
| GRAPHICS.SOC_QC899X.MMO_DESKTOP.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/GRAPHICS.SOC_QC899X.MMO_DESKTOP.json |
| DisplayEngine.offset | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/E660EA85-058E-4b55-A54B-F02F83A24707DisplayEngine/DisplayEngine.offset |
| DisplayEngineOffset.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/E660EA85-058E-4b55-A54B-F02F83A24707DisplayEngine/DisplayEngineOffset.raw |
| DisplayEngineOffset.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/E660EA85-058E-4b55-A54B-F02F83A24707DisplayEngine/DisplayEngineOffset.raw.txt |
| oempanelextension.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/oempanelextension.arm64.cat |
| oempanelextension.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/oempanelextension.inf |
| displaydock.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Settings/displaydock.arm.cat |
| displaydock.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Settings/displaydock.arm64.cat |
| displaydock.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Settings/displaydock.inf |
| displaydockflyout.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Tools/Dock/displaydockflyout.arm.cat |
| displaydockflyout.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Tools/Dock/displaydockflyout.arm64.cat |
| DisplayDockFlyout.exe | x86 | Executable/tool | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Tools/Dock/DisplayDockFlyout.exe |
| displaydockflyout.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Tools/Dock/displaydockflyout.inf |
| Advanced.icm | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/Advanced.icm |
| Cool.icm | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/Cool.icm |
| Night light.icm | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/Night light.icm |
| Standard.icm | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/Standard.icm |
| Vivid.icm | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/Vivid.icm |

### Audio — Original FFU (10)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| AudioDriverExtension.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | AudioDriverExtension.sys |
| drmk.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | drmk.sys |
| drmkaud.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | drmkaud.sys |
| portcls.sys.mui | x86 | Multilingual resource | en-US/portcls.sys.mui |
| USBAUDIO.sys.mui | x86 | Multilingual resource | en-US/USBAUDIO.sys.mui |
| portcls.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | portcls.sys |
| qcaud8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcaud8994.sys |
| qcauddev8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcauddev8994.sys |
| qcslimbus8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcslimbus8994.sys |
| USBAUDIO.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | USBAUDIO.sys |

### Audio — WOA downloaded (187)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| cityman_qcaud8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/AUD/cityman_qcaud8994.arm.cat |
| cityman_qcaud8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/AUD/cityman_qcaud8994.arm64.cat |
| cityman_qcaud8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/AUD/cityman_qcaud8994.inf |
| cityman_qcauddev8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/AUDDEV/cityman_qcauddev8994.arm.cat |
| cityman_qcauddev8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/AUDDEV/cityman_qcauddev8994.arm64.cat |
| cityman_qcauddev_wp8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/AUDDEV/cityman_qcauddev_wp8994.inf |
| AudioResourceConstraints_8994.xml | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/ResourceConstraints/AudioResourceConstraints_8994.xml |
| qcaudresconst8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/ResourceConstraints/qcaudresconst8994.arm.cat |
| qcaudresconst8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/ResourceConstraints/qcaudresconst8994.arm64.cat |
| qcaudresconst8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/ResourceConstraints/qcaudresconst8994.inf |
| qcslimbus8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/SLIMBUS/arm/qcslimbus8994.sys |
| qcslimbus8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/SLIMBUS/arm64/qcslimbus8994.sys |
| qcslimbus8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/SLIMBUS/qcslimbus8994.arm.cat |
| qcslimbus8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/SLIMBUS/qcslimbus8994.arm64.cat |
| qcslimbus8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/SLIMBUS/qcslimbus8994.inf |
| AudioDriverExtension.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/AudioExtension/AudioDriverExtension.sys |
| audioextension.cat | ARM32 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/AudioExtension/audioextension.cat |
| audioextension.inf | ARM32 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/AudioExtension/audioextension.inf |
| qcauddev8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Device/arm/qcauddev8994.sys |
| qcauddev8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Device/arm64/qcauddev8994.sys |
| qcauddev8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Device/qcauddev8994.arm.cat |
| qcauddev8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Device/qcauddev8994.arm64.cat |
| qcauddev_wp8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Device/qcauddev_wp8994.inf |
| qcaud8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Wave/arm/qcaud8994.sys |
| qcaud8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Wave/arm64/qcaud8994.sys |
| qcaud8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Wave/qcaud8994.arm.cat |
| qcaud8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Wave/qcaud8994.arm64.cat |
| qcaud8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Wave/qcaud8994.inf |
| audiocoreext.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/audiocoreext.arm.cat |
| audiocoreext.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/audiocoreext.arm64.cat |
| AudioCoreExt.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/AudioCoreExt.inf |
| 1400hz_384ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/1400hz_384ms.wav |
| 1800hz_500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/1800hz_500ms.wav |
| 400Hz+25Hz_400ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400Hz+25Hz_400ms.wav |
| 400Hz+450Hz_384ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400Hz+450Hz_384ms.wav |
| 400Hz+450Hz_400ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400Hz+450Hz_400ms.wav |
| 400hz_1000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400hz_1000ms.wav |
| 400hz_200ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400hz_200ms.wav |
| 400hz_300ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400hz_300ms.wav |
| 400hz_375ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400hz_375ms.wav |
| 400hz_384ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400hz_384ms.wav |
| 400hz_500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400hz_500ms.wav |
| 400hz_600ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400hz_600ms.wav |
| 400hz_750ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400hz_750ms.wav |
| 400Hzx20Hz_1000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400Hzx20Hz_1000ms.wav |
| 400Hzx24Hz_500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400Hzx24Hz_500ms.wav |
| 400Hzx33Hz_400ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/400Hzx33Hz_400ms.wav |
| 420hz_1000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/420hz_1000ms.wav |
| 420hz_400ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/420hz_400ms.wav |
| 420Hzx40Hz_1000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/420Hzx40Hz_1000ms.wav |
| 420Hzx40Hz_150ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/420Hzx40Hz_150ms.wav |
| 420Hzx40Hz_500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/420Hzx40Hz_500ms.wav |
| 425hz_1000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_1000ms.wav |
| 425hz_1000ms_170ms_425hz_330ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_1000ms_170ms_425hz_330ms.wav |
| 425hz_100ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_100ms.wav |
| 425hz_1200ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_1200ms.wav |
| 425hz_1250ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_1250ms.wav |
| 425hz_1500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_1500ms.wav |
| 425hz_150ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_150ms.wav |
| 425hz_1700ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_1700ms.wav |
| 425hz_180ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_180ms.wav |
| 425hz_180ms_200ms_425hz_200ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_180ms_200ms_425hz_200ms.wav |
| 425hz_200ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_200ms.wav |
| 425hz_250ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_250ms.wav |
| 425hz_300ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_300ms.wav |
| 425hz_320ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_320ms.wav |
| 425hz_330ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_330ms.wav |
| 425hz_350ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_350ms.wav |
| 425hz_375ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_375ms.wav |
| 425hz_400ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_400ms.wav |
| 425hz_400ms_100ms_425hz_250ms_100ms_425hz_150ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_400ms_100ms_425hz_250ms_100ms_425hz_150ms.wav |
| 425hz_40ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_40ms.wav |
| 425hz_500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_500ms.wav |
| 425hz_670ms_3000ms_425hz_1500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_670ms_3000ms_425hz_1500ms.wav |
| 425hz_750ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_750ms.wav |
| 425hz_800ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425hz_800ms.wav |
| 425Hzx50Hz_1000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425Hzx50Hz_1000ms.wav |
| 425Hzx50Hz_2000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/425Hzx50Hz_2000ms.wav |
| 440Hz+480Hz_400ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/440Hz+480Hz_400ms.wav |
| 440hz_100ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/440hz_100ms.wav |
| 440hz_1700ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/440hz_1700ms.wav |
| 440hz_1710ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/440hz_1710ms.wav |
| 440hz_200ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/440hz_200ms.wav |
| 440hz_300ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/440hz_300ms.wav |
| 440hz_500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/440hz_500ms.wav |
| 450hz_1000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/450hz_1000ms.wav |
| 450hz_1200ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/450hz_1200ms.wav |
| 450hz_150ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/450hz_150ms.wav |
| 450hz_200ms_300ms_450hz_700ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/450hz_200ms_300ms_450hz_700ms.wav |
| 450hz_3000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/450hz_3000ms.wav |
| 450hz_330ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/450hz_330ms.wav |
| 450hz_350ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/450hz_350ms.wav |
| 480Hz+620Hz_500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/480Hz+620Hz_500ms.wav |
| 480Hz+62Hz_500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/480Hz+62Hz_500ms.wav |
| 480hz_2000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/480hz_2000ms.wav |
| 480hz_500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/480hz_500ms.wav |
| 523hz_1500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/523hz_1500ms.wav |
| AccessDoBeep.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/AccessDoBeep.wav |
| AccessDownSiren.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/AccessDownSiren.wav |
| AccessHighBeep.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/AccessHighBeep.wav |
| AccessKeyClick.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/AccessKeyClick.wav |
| AccessLowBeep.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/AccessLowBeep.wav |
| AccessUpSiren.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/AccessUpSiren.wav |
| AchievementNotifyPopup.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/AchievementNotifyPopup.wav |
| Alarm-01.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alarm-01.wma |
| Alarm-02.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alarm-02.wma |
| Alarm-03.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alarm-03.wma |
| Alarm-04.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alarm-04.wma |
| Alarm-05.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alarm-05.wma |
| Alarm-06.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alarm-06.wma |
| Alarm-07.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alarm-07.wma |
| Alarm-08.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alarm-08.wma |
| Alarm-09.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alarm-09.wma |
| Alarm-10.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alarm-10.wma |
| Alert-01.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alert-01.wma |
| Alert_find_phone.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Alert_find_phone.wma |
| AlertCharging.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/AlertCharging.wav |
| BootUp.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/BootUp.wav |
| Busy.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Busy.wav |
| Busy_400Hz_375ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Busy_400Hz_375ms.wav |
| Busy_425Hz_330ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Busy_425Hz_330ms.wav |
| Busy_425Hz_375ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Busy_425Hz_375ms.wav |
| Busy_425Hz_480ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Busy_425Hz_480ms.wav |
| Busy_450Hz_170ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Busy_450Hz_170ms.wav |
| BusyCDMA.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/BusyCDMA.wav |
| CalendarReminder.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/CalendarReminder.wav |
| Calldrop.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Calldrop.wav |
| Callwait.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Callwait.wav |
| CMAS.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/CMAS.wma |
| Congestion.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Congestion.wav |
| CopyPaste.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/CopyPaste.wav |
| Default.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Default.wav |
| DeviceConnect.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/DeviceConnect.wav |
| DeviceConnectionError.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/DeviceConnectionError.wav |
| DeviceDisconnect.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/DeviceDisconnect.wav |
| dtmf0.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmf0.wav |
| dtmf1.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmf1.wav |
| dtmf2.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmf2.wav |
| dtmf3.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmf3.wav |
| dtmf4.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmf4.wav |
| dtmf5.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmf5.wav |
| dtmf6.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmf6.wav |
| dtmf7.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmf7.wav |
| dtmf8.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmf8.wav |
| dtmf9.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmf9.wav |
| dtmfast.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmfast.wav |
| dtmfpd.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/dtmfpd.wav |
| DwellCommit.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/DwellCommit.wav |
| DwellHover.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/DwellHover.wav |
| HWandSW.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/HWandSW.wav |
| HWLock.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/HWLock.wav |
| ImeAddToDictionary.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/ImeAddToDictionary.wav |
| ImeBluebirdOOV.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/ImeBluebirdOOV.wav |
| ImeSelectCandidate.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/ImeSelectCandidate.wav |
| InCallBuzz.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/InCallBuzz.wma |
| LAT.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/LAT.wma |
| lock.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/lock.wav |
| LowCriticalBatteryAlert.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/LowCriticalBatteryAlert.wav |
| MessageNudge.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/MessageNudge.wav |
| NewMessageNotification.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/NewMessageNotification.wav |
| NotificationMail.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/NotificationMail.wav |
| NotificationToast.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/NotificationToast.wav |
| PingRing.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/PingRing.wav |
| Pip.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Pip.wav |
| Remind.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Remind.wma |
| Reorder.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Reorder.wav |
| Ring01.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Ring01.wma |
| ringback.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/ringback.wav |
| Ringback_400Hz+450Hz.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Ringback_400Hz+450Hz.wav |
| Ringback_400Hzx25Hz.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Ringback_400Hzx25Hz.wav |
| Ringback_425Hz_1000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Ringback_425Hz_1000ms.wav |
| Ringback_425Hz_1500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Ringback_425Hz_1500ms.wav |
| Ringback_425Hzx25Hz.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Ringback_425Hzx25Hz.wav |
| Ringback_440Hz+480Hz_2000ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Ringback_440Hz+480Hz_2000ms.wav |
| Ringback_440Hz_1500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Ringback_440Hz_1500ms.wav |
| Ringback_450Hz_1500ms.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/Ringback_450Hz_1500ms.wav |
| unlock.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/unlock.wav |
| UserAccountControl.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/UserAccountControl.wav |
| WifiCallDrop.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/WifiCallDrop.wav |
| WiFiConnected.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/WiFiConnected.wav |
| WiFiDisconnected.wav | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/WiFiDisconnected.wav |
| audioclassfader.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/audioclassfader.dll |
| AudioRtgClient.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/AudioRtgClient.dll |
| PhoneAudio.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/PhoneAudio.dll |
| audioclassfader.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/audioclassfader.dll |
| AudioRtgClient.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/AudioRtgClient.dll |
| PhoneAudio.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/PhoneAudio.dll |

### Wi-Fi — Original FFU (9)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| bdwlan30.bin | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | bdwlan30.bin |
| nwifi.sys.mui | x86 | Multilingual resource | en-US/nwifi.sys.mui |
| nwifi.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | nwifi.sys |
| qcwlan8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcwlan8994.sys |
| qwlan30.bin | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | qwlan30.bin |
| vwifibus.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | vwifibus.sys |
| vwififlt.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | vwififlt.sys |
| vwifimp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | vwifimp.sys |
| WdiWiFi.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | WdiWiFi.sys |

### Wi-Fi — WOA downloaded (18)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| bdwlan30.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/WLAN/bdwlan30.bin |
| cityman_qcwlan8994extdrv.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/WLAN/cityman_qcwlan8994extdrv.arm.cat |
| cityman_qcwlan8994extdrv.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/WLAN/cityman_qcwlan8994extdrv.arm64.cat |
| cityman_qcwlan_extdrv8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Drivers/WLAN/cityman_qcwlan_extdrv8994.inf |
| qwlan30.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/WLAN/qwlan30.bin |
| qcwlanextension8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcwlanextension8994.arm.cat |
| qcwlanextension8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcwlanextension8994.arm64.cat |
| qcwlanextension8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcwlanextension8994.inf |
| qcwifinotifiersrvc8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/WLAN/arm/qcwifinotifiersrvc8994.dll |
| qcwifinotifiersrvc8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/WLAN/arm64/qcwifinotifiersrvc8994.dll |
| qcwifinotifiersrvc8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/WLAN/qcwifinotifiersrvc8994.arm.cat |
| qcwifinotifiersrvc8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/WLAN/qcwifinotifiersrvc8994.arm64.cat |
| qcwifinotifiersrvc8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Services/WLAN/qcwifinotifiersrvc8994.inf |
| qcwlan8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/WLAN/arm/qcwlan8994.sys |
| qcwlan8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/WLAN/arm64/qcwlan8994.sys |
| qcwlan8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/WLAN/qcwlan8994.arm.cat |
| qcwlan8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/WLAN/qcwlan8994.arm64.cat |
| qcwlan8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/WLAN/qcwlan8994.inf |

### Bluetooth — Original FFU (19)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| BthA2DP.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | BthA2DP.sys |
| bthenum.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | bthenum.sys |
| bthl2cap.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | bthl2cap.sys |
| BthLEEnum.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | BthLEEnum.sys |
| BthMini.SYS | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | BthMini.SYS |
| bthpan.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | bthpan.sys |
| bthport.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | bthport.sys |
| BTHUSB.SYS | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | BTHUSB.SYS |
| BthA2DP.sys.mui | x86 | Multilingual resource | en-US/BthA2DP.sys.mui |
| bthenum.sys.mui | x86 | Multilingual resource | en-US/bthenum.sys.mui |
| bthl2cap.sys.mui | x86 | Multilingual resource | en-US/bthl2cap.sys.mui |
| BthLEEnum.sys.mui | x86 | Multilingual resource | en-US/BthLEEnum.sys.mui |
| BthMini.SYS.mui | x86 | Multilingual resource | en-US/BthMini.SYS.mui |
| bthpan.sys.mui | x86 | Multilingual resource | en-US/bthpan.sys.mui |
| bthport.sys.mui | x86 | Multilingual resource | en-US/bthport.sys.mui |
| BTHUSB.SYS.mui | x86 | Multilingual resource | en-US/BTHUSB.SYS.mui |
| rfcomm.sys.mui | x86 | Multilingual resource | en-US/rfcomm.sys.mui |
| qcbtuart8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcbtuart8994.sys |
| rfcomm.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | rfcomm.sys |

### Bluetooth — WOA downloaded (9)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| Bluetooth_cal_8994.acdb | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/ACSP/Bluetooth_cal_8994.acdb |
| cityman_qcbtuart8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Bluetooth/cityman_qcbtuart8994.arm.cat |
| cityman_qcbtuart8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Bluetooth/cityman_qcbtuart8994.arm64.cat |
| cityman_qcbtuart8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Drivers/Bluetooth/cityman_qcbtuart8994.inf |
| qcbtuart8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Bluetooth/UART/arm/qcbtuart8994.sys |
| qcbtuart8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Bluetooth/UART/arm64/qcbtuart8994.sys |
| qcbtuart8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Bluetooth/UART/qcbtuart8994.arm.cat |
| qcbtuart8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Bluetooth/UART/qcbtuart8994.arm64.cat |
| qcbtuart8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Bluetooth/UART/qcbtuart8994.inf |

### Cellular/Modem — Original FFU (16)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| cellmux.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | cellmux.sys |
| cellnetmon.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | cellnetmon.sys |
| cellusermodeinterconnect.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | cellusermodeinterconnect.sys |
| msril.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | msril.sys |
| qcadsprpc8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcadsprpc8994.sys |
| qcipcrouter8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcipcrouter8994.sys |
| QCLteCoexMgr8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | QCLteCoexMgr8994.sys |
| qcmbb8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcmbb8994.sys |
| qcmbbuio.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcmbbuio.sys |
| qcqmux8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcqmux8994.sys |
| qcremoteat8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcremoteat8994.sys |
| qcremotefs8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcremotefs8994.sys |
| qcrevrmnet.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcrevrmnet.sys |
| qcrmnetbridge8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcrmnetbridge8994.sys |
| QcUsbFnSsFilter8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | QcUsbFnSsFilter8994.sys |
| QcXhciFilter8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | QcXhciFilter8994.sys |

### Cellular/Modem — WOA downloaded (134)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| SUPPORT.DESKTOP.MOBILE_RIL.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/SUPPORT.DESKTOP.MOBILE_RIL.json |
| SUPPORT.DESKTOP.MOBILE_RIL_EXTRAS.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/SUPPORT.DESKTOP.MOBILE_RIL_EXTRAS.json |
| RilServiceActivation.exe | ARM32 | Executable/tool | OEM.SOC_QC899X.MMO/Source/Libraries/arm/RilServiceActivation.exe |
| RilServiceActivation.exe | ARM64 | Executable/tool | OEM.SOC_QC899X.MMO/Source/Libraries/arm64/RilServiceActivation.exe |
| rilserviceactivation.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Libraries/rilserviceactivation.arm.cat |
| rilserviceactivation.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Libraries/rilserviceactivation.arm64.cat |
| RilServiceActivation.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Libraries/RilServiceActivation.inf |
| qcadsprpc8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/RPC/arm/qcadsprpc8994.sys |
| qcadsprpc8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/RPC/arm64/qcadsprpc8994.sys |
| qcadsprpc8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/RPC/qcadsprpc8994.arm.cat |
| qcadsprpc8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/RPC/qcadsprpc8994.arm64.cat |
| qcadsprpc8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Audio/RPC/qcadsprpc8994.inf |
| QcLteCoexMgr8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/LteCoexistanceManager/arm/QcLteCoexMgr8994.sys |
| QcLteCoexMgr8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/LteCoexistanceManager/arm64/QcLteCoexMgr8994.sys |
| qcltecoexmgr8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/LteCoexistanceManager/qcltecoexmgr8994.arm.cat |
| qcltecoexmgr8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/LteCoexistanceManager/qcltecoexmgr8994.arm64.cat |
| qcltecoexmgr8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/LteCoexistanceManager/qcltecoexmgr8994.inf |
| qcmbbuio.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/NdisProtocolIO/arm/qcmbbuio.sys |
| qcmbbuio.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/NdisProtocolIO/arm64/qcmbbuio.sys |
| qcmbbuio.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/NdisProtocolIO/qcmbbuio.inf |
| qcmbbuio8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/NdisProtocolIO/qcmbbuio8994.arm.cat |
| qcmbbuio8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/NdisProtocolIO/qcmbbuio8994.arm64.cat |
| qcremoteat8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RemoteAT/arm/qcremoteat8994.sys |
| qcremoteat8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RemoteAT/arm64/qcremoteat8994.sys |
| qcremoteat8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RemoteAT/qcremoteat8994.arm.cat |
| qcremoteat8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RemoteAT/qcremoteat8994.arm64.cat |
| qcremoteat8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RemoteAT/qcremoteat8994.inf |
| qcremotefs8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RemoteFS/arm/qcremotefs8994.sys |
| qcremotefs8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RemoteFS/arm64/qcremotefs8994.sys |
| qcremotefs8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RemoteFS/qcremotefs8994.arm.cat |
| qcremotefs8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RemoteFS/qcremotefs8994.arm64.cat |
| qcremotefs_wp8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RemoteFS/qcremotefs_wp8994.inf |
| qcrevrmnet.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RevRmNet/arm/qcrevrmnet.sys |
| qcrevrmnet.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RevRmNet/arm64/qcrevrmnet.sys |
| qcrevrmnet.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RevRmNet/qcrevrmnet.inf |
| revrmnet8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RevRmNet/revrmnet8994.arm.cat |
| revrmnet8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RevRmNet/revrmnet8994.arm64.cat |
| qcrmnetbridge8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RmNetBridge/arm/qcrmnetbridge8994.sys |
| qcrmnetbridge8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RmNetBridge/arm64/qcrmnetbridge8994.sys |
| qcrmnetbridge8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RmNetBridge/qcrmnetbridge8994.arm.cat |
| qcrmnetbridge8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RmNetBridge/qcrmnetbridge8994.arm64.cat |
| qcrmnetbridge8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/RmNetBridge/qcrmnetbridge8994.inf |
| qcmbbnull.cat_ | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/arm/qcmbbnull.cat_ |
| qcmbbnull.inf_ | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest (compressed/renamed; not parsed as INF) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/arm/qcmbbnull.inf_ |
| qcmbbnull.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/arm/qcmbbnull.sys |
| qcmbbnull.cat_ | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/arm64/qcmbbnull.cat_ |
| qcmbbnull.inf_ | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest (compressed/renamed; not parsed as INF) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/arm64/qcmbbnull.inf_ |
| qcmbbnull.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/arm64/qcmbbnull.sys |
| QcUsbFnSsFilter8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/arm/QcUsbFnSsFilter8994.sys |
| QcUsbFnSsFilter8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/arm64/QcUsbFnSsFilter8994.sys |
| qcusbfnssfilter8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/qcusbfnssfilter8994.arm.cat |
| qcusbfnssfilter8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/qcusbfnssfilter8994.arm64.cat |
| QcUsbFnSsFilter8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/QcUsbFnSsFilter8994.inf |
| QcXhciFilter8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBHost/arm/QcXhciFilter8994.sys |
| QcXhciFilter8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBHost/arm64/QcXhciFilter8994.sys |
| qcxhcifilter8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBHost/qcxhcifilter8994.arm.cat |
| qcxhcifilter8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBHost/qcxhcifilter8994.arm64.cat |
| qcxhcifilter8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBHost/qcxhcifilter8994.inf |
| qcadsprpcextension8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcadsprpcextension8994.arm.cat |
| qcadsprpcextension8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcadsprpcextension8994.arm64.cat |
| qcadsprpcextension8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcadsprpcextension8994.inf |
| qcremoteatextension8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcremoteatextension8994.arm.cat |
| qcremoteatextension8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcremoteatextension8994.arm64.cat |
| qcremoteatextension8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcremoteatextension8994.inf |
| qcwmril_mbb_ext8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcwmril_mbb_ext8994.arm.cat |
| qcwmril_mbb_ext8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcwmril_mbb_ext8994.arm64.cat |
| qcWMRil_mbb_ext8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcWMRil_mbb_ext8994.inf |
| qcwmrilextension8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcwmrilextension8994.arm.cat |
| qcwmrilextension8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcwmrilextension8994.arm64.cat |
| qcwmrilextension8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcwmrilextension8994.inf |
| WMRil.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm/WMRil.dll |
| WMRil.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm64/WMRil.dll |
| qcimssink_mbb_ext8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcimssink_mbb_ext8994.arm.cat |
| qcimssink_mbb_ext8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcimssink_mbb_ext8994.arm64.cat |
| qcimssink_mbb_ext8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcimssink_mbb_ext8994.inf |
| qcimssrc_mbb_ext8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcimssrc_mbb_ext8994.arm.cat |
| qcimssrc_mbb_ext8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcimssrc_mbb_ext8994.arm64.cat |
| qcimssrc_mbb_ext8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcimssrc_mbb_ext8994.inf |
| qcwmril8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcwmril8994.arm.cat |
| qcwmril8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcwmril8994.arm64.cat |
| qcWMRil8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcWMRil8994.inf |
| libadsprpc.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Audio/arm/libadsprpc.dll |
| libadsprpc.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Audio/arm64/libadsprpc.dll |
| libadsprpc.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Audio/libadsprpc.arm.cat |
| libadsprpc.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Audio/libadsprpc.arm64.cat |
| libadsprpc.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Services/Audio/libadsprpc.inf |
| qcremoteatsrvc8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm/qcremoteatsrvc8994.dll |
| qcremoteatsrvc8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm64/qcremoteatsrvc8994.dll |
| qcremoteatsrvc8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcremoteatsrvc8994.arm.cat |
| qcremoteatsrvc8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcremoteatsrvc8994.arm64.cat |
| qcremoteatsrvc8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcremoteatsrvc8994.inf |
| qcqcrcspressvc_mbb_ext8994.arm.cat | ARM32 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/RCS/qcqcrcspressvc_mbb_ext8994.arm.cat |
| qcqcrcspressvc_mbb_ext8994.arm64.cat | ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/RCS/qcqcrcspressvc_mbb_ext8994.arm64.cat |
| QcRCSPresSvc_mbb_ext8994.inf.tmp | Unknown (non-PE) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.BASE/Source/Services/RCS/QcRCSPresSvc_mbb_ext8994.inf.tmp |
| qcipcrouter8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm/qcipcrouter8994.sys |
| qcipcrouter8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm64/qcipcrouter8994.sys |
| qcipcrouter8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/qcipcrouter8994.arm.cat |
| qcipcrouter8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/qcipcrouter8994.arm64.cat |
| qcipcrouter_WP8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/qcipcrouter_WP8994.inf |
| qcqmux8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/Qmux/arm/qcqmux8994.sys |
| qcqmux8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/Qmux/arm64/qcqmux8994.sys |
| qcqmux8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/Qmux/qcqmux8994.arm.cat |
| qcqmux8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/Qmux/qcqmux8994.arm64.cat |
| qcqmux_WP8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/Qmux/qcqmux_WP8994.inf |
| rilproxy.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Services/GPS/rilproxy.dll |
| qcmbb.wp8994.inf_ | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest (compressed/renamed; not parsed as INF) | PLATFORM.SOC_QC899X.MMO_DESKTOP/Source/Drivers/Cellular/MBB/qcmbb.wp8994.inf_ |
| qcmbb8994.arm.cat_ | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO_DESKTOP/Source/Drivers/Cellular/MBB/qcmbb8994.arm.cat_ |
| qcmbb8994.arm.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO_DESKTOP/Source/Drivers/Cellular/MBB/qcmbb8994.arm.sys |
| qcmbb8994.arm64.cat_ | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO_DESKTOP/Source/Drivers/Cellular/MBB/qcmbb8994.arm64.cat_ |
| qcmbb8994.arm64.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO_DESKTOP/Source/Drivers/Cellular/MBB/qcmbb8994.arm64.sys |
| cellmux.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | SUPPORT.DESKTOP.MOBILE_RIL/EMB/arm/cellmux.sys |
| cellnetmon.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | SUPPORT.DESKTOP.MOBILE_RIL/EMB/arm/cellnetmon.sys |
| cellusermodeinterconnect.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | SUPPORT.DESKTOP.MOBILE_RIL/EMB/arm/cellusermodeinterconnect.sys |
| msril.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | SUPPORT.DESKTOP.MOBILE_RIL/EMB/arm/msril.sys |
| cellmux.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | SUPPORT.DESKTOP.MOBILE_RIL/EMB/arm64/cellmux.sys |
| cellnetmon.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | SUPPORT.DESKTOP.MOBILE_RIL/EMB/arm64/cellnetmon.sys |
| cellusermodeinterconnect.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | SUPPORT.DESKTOP.MOBILE_RIL/EMB/arm64/cellusermodeinterconnect.sys |
| msril.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | SUPPORT.DESKTOP.MOBILE_RIL/EMB/arm64/msril.sys |
| CellConfigCsp.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/CellConfigCsp.dll |
| NetCellcoreSMSProviderResources.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/NetCellcoreSMSProviderResources.dll |
| RILAdaptationService.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/RILAdaptationService.exe |
| Windows.Phone.Cellular.Rcs.ProxyStub.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/Windows.Phone.Cellular.Rcs.ProxyStub.dll |
| Windows.Phone.Cellular.RcsPresence.ProxyStub.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/Windows.Phone.Cellular.RcsPresence.ProxyStub.dll |
| Windows.Phone.Cellular.VideoTelephony.ProxyStub.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/Windows.Phone.Cellular.VideoTelephony.ProxyStub.dll |
| CellConfigCsp.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/CellConfigCsp.dll |
| CellularAPI.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/CellularAPI.dll |
| ihvrilproxy.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/ihvrilproxy.dll |
| NetCellcoreSMSProviderResources.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/NetCellcoreSMSProviderResources.dll |
| RILAdaptationService.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/RILAdaptationService.exe |
| rilproxy.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/rilproxy.dll |
| Windows.Phone.Cellular.Rcs.ProxyStub.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/Windows.Phone.Cellular.Rcs.ProxyStub.dll |
| Windows.Phone.Cellular.RcsPresence.ProxyStub.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/Windows.Phone.Cellular.RcsPresence.ProxyStub.dll |
| Windows.Phone.Cellular.VideoTelephony.ProxyStub.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/Windows.Phone.Cellular.VideoTelephony.ProxyStub.dll |
| QxdmFilter.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/QxdmFilter.bin |

### NFC — Original FFU (4)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| NfcCx.dll.mui | x86 | Multilingual resource | umdf/en-US/NfcCx.dll.mui |
| MsNfcI2c547.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/MsNfcI2c547.dll |
| NfcCx.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/NfcCx.dll |
| NfcDriverAdapter.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/NfcDriverAdapter.dll |

### NFC — WOA downloaded (8)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| MSNfcI2C547.1803.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/NFC/MSNfcI2C547.1803.dll |
| MSNfcI2C547.1809.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/NFC/MSNfcI2C547.1809.dll |
| MSNfcI2C547.1903.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/NFC/MSNfcI2C547.1903.dll |
| MSNfcI2C547.arm.rs2.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/NFC/MSNfcI2C547.arm.rs2.dll |
| NfcInRange.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/NfcInRange.wma |
| NfcPaymentFail.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/NfcPaymentFail.wma |
| NfcPaymentSuccess.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/NfcPaymentSuccess.wma |
| NfcTransactionComplete.wma | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_RIL/AudioCoreExt/Sounds/NfcTransactionComplete.wma |

### USB — Original FFU (33)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| ucx01000.sys.mui | x86 | Multilingual resource | en-US/ucx01000.sys.mui |
| usbehci.sys.mui | x86 | Multilingual resource | en-US/usbehci.sys.mui |
| usbhub.sys.mui | x86 | Multilingual resource | en-US/usbhub.sys.mui |
| USBHUB3.SYS.mui | x86 | Multilingual resource | en-US/USBHUB3.SYS.mui |
| usbport.sys.mui | x86 | Multilingual resource | en-US/usbport.sys.mui |
| USBSTOR.SYS.mui | x86 | Multilingual resource | en-US/USBSTOR.SYS.mui |
| USBXHCI.SYS.mui | x86 | Multilingual resource | en-US/USBXHCI.SYS.mui |
| genericusbfn.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | genericusbfn.sys |
| GenericUsbFnClass.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | GenericUsbFnClass.sys |
| qcusbfnss8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcusbfnss8994.sys |
| typecmux.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | typecmux.sys |
| UcmCx.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | UcmCx.sys |
| Ucx01000.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | Ucx01000.sys |
| ufnserialclass.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ufnserialclass.sys |
| UfnVidStream.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | UfnVidStream.sys |
| ufxchipidea.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ufxchipidea.sys |
| ufxsynopsys.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ufxsynopsys.sys |
| UcmCx.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/UcmCx.dll |
| urschipidea.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | urschipidea.sys |
| urscx01000.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | urscx01000.sys |
| urssynopsys.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | urssynopsys.sys |
| usbccgp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | usbccgp.sys |
| usbd.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | usbd.sys |
| usbehci.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | usbehci.sys |
| usbfnchipidea.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | usbfnchipidea.sys |
| usbfnclx.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | usbfnclx.sys |
| usbhub.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | usbhub.sys |
| USBHUB3.SYS | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | USBHUB3.SYS |
| usbport.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | usbport.sys |
| usbser.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | usbser.sys |
| USBSTOR.SYS | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | USBSTOR.SYS |
| USBXHCI.SYS | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | USBXHCI.SYS |
| winusb.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | winusb.sys |

### USB — WOA downloaded (25)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| typeccontroller.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.USB.MMO_USBC/Controller/typeccontroller.arm.cat |
| typeccontroller.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.USB.MMO_USBC/Controller/typeccontroller.arm64.cat |
| typeccontroller.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.USB.MMO_USBC/Controller/typeccontroller.inf |
| typecmux.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.USB.MMO_USBC/MUX/arm/typecmux.sys |
| TypeCMux.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.USB.MMO_USBC/MUX/arm64/TypeCMux.sys |
| typecmux.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.USB.MMO_USBC/MUX/typecmux.arm.cat |
| typecmux.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.USB.MMO_USBC/MUX/typecmux.arm64.cat |
| TypeCMux.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.USB.MMO_USBC/MUX/TypeCMux.inf |
| HARDWARE.USB.MMO_USBC.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/HARDWARE.USB.MMO_USBC.json |
| genericusbfnclass.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/USBFn/arm/genericusbfnclass.sys |
| genericusbfnclass.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/USBFn/arm64/genericusbfnclass.sys |
| genericusbfnclass.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/USBFn/genericusbfnclass.arm.cat |
| genericusbfnclass.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/USBFn/genericusbfnclass.arm64.cat |
| genericusbfnclass.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/USBFn/genericusbfnclass.inf |
| qcusbfnss8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/arm/qcusbfnss8994.sys |
| ufnserialclass.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/arm/ufnserialclass.sys |
| qcusbfnss8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/arm64/qcusbfnss8994.sys |
| ufnserialclass.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/arm64/ufnserialclass.sys |
| QcUsbFn8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/QcUsbFn8994.inf |
| qcusbfnss8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/qcusbfnss8994.arm.cat |
| qcusbfnss8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/qcusbfnss8994.arm64.cat |
| ufnserialcomposite.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/ufnserialcomposite.inf |
| usbdefaults.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Settings/USBFn/usbdefaults.arm.cat |
| usbdefaults.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Settings/USBFn/usbdefaults.arm64.cat |
| usbdefaults.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Settings/USBFn/usbdefaults.inf |

### Storage — Original FFU (21)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| disk.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | disk.sys |
| Diskdump.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | Diskdump.sys |
| dumpfve.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | dumpfve.sys |
| dumpsdport.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | dumpsdport.sys |
| disk.sys.mui | x86 | Multilingual resource | en-US/disk.sys.mui |
| fvevol.sys.mui | x86 | Multilingual resource | en-US/fvevol.sys.mui |
| mountmgr.sys.mui | x86 | Multilingual resource | en-US/mountmgr.sys.mui |
| partmgr.sys.mui | x86 | Multilingual resource | en-US/partmgr.sys.mui |
| sdbus.sys.mui | x86 | Multilingual resource | en-US/sdbus.sys.mui |
| sdstor.sys.mui | x86 | Multilingual resource | en-US/sdstor.sys.mui |
| volmgr.sys.mui | x86 | Multilingual resource | en-US/volmgr.sys.mui |
| fvevol.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | fvevol.sys |
| minvol.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | minvol.sys |
| mountmgr.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | mountmgr.sys |
| partmgr.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | partmgr.sys |
| sdbus.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | sdbus.sys |
| sdport.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | sdport.sys |
| sdstor.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | sdstor.sys |
| storport.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | storport.sys |
| storufs.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | storufs.sys |
| volmgr.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | volmgr.sys |

### Storage — WOA downloaded (6)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| disablereservedstorage.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Settings/disablereservedstorage.arm.cat |
| disablereservedstorage.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Settings/disablereservedstorage.arm64.cat |
| disablereservedstorage.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Settings/disablereservedstorage.inf |
| MasterDatastore.xml | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/OSCustomizations/MasterDatastore.xml |
| MessagingStoreAccess.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/MessagingStoreAccess.dll |
| MessagingStoreAccess.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MessagingStoreAccess.dll |

### Power/Battery/PMIC — Original FFU (21)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| acpi.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | acpi.sys |
| acpiex.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | acpiex.sys |
| acpipagr.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | acpipagr.sys |
| acpitime.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | acpitime.sys |
| battc.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | battc.sys |
| battfltr.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | battfltr.sys |
| CmBatt.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | CmBatt.sys |
| acpi.sys.mui | x86 | Multilingual resource | en-US/acpi.sys.mui |
| battc.sys.mui | x86 | Multilingual resource | en-US/battc.sys.mui |
| pdc.sys.mui | x86 | Multilingual resource | en-US/pdc.sys.mui |
| fxppm.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | fxppm.sys |
| pdc.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | pdc.sys |
| qcbattminiclass8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcbattminiclass8994.sys |
| qcbattmngr8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcbattmngr8994.sys |
| QcBifBattAuth8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | QcBifBattAuth8994.sys |
| qcbifbattdrv8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcbifbattdrv8994.sys |
| qcpmic3p8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcpmic3p8994.sys |
| qcpmic8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcpmic8994.sys |
| qcpmicapps8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcpmicapps8994.sys |
| qcpmicgpio8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcpmicgpio8994.sys |
| qcspmi8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcspmi8994.sys |

### Power/Battery/PMIC — WOA downloaded (48)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| battery.png | Unknown (non-PE) | Media/application resource | Changelog/battery.png |
| cityman_qcbattmngr8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Battery/cityman_qcbattmngr8994.arm.cat |
| cityman_qcbattmngr8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Battery/cityman_qcbattmngr8994.arm64.cat |
| cityman_qcbattmngr8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Drivers/Battery/cityman_qcbattmngr8994.inf |
| qcpmic3p8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm/qcpmic3p8994.sys |
| qcpmic8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm/qcpmic8994.sys |
| qcpmicapps8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm/qcpmicapps8994.sys |
| qcpmicgpio8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm/qcpmicgpio8994.sys |
| qcpmic3p8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm64/qcpmic3p8994.sys |
| qcpmic8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm64/qcpmic8994.sys |
| qcpmicapps8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm64/qcpmicapps8994.sys |
| qcpmicgpio8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/arm64/qcpmicgpio8994.sys |
| qcpmic3p8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmic3p8994.arm.cat |
| qcpmic3p8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmic3p8994.arm64.cat |
| qcpmic3p8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmic3p8994.inf |
| qcpmic8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmic8994.arm.cat |
| qcpmic8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmic8994.arm64.cat |
| qcpmic8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmic8994.inf |
| qcpmicapps8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmicapps8994.arm.cat |
| qcpmicapps8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmicapps8994.arm64.cat |
| qcpmicapps8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmicapps8994.inf |
| qcpmicgpio8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmicgpio8994.arm.cat |
| qcpmicgpio8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmicgpio8994.arm64.cat |
| qcpmicgpio8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/PMIC/qcpmicgpio8994.inf |
| qcspmi8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPMI/arm/qcspmi8994.sys |
| qcspmi8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPMI/arm64/qcspmi8994.sys |
| qcspmi8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPMI/qcspmi8994.arm.cat |
| qcspmi8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPMI/qcspmi8994.arm64.cat |
| qcspmi8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPMI/qcspmi8994.inf |
| qcbifbattdrv8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/BifBattery/arm/qcbifbattdrv8994.sys |
| qcbifbattdrv8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/BifBattery/arm64/qcbifbattdrv8994.sys |
| qcbifbattdrv8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/BifBattery/qcbifbattdrv8994.arm.cat |
| qcbifbattdrv8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/BifBattery/qcbifbattdrv8994.arm64.cat |
| qcbifbattdrv8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/BifBattery/qcbifbattdrv8994.inf |
| qcbifbattauth8994.cat | ARM32 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/BifBatteryAuthentication/qcbifbattauth8994.cat |
| QcBifBattAuth8994.inf | ARM32 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/BifBatteryAuthentication/QcBifBattAuth8994.inf |
| QcBifBattAuth8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/BifBatteryAuthentication/QcBifBattAuth8994.sys |
| qcbattmngr8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/Manager/arm/qcbattmngr8994.sys |
| qcbattmngr8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/Manager/arm64/qcbattmngr8994.sys |
| qcbattmngr8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/Manager/qcbattmngr8994.arm.cat |
| qcbattmngr8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/Manager/qcbattmngr8994.arm64.cat |
| qcbattmngr8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/Manager/qcbattmngr8994.inf |
| qcbattminiclass8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/Miniclass/arm/qcbattminiclass8994.sys |
| qcbattminiclass8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/Miniclass/arm64/qcbattminiclass8994.sys |
| qcbattminiclass8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/Miniclass/qcbattminiclass8994.arm.cat |
| qcbattminiclass8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/Miniclass/qcbattminiclass8994.arm64.cat |
| qcbattminiclass8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/Miniclass/qcbattminiclass8994.inf |
| QxdmPower.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/QxdmPower.bin |

### Security/Trusted Execution — Original FFU (18)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| appid.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | appid.sys |
| cng.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | cng.sys |
| cnghwassist.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | cnghwassist.sys |
| tpm.sys.mui | x86 | Multilingual resource | en-US/tpm.sys.mui |
| filecrypt.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | filecrypt.sys |
| ksecdd.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ksecdd.sys |
| KSecExt.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | KSecExt.sys |
| ksecpkg.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ksecpkg.sys |
| mmo_sec_driver.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | mmo_sec_driver.sys |
| Origa2Auth.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | Origa2Auth.sys |
| qcbcryptcipherkm8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcbcryptcipherkm8994.sys |
| SecMgr.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | SecMgr.sys |
| tbs.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | tbs.sys |
| tpm.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | tpm.sys |
| idtsec.dll.mui | x86 | Multilingual resource | umdf/en-US/idtsec.dll.mui |
| idtsec.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/idtsec.dll |
| WindowsTrustedRT.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | WindowsTrustedRT.sys |
| WindowsTrustedRTProxy.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | WindowsTrustedRTProxy.sys |

### Security/Trusted Execution — WOA downloaded (358)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| 0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BScsiBus/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BSEC2.1.pe32 |
| 0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BScsiBus/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BSEC2.1.pe32.txt |
| 0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BScsiBus/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BSEC3.ui |
| 058f0796-85a9-4cfa-8b84-04bd0d218ddbSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/058f0796-85a9-4cfa-8b84-04bd0d218ddbPCIExpressConfiguratorDxe/058f0796-85a9-4cfa-8b84-04bd0d218ddbSEC1.1.dpx |
| 058f0796-85a9-4cfa-8b84-04bd0d218ddbSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/058f0796-85a9-4cfa-8b84-04bd0d218ddbPCIExpressConfiguratorDxe/058f0796-85a9-4cfa-8b84-04bd0d218ddbSEC1.1.dpx.txt |
| 058f0796-85a9-4cfa-8b84-04bd0d218ddbSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/058f0796-85a9-4cfa-8b84-04bd0d218ddbPCIExpressConfiguratorDxe/058f0796-85a9-4cfa-8b84-04bd0d218ddbSEC2.1.pe32 |
| 058f0796-85a9-4cfa-8b84-04bd0d218ddbSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/058f0796-85a9-4cfa-8b84-04bd0d218ddbPCIExpressConfiguratorDxe/058f0796-85a9-4cfa-8b84-04bd0d218ddbSEC2.1.pe32.txt |
| 058f0796-85a9-4cfa-8b84-04bd0d218ddbSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/058f0796-85a9-4cfa-8b84-04bd0d218ddbPCIExpressConfiguratorDxe/058f0796-85a9-4cfa-8b84-04bd0d218ddbSEC3.ui |
| 0A66E322-3740-4cce-AD62-BD172CECCA35SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/0A66E322-3740-4cce-AD62-BD172CECCA35ScsiDisk/0A66E322-3740-4cce-AD62-BD172CECCA35SEC2.1.pe32 |
| 0A66E322-3740-4cce-AD62-BD172CECCA35SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/0A66E322-3740-4cce-AD62-BD172CECCA35ScsiDisk/0A66E322-3740-4cce-AD62-BD172CECCA35SEC2.1.pe32.txt |
| 0A66E322-3740-4cce-AD62-BD172CECCA35SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/0A66E322-3740-4cce-AD62-BD172CECCA35ScsiDisk/0A66E322-3740-4cce-AD62-BD172CECCA35SEC3.ui |
| 16036A73-E8EF-46D0-953C-9B8E96527D13SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/16036A73-E8EF-46D0-953C-9B8E96527D13Reset/16036A73-E8EF-46D0-953C-9B8E96527D13SEC1.1.dpx |
| 16036A73-E8EF-46D0-953C-9B8E96527D13SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/16036A73-E8EF-46D0-953C-9B8E96527D13Reset/16036A73-E8EF-46D0-953C-9B8E96527D13SEC1.1.dpx.txt |
| 16036A73-E8EF-46D0-953C-9B8E96527D13SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/16036A73-E8EF-46D0-953C-9B8E96527D13Reset/16036A73-E8EF-46D0-953C-9B8E96527D13SEC2.1.pe32 |
| 16036A73-E8EF-46D0-953C-9B8E96527D13SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/16036A73-E8EF-46D0-953C-9B8E96527D13Reset/16036A73-E8EF-46D0-953C-9B8E96527D13SEC2.1.pe32.txt |
| 16036A73-E8EF-46D0-953C-9B8E96527D13SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/16036A73-E8EF-46D0-953C-9B8E96527D13Reset/16036A73-E8EF-46D0-953C-9B8E96527D13SEC3.ui |
| 1FA1F39E-FEFF-4aae-BD7B-38A070A3B609SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609PartitionDxe/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609SEC2.1.pe32 |
| 1FA1F39E-FEFF-4aae-BD7B-38A070A3B609SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609PartitionDxe/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609SEC2.1.pe32.txt |
| 1FA1F39E-FEFF-4aae-BD7B-38A070A3B609SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609PartitionDxe/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609SEC3.ui |
| 30aa890e-af4b-4c90-a421-19d1d845d687SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/30aa890e-af4b-4c90-a421-19d1d845d687RuntimeMemoryConfigDxe/30aa890e-af4b-4c90-a421-19d1d845d687SEC1.1.dpx |
| 30aa890e-af4b-4c90-a421-19d1d845d687SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/30aa890e-af4b-4c90-a421-19d1d845d687RuntimeMemoryConfigDxe/30aa890e-af4b-4c90-a421-19d1d845d687SEC1.1.dpx.txt |
| 30aa890e-af4b-4c90-a421-19d1d845d687SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/30aa890e-af4b-4c90-a421-19d1d845d687RuntimeMemoryConfigDxe/30aa890e-af4b-4c90-a421-19d1d845d687SEC2.1.pe32 |
| 30aa890e-af4b-4c90-a421-19d1d845d687SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/30aa890e-af4b-4c90-a421-19d1d845d687RuntimeMemoryConfigDxe/30aa890e-af4b-4c90-a421-19d1d845d687SEC2.1.pe32.txt |
| 30aa890e-af4b-4c90-a421-19d1d845d687SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/30aa890e-af4b-4c90-a421-19d1d845d687RuntimeMemoryConfigDxe/30aa890e-af4b-4c90-a421-19d1d845d687SEC3.ui |
| 348C4D62-BFBD-4882-9ECE-C80BB1C4783BSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/348C4D62-BFBD-4882-9ECE-C80BB1C4783BHiiDatabase/348C4D62-BFBD-4882-9ECE-C80BB1C4783BSEC1.1.dpx |
| 348C4D62-BFBD-4882-9ECE-C80BB1C4783BSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/348C4D62-BFBD-4882-9ECE-C80BB1C4783BHiiDatabase/348C4D62-BFBD-4882-9ECE-C80BB1C4783BSEC1.1.dpx.txt |
| 348C4D62-BFBD-4882-9ECE-C80BB1C4783BSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/348C4D62-BFBD-4882-9ECE-C80BB1C4783BHiiDatabase/348C4D62-BFBD-4882-9ECE-C80BB1C4783BSEC2.1.pe32 |
| 348C4D62-BFBD-4882-9ECE-C80BB1C4783BSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/348C4D62-BFBD-4882-9ECE-C80BB1C4783BHiiDatabase/348C4D62-BFBD-4882-9ECE-C80BB1C4783BSEC2.1.pe32.txt |
| 348C4D62-BFBD-4882-9ECE-C80BB1C4783BSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/348C4D62-BFBD-4882-9ECE-C80BB1C4783BHiiDatabase/348C4D62-BFBD-4882-9ECE-C80BB1C4783BSEC3.ui |
| 36BCBC50-2FD8-42D8-9A52-F215BC158A1BSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSsbiDxe/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSEC1.1.dpx |
| 36BCBC50-2FD8-42D8-9A52-F215BC158A1BSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSsbiDxe/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSEC1.1.dpx.txt |
| 36BCBC50-2FD8-42D8-9A52-F215BC158A1BSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSsbiDxe/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSEC2.1.pe32 |
| 36BCBC50-2FD8-42D8-9A52-F215BC158A1BSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSsbiDxe/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSEC2.1.pe32.txt |
| 36BCBC50-2FD8-42D8-9A52-F215BC158A1BSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSsbiDxe/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSEC3.ui |
| 39A24CF8-411E-48EB-8BEA-3ED07327F400SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/39A24CF8-411E-48EB-8BEA-3ED07327F400GenericKeypadDeviceDxe/39A24CF8-411E-48EB-8BEA-3ED07327F400SEC1.1.dpx |
| 39A24CF8-411E-48EB-8BEA-3ED07327F400SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/39A24CF8-411E-48EB-8BEA-3ED07327F400GenericKeypadDeviceDxe/39A24CF8-411E-48EB-8BEA-3ED07327F400SEC1.1.dpx.txt |
| 39A24CF8-411E-48EB-8BEA-3ED07327F400SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/39A24CF8-411E-48EB-8BEA-3ED07327F400GenericKeypadDeviceDxe/39A24CF8-411E-48EB-8BEA-3ED07327F400SEC2.1.pe32 |
| 39A24CF8-411E-48EB-8BEA-3ED07327F400SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/39A24CF8-411E-48EB-8BEA-3ED07327F400GenericKeypadDeviceDxe/39A24CF8-411E-48EB-8BEA-3ED07327F400SEC2.1.pe32.txt |
| 39A24CF8-411E-48EB-8BEA-3ED07327F400SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/39A24CF8-411E-48EB-8BEA-3ED07327F400GenericKeypadDeviceDxe/39A24CF8-411E-48EB-8BEA-3ED07327F400SEC3.ui |
| 3A732816-39DF-4AB8-963C-E9D93D42F025SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/3A732816-39DF-4AB8-963C-E9D93D42F025GpioTlmmInterruptDxe/3A732816-39DF-4AB8-963C-E9D93D42F025SEC1.1.dpx |
| 3A732816-39DF-4AB8-963C-E9D93D42F025SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/3A732816-39DF-4AB8-963C-E9D93D42F025GpioTlmmInterruptDxe/3A732816-39DF-4AB8-963C-E9D93D42F025SEC1.1.dpx.txt |
| 3A732816-39DF-4AB8-963C-E9D93D42F025SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/3A732816-39DF-4AB8-963C-E9D93D42F025GpioTlmmInterruptDxe/3A732816-39DF-4AB8-963C-E9D93D42F025SEC2.1.pe32 |
| 3A732816-39DF-4AB8-963C-E9D93D42F025SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/3A732816-39DF-4AB8-963C-E9D93D42F025GpioTlmmInterruptDxe/3A732816-39DF-4AB8-963C-E9D93D42F025SEC2.1.pe32.txt |
| 3A732816-39DF-4AB8-963C-E9D93D42F025SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/3A732816-39DF-4AB8-963C-E9D93D42F025GpioTlmmInterruptDxe/3A732816-39DF-4AB8-963C-E9D93D42F025SEC3.ui |
| 3EBA1869-45CA-41E1-AD6B-40BA8012A538SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/3EBA1869-45CA-41E1-AD6B-40BA8012A538ClockDxe/3EBA1869-45CA-41E1-AD6B-40BA8012A538SEC1.1.dpx |
| 3EBA1869-45CA-41E1-AD6B-40BA8012A538SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/3EBA1869-45CA-41E1-AD6B-40BA8012A538ClockDxe/3EBA1869-45CA-41E1-AD6B-40BA8012A538SEC1.1.dpx.txt |
| 3EBA1869-45CA-41E1-AD6B-40BA8012A538SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/3EBA1869-45CA-41E1-AD6B-40BA8012A538ClockDxe/3EBA1869-45CA-41E1-AD6B-40BA8012A538SEC2.1.pe32 |
| 3EBA1869-45CA-41E1-AD6B-40BA8012A538SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/3EBA1869-45CA-41E1-AD6B-40BA8012A538ClockDxe/3EBA1869-45CA-41E1-AD6B-40BA8012A538SEC2.1.pe32.txt |
| 3EBA1869-45CA-41E1-AD6B-40BA8012A538SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/3EBA1869-45CA-41E1-AD6B-40BA8012A538ClockDxe/3EBA1869-45CA-41E1-AD6B-40BA8012A538SEC3.ui |
| 408edcec-cf6d-477c-a5a8-b4844e3de281SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/408edcec-cf6d-477c-a5a8-b4844e3de281ConSplitterDxe/408edcec-cf6d-477c-a5a8-b4844e3de281SEC2.1.pe32 |
| 408edcec-cf6d-477c-a5a8-b4844e3de281SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/408edcec-cf6d-477c-a5a8-b4844e3de281ConSplitterDxe/408edcec-cf6d-477c-a5a8-b4844e3de281SEC2.1.pe32.txt |
| 408edcec-cf6d-477c-a5a8-b4844e3de281SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/408edcec-cf6d-477c-a5a8-b4844e3de281ConSplitterDxe/408edcec-cf6d-477c-a5a8-b4844e3de281SEC3.ui |
| 42857F0A-13F2-4B21-8A23-53D3F714B840SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/42857F0A-13F2-4B21-8A23-53D3F714B840CapsuleRuntimeDxe/42857F0A-13F2-4B21-8A23-53D3F714B840SEC1.1.dpx |
| 42857F0A-13F2-4B21-8A23-53D3F714B840SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/42857F0A-13F2-4B21-8A23-53D3F714B840CapsuleRuntimeDxe/42857F0A-13F2-4B21-8A23-53D3F714B840SEC1.1.dpx.txt |
| 42857F0A-13F2-4B21-8A23-53D3F714B840SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/42857F0A-13F2-4B21-8A23-53D3F714B840CapsuleRuntimeDxe/42857F0A-13F2-4B21-8A23-53D3F714B840SEC2.1.pe32 |
| 42857F0A-13F2-4B21-8A23-53D3F714B840SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/42857F0A-13F2-4B21-8A23-53D3F714B840CapsuleRuntimeDxe/42857F0A-13F2-4B21-8A23-53D3F714B840SEC2.1.pe32.txt |
| 42857F0A-13F2-4B21-8A23-53D3F714B840SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/42857F0A-13F2-4B21-8A23-53D3F714B840CapsuleRuntimeDxe/42857F0A-13F2-4B21-8A23-53D3F714B840SEC3.ui |
| 462CAA21-7614-4503-836E-8AB6F4662331SEC1.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/462CAA21-7614-4503-836E-8AB6F4662331UiApp/462CAA21-7614-4503-836E-8AB6F4662331SEC1.ui |
| 462CAA21-7614-4503-836E-8AB6F4662331SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/462CAA21-7614-4503-836E-8AB6F4662331UiApp/462CAA21-7614-4503-836E-8AB6F4662331SEC2.1.pe32 |
| 462CAA21-7614-4503-836E-8AB6F4662331SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/462CAA21-7614-4503-836E-8AB6F4662331UiApp/462CAA21-7614-4503-836E-8AB6F4662331SEC2.1.pe32.txt |
| 463C9415-765B-4AE8-9B1A-AA5C6ECB2892SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/463C9415-765B-4AE8-9B1A-AA5C6ECB2892KeypadDxe/463C9415-765B-4AE8-9B1A-AA5C6ECB2892SEC2.1.pe32 |
| 463C9415-765B-4AE8-9B1A-AA5C6ECB2892SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/463C9415-765B-4AE8-9B1A-AA5C6ECB2892KeypadDxe/463C9415-765B-4AE8-9B1A-AA5C6ECB2892SEC2.1.pe32.txt |
| 463C9415-765B-4AE8-9B1A-AA5C6ECB2892SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/463C9415-765B-4AE8-9B1A-AA5C6ECB2892KeypadDxe/463C9415-765B-4AE8-9B1A-AA5C6ECB2892SEC3.ui |
| 480C5DE7-8A8A-4675-9EC1-38BB5257D923SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/480C5DE7-8A8A-4675-9EC1-38BB5257D923SpmiDxe/480C5DE7-8A8A-4675-9EC1-38BB5257D923SEC1.1.dpx |
| 480C5DE7-8A8A-4675-9EC1-38BB5257D923SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/480C5DE7-8A8A-4675-9EC1-38BB5257D923SpmiDxe/480C5DE7-8A8A-4675-9EC1-38BB5257D923SEC1.1.dpx.txt |
| 480C5DE7-8A8A-4675-9EC1-38BB5257D923SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/480C5DE7-8A8A-4675-9EC1-38BB5257D923SpmiDxe/480C5DE7-8A8A-4675-9EC1-38BB5257D923SEC2.1.pe32 |
| 480C5DE7-8A8A-4675-9EC1-38BB5257D923SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/480C5DE7-8A8A-4675-9EC1-38BB5257D923SpmiDxe/480C5DE7-8A8A-4675-9EC1-38BB5257D923SEC2.1.pe32.txt |
| 480C5DE7-8A8A-4675-9EC1-38BB5257D923SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/480C5DE7-8A8A-4675-9EC1-38BB5257D923SpmiDxe/480C5DE7-8A8A-4675-9EC1-38BB5257D923SEC3.ui |
| 4C6E0267-C77D-410D-8100-1495911A989DSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/4C6E0267-C77D-410D-8100-1495911A989DMetronomeDxe/4C6E0267-C77D-410D-8100-1495911A989DSEC1.1.dpx |
| 4C6E0267-C77D-410D-8100-1495911A989DSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/4C6E0267-C77D-410D-8100-1495911A989DMetronomeDxe/4C6E0267-C77D-410D-8100-1495911A989DSEC1.1.dpx.txt |
| 4C6E0267-C77D-410D-8100-1495911A989DSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/4C6E0267-C77D-410D-8100-1495911A989DMetronomeDxe/4C6E0267-C77D-410D-8100-1495911A989DSEC2.1.pe32 |
| 4C6E0267-C77D-410D-8100-1495911A989DSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/4C6E0267-C77D-410D-8100-1495911A989DMetronomeDxe/4C6E0267-C77D-410D-8100-1495911A989DSEC2.1.pe32.txt |
| 4C6E0267-C77D-410D-8100-1495911A989DSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/4C6E0267-C77D-410D-8100-1495911A989DMetronomeDxe/4C6E0267-C77D-410D-8100-1495911A989DSEC3.ui |
| 50A15B6F-E3A9-4192-9640-369CB367C4DESEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/50A15B6F-E3A9-4192-9640-369CB367C4DESmBiosTableDxe/50A15B6F-E3A9-4192-9640-369CB367C4DESEC1.1.dpx |
| 50A15B6F-E3A9-4192-9640-369CB367C4DESEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/50A15B6F-E3A9-4192-9640-369CB367C4DESmBiosTableDxe/50A15B6F-E3A9-4192-9640-369CB367C4DESEC1.1.dpx.txt |
| 50A15B6F-E3A9-4192-9640-369CB367C4DESEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/50A15B6F-E3A9-4192-9640-369CB367C4DESmBiosTableDxe/50A15B6F-E3A9-4192-9640-369CB367C4DESEC2.1.pe32 |
| 50A15B6F-E3A9-4192-9640-369CB367C4DESEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/50A15B6F-E3A9-4192-9640-369CB367C4DESmBiosTableDxe/50A15B6F-E3A9-4192-9640-369CB367C4DESEC2.1.pe32.txt |
| 50A15B6F-E3A9-4192-9640-369CB367C4DESEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/50A15B6F-E3A9-4192-9640-369CB367C4DESmBiosTableDxe/50A15B6F-E3A9-4192-9640-369CB367C4DESEC3.ui |
| 51ccf399-4fdf-4e55-a45b-e123f84d456aSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/51ccf399-4fdf-4e55-a45b-e123f84d456aConPlatformDxe/51ccf399-4fdf-4e55-a45b-e123f84d456aSEC2.1.pe32 |
| 51ccf399-4fdf-4e55-a45b-e123f84d456aSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/51ccf399-4fdf-4e55-a45b-e123f84d456aConPlatformDxe/51ccf399-4fdf-4e55-a45b-e123f84d456aSEC2.1.pe32.txt |
| 51ccf399-4fdf-4e55-a45b-e123f84d456aSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/51ccf399-4fdf-4e55-a45b-e123f84d456aConPlatformDxe/51ccf399-4fdf-4e55-a45b-e123f84d456aSEC3.ui |
| 56C743C0-499B-4734-9BE3-24ABFB1BB8E3SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/56C743C0-499B-4734-9BE3-24ABFB1BB8E3GpioTlmmDxe/56C743C0-499B-4734-9BE3-24ABFB1BB8E3SEC1.1.dpx |
| 56C743C0-499B-4734-9BE3-24ABFB1BB8E3SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/56C743C0-499B-4734-9BE3-24ABFB1BB8E3GpioTlmmDxe/56C743C0-499B-4734-9BE3-24ABFB1BB8E3SEC1.1.dpx.txt |
| 56C743C0-499B-4734-9BE3-24ABFB1BB8E3SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/56C743C0-499B-4734-9BE3-24ABFB1BB8E3GpioTlmmDxe/56C743C0-499B-4734-9BE3-24ABFB1BB8E3SEC2.1.pe32 |
| 56C743C0-499B-4734-9BE3-24ABFB1BB8E3SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/56C743C0-499B-4734-9BE3-24ABFB1BB8E3GpioTlmmDxe/56C743C0-499B-4734-9BE3-24ABFB1BB8E3SEC2.1.pe32.txt |
| 56C743C0-499B-4734-9BE3-24ABFB1BB8E3SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/56C743C0-499B-4734-9BE3-24ABFB1BB8E3GpioTlmmDxe/56C743C0-499B-4734-9BE3-24ABFB1BB8E3SEC3.ui |
| 5ADB020E-F758-4B04-A2F6-962E5F6BE4CBSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBI2cQupDxe/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBSEC1.1.dpx |
| 5ADB020E-F758-4B04-A2F6-962E5F6BE4CBSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBI2cQupDxe/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBSEC1.1.dpx.txt |
| 5ADB020E-F758-4B04-A2F6-962E5F6BE4CBSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBI2cQupDxe/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBSEC2.1.pe32 |
| 5ADB020E-F758-4B04-A2F6-962E5F6BE4CBSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBI2cQupDxe/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBSEC2.1.pe32.txt |
| 5ADB020E-F758-4B04-A2F6-962E5F6BE4CBSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBI2cQupDxe/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBSEC3.ui |
| 5af45c60-a0cd-4aab-b6f4-b1c07c347ad7SEC1.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/5af45c60-a0cd-4aab-b6f4-b1c07c347ad7FVMAIN/5af45c60-a0cd-4aab-b6f4-b1c07c347ad7SEC1.raw |
| 5af45c60-a0cd-4aab-b6f4-b1c07c347ad7SEC1.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/5af45c60-a0cd-4aab-b6f4-b1c07c347ad7FVMAIN/5af45c60-a0cd-4aab-b6f4-b1c07c347ad7SEC1.raw.txt |
| 5af45c60-a0cd-4aab-b6f4-b1c07c347ad7SEC2.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/5af45c60-a0cd-4aab-b6f4-b1c07c347ad7FVMAIN/5af45c60-a0cd-4aab-b6f4-b1c07c347ad7SEC2.ui |
| 5af45c60-a0cd-4aab-b6f4-b1c07c347ad8SEC1.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/5af45c60-a0cd-4aab-b6f4-b1c07c347ad8FVMAIN/5af45c60-a0cd-4aab-b6f4-b1c07c347ad8SEC1.raw |
| 5af45c60-a0cd-4aab-b6f4-b1c07c347ad8SEC1.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/5af45c60-a0cd-4aab-b6f4-b1c07c347ad8FVMAIN/5af45c60-a0cd-4aab-b6f4-b1c07c347ad8SEC1.raw.txt |
| 5af45c60-a0cd-4aab-b6f4-b1c07c347ad8SEC2.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/5af45c60-a0cd-4aab-b6f4-b1c07c347ad8FVMAIN/5af45c60-a0cd-4aab-b6f4-b1c07c347ad8SEC2.ui |
| 5fdf5e3c-6b70-4acc-8330-63a673924a46SEC1.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/5fdf5e3c-6b70-4acc-8330-63a673924a46FVMAIN/5fdf5e3c-6b70-4acc-8330-63a673924a46SEC1.raw |
| 5fdf5e3c-6b70-4acc-8330-63a673924a46SEC1.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/5fdf5e3c-6b70-4acc-8330-63a673924a46FVMAIN/5fdf5e3c-6b70-4acc-8330-63a673924a46SEC1.raw.txt |
| 5fdf5e3c-6b70-4acc-8330-63a673924a46SEC2.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/5fdf5e3c-6b70-4acc-8330-63a673924a46FVMAIN/5fdf5e3c-6b70-4acc-8330-63a673924a46SEC2.ui |
| 6914BF99-1BAB-4042-A266-B206374E0239SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/6914BF99-1BAB-4042-A266-B206374E0239BamDxe/6914BF99-1BAB-4042-A266-B206374E0239SEC1.1.dpx |
| 6914BF99-1BAB-4042-A266-B206374E0239SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6914BF99-1BAB-4042-A266-B206374E0239BamDxe/6914BF99-1BAB-4042-A266-B206374E0239SEC1.1.dpx.txt |
| 6914BF99-1BAB-4042-A266-B206374E0239SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/6914BF99-1BAB-4042-A266-B206374E0239BamDxe/6914BF99-1BAB-4042-A266-B206374E0239SEC2.1.pe32 |
| 6914BF99-1BAB-4042-A266-B206374E0239SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6914BF99-1BAB-4042-A266-B206374E0239BamDxe/6914BF99-1BAB-4042-A266-B206374E0239SEC2.1.pe32.txt |
| 6914BF99-1BAB-4042-A266-B206374E0239SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/6914BF99-1BAB-4042-A266-B206374E0239BamDxe/6914BF99-1BAB-4042-A266-B206374E0239SEC3.ui |
| 6AF42ED6-2B48-4433-8385-A5D400409254SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/6AF42ED6-2B48-4433-8385-A5D400409254BoardDxe/6AF42ED6-2B48-4433-8385-A5D400409254SEC1.1.dpx |
| 6AF42ED6-2B48-4433-8385-A5D400409254SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6AF42ED6-2B48-4433-8385-A5D400409254BoardDxe/6AF42ED6-2B48-4433-8385-A5D400409254SEC1.1.dpx.txt |
| 6AF42ED6-2B48-4433-8385-A5D400409254SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/6AF42ED6-2B48-4433-8385-A5D400409254BoardDxe/6AF42ED6-2B48-4433-8385-A5D400409254SEC2.1.pe32 |
| 6AF42ED6-2B48-4433-8385-A5D400409254SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6AF42ED6-2B48-4433-8385-A5D400409254BoardDxe/6AF42ED6-2B48-4433-8385-A5D400409254SEC2.1.pe32.txt |
| 6AF42ED6-2B48-4433-8385-A5D400409254SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/6AF42ED6-2B48-4433-8385-A5D400409254BoardDxe/6AF42ED6-2B48-4433-8385-A5D400409254SEC3.ui |
| 6B38F7B4-AD98-40e9-9093-ACA2B5A253C4SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4DiskIoDxe/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4SEC2.1.pe32 |
| 6B38F7B4-AD98-40e9-9093-ACA2B5A253C4SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4DiskIoDxe/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4SEC2.1.pe32.txt |
| 6B38F7B4-AD98-40e9-9093-ACA2B5A253C4SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4DiskIoDxe/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4SEC3.ui |
| 6D33944A-EC75-4855-A54D-809C75241F6CSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/6D33944A-EC75-4855-A54D-809C75241F6CBdsDxe/6D33944A-EC75-4855-A54D-809C75241F6CSEC1.1.dpx |
| 6D33944A-EC75-4855-A54D-809C75241F6CSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6D33944A-EC75-4855-A54D-809C75241F6CBdsDxe/6D33944A-EC75-4855-A54D-809C75241F6CSEC1.1.dpx.txt |
| 6D33944A-EC75-4855-A54D-809C75241F6CSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/6D33944A-EC75-4855-A54D-809C75241F6CBdsDxe/6D33944A-EC75-4855-A54D-809C75241F6CSEC2.1.pe32 |
| 6D33944A-EC75-4855-A54D-809C75241F6CSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6D33944A-EC75-4855-A54D-809C75241F6CBdsDxe/6D33944A-EC75-4855-A54D-809C75241F6CSEC2.1.pe32.txt |
| 6D33944A-EC75-4855-A54D-809C75241F6CSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/6D33944A-EC75-4855-A54D-809C75241F6CBdsDxe/6D33944A-EC75-4855-A54D-809C75241F6CSEC3.ui |
| 79E4A61C-ED73-4312-94FE-E3E7563362A9SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/79E4A61C-ED73-4312-94FE-E3E7563362A9PrintDxe/79E4A61C-ED73-4312-94FE-E3E7563362A9SEC1.1.dpx |
| 79E4A61C-ED73-4312-94FE-E3E7563362A9SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/79E4A61C-ED73-4312-94FE-E3E7563362A9PrintDxe/79E4A61C-ED73-4312-94FE-E3E7563362A9SEC1.1.dpx.txt |
| 79E4A61C-ED73-4312-94FE-E3E7563362A9SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/79E4A61C-ED73-4312-94FE-E3E7563362A9PrintDxe/79E4A61C-ED73-4312-94FE-E3E7563362A9SEC2.1.pe32 |
| 79E4A61C-ED73-4312-94FE-E3E7563362A9SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/79E4A61C-ED73-4312-94FE-E3E7563362A9PrintDxe/79E4A61C-ED73-4312-94FE-E3E7563362A9SEC2.1.pe32.txt |
| 79E4A61C-ED73-4312-94FE-E3E7563362A9SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/79E4A61C-ED73-4312-94FE-E3E7563362A9PrintDxe/79E4A61C-ED73-4312-94FE-E3E7563362A9SEC3.ui |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC1.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC1.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC1.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC1.raw.txt |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC10.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC10.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC10.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC10.raw.txt |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC11.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC11.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC11.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC11.raw.txt |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC12.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC12.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC12.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC12.raw.txt |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC13.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC13.ui |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC2.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC2.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC2.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC2.raw.txt |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC3.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC3.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC3.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC3.raw.txt |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC4.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC4.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC4.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC4.raw.txt |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC5.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC5.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC5.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC5.raw.txt |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC6.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC6.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC6.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC6.raw.txt |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC7.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC7.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC7.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC7.raw.txt |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC8.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC8.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC8.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC8.raw.txt |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC9.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC9.raw |
| 7E374E25-8E01-4FEE-87F2-390C23C606CDSEC9.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC9.raw.txt |
| 80CF7257-87AB-47f9-A3FE-D50B76D89541SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/80CF7257-87AB-47f9-A3FE-D50B76D89541PcdDxe/80CF7257-87AB-47f9-A3FE-D50B76D89541SEC1.1.dpx |
| 80CF7257-87AB-47f9-A3FE-D50B76D89541SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/80CF7257-87AB-47f9-A3FE-D50B76D89541PcdDxe/80CF7257-87AB-47f9-A3FE-D50B76D89541SEC1.1.dpx.txt |
| 80CF7257-87AB-47f9-A3FE-D50B76D89541SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/80CF7257-87AB-47f9-A3FE-D50B76D89541PcdDxe/80CF7257-87AB-47f9-A3FE-D50B76D89541SEC2.1.pe32 |
| 80CF7257-87AB-47f9-A3FE-D50B76D89541SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/80CF7257-87AB-47f9-A3FE-D50B76D89541PcdDxe/80CF7257-87AB-47f9-A3FE-D50B76D89541SEC2.1.pe32.txt |
| 80CF7257-87AB-47f9-A3FE-D50B76D89541SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/80CF7257-87AB-47f9-A3FE-D50B76D89541PcdDxe/80CF7257-87AB-47f9-A3FE-D50B76D89541SEC3.ui |
| DXEPcdDataBaseSec.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/80CF7257-87AB-47f9-A3FE-D50B76D89541PcdDxe/DXEPcdDataBaseSec.raw |
| DXEPcdDataBaseSec.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/80CF7257-87AB-47f9-A3FE-D50B76D89541PcdDxe/DXEPcdDataBaseSec.raw.txt |
| 826F75D7-0934-4B02-98B9-6FFD287CFE04SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/826F75D7-0934-4B02-98B9-6FFD287CFE04Pm8x41Dxe/826F75D7-0934-4B02-98B9-6FFD287CFE04SEC1.1.dpx |
| 826F75D7-0934-4B02-98B9-6FFD287CFE04SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/826F75D7-0934-4B02-98B9-6FFD287CFE04Pm8x41Dxe/826F75D7-0934-4B02-98B9-6FFD287CFE04SEC1.1.dpx.txt |
| 826F75D7-0934-4B02-98B9-6FFD287CFE04SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/826F75D7-0934-4B02-98B9-6FFD287CFE04Pm8x41Dxe/826F75D7-0934-4B02-98B9-6FFD287CFE04SEC2.1.pe32 |
| 826F75D7-0934-4B02-98B9-6FFD287CFE04SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/826F75D7-0934-4B02-98B9-6FFD287CFE04Pm8x41Dxe/826F75D7-0934-4B02-98B9-6FFD287CFE04SEC2.1.pe32.txt |
| 826F75D7-0934-4B02-98B9-6FFD287CFE04SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/826F75D7-0934-4B02-98B9-6FFD287CFE04Pm8x41Dxe/826F75D7-0934-4B02-98B9-6FFD287CFE04SEC3.ui |
| 891F2B63-4ED3-4305-A660-016D02810541SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/891F2B63-4ED3-4305-A660-016D02810541MMCHS/891F2B63-4ED3-4305-A660-016D02810541SEC1.1.dpx |
| 891F2B63-4ED3-4305-A660-016D02810541SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/891F2B63-4ED3-4305-A660-016D02810541MMCHS/891F2B63-4ED3-4305-A660-016D02810541SEC1.1.dpx.txt |
| 891F2B63-4ED3-4305-A660-016D02810541SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/891F2B63-4ED3-4305-A660-016D02810541MMCHS/891F2B63-4ED3-4305-A660-016D02810541SEC2.1.pe32 |
| 891F2B63-4ED3-4305-A660-016D02810541SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/891F2B63-4ED3-4305-A660-016D02810541MMCHS/891F2B63-4ED3-4305-A660-016D02810541SEC2.1.pe32.txt |
| 891F2B63-4ED3-4305-A660-016D02810541SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/891F2B63-4ED3-4305-A660-016D02810541MMCHS/891F2B63-4ED3-4305-A660-016D02810541SEC3.ui |
| 8AF09F13-44C5-96EC-1437-DD899CB5EE5DSEC1.1.te | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/8AF09F13-44C5-96EC-1437-DD899CB5EE5DSec/8AF09F13-44C5-96EC-1437-DD899CB5EE5DSEC1.1.te |
| 8AF09F13-44C5-96EC-1437-DD899CB5EE5DSEC1.1.te.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/8AF09F13-44C5-96EC-1437-DD899CB5EE5DSec/8AF09F13-44C5-96EC-1437-DD899CB5EE5DSEC1.1.te.txt |
| 93be6759-7d1a-4d69-986d-d78e54c9f930SEC1.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/93be6759-7d1a-4d69-986d-d78e54c9f930BootSplashApp/93be6759-7d1a-4d69-986d-d78e54c9f930SEC1.ui |
| 93be6759-7d1a-4d69-986d-d78e54c9f930SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/93be6759-7d1a-4d69-986d-d78e54c9f930BootSplashApp/93be6759-7d1a-4d69-986d-d78e54c9f930SEC2.1.pe32 |
| 93be6759-7d1a-4d69-986d-d78e54c9f930SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/93be6759-7d1a-4d69-986d-d78e54c9f930BootSplashApp/93be6759-7d1a-4d69-986d-d78e54c9f930SEC2.1.pe32.txt |
| 961578FE-B6B7-44c3-AF35-6BC705CD2B1FSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/961578FE-B6B7-44c3-AF35-6BC705CD2B1FFat/961578FE-B6B7-44c3-AF35-6BC705CD2B1FSEC2.1.pe32 |
| 961578FE-B6B7-44c3-AF35-6BC705CD2B1FSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/961578FE-B6B7-44c3-AF35-6BC705CD2B1FFat/961578FE-B6B7-44c3-AF35-6BC705CD2B1FSEC2.1.pe32.txt |
| 961578FE-B6B7-44c3-AF35-6BC705CD2B1FSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/961578FE-B6B7-44c3-AF35-6BC705CD2B1FFat/961578FE-B6B7-44c3-AF35-6BC705CD2B1FSEC3.ui |
| 9622E42C-8E38-4a08-9E8F-54F784652F6BSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/9622E42C-8E38-4a08-9E8F-54F784652F6BAcpiTableDxe/9622E42C-8E38-4a08-9E8F-54F784652F6BSEC1.1.dpx |
| 9622E42C-8E38-4a08-9E8F-54F784652F6BSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9622E42C-8E38-4a08-9E8F-54F784652F6BAcpiTableDxe/9622E42C-8E38-4a08-9E8F-54F784652F6BSEC1.1.dpx.txt |
| 9622E42C-8E38-4a08-9E8F-54F784652F6BSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/9622E42C-8E38-4a08-9E8F-54F784652F6BAcpiTableDxe/9622E42C-8E38-4a08-9E8F-54F784652F6BSEC2.1.pe32 |
| 9622E42C-8E38-4a08-9E8F-54F784652F6BSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9622E42C-8E38-4a08-9E8F-54F784652F6BAcpiTableDxe/9622E42C-8E38-4a08-9E8F-54F784652F6BSEC2.1.pe32.txt |
| 9622E42C-8E38-4a08-9E8F-54F784652F6BSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/9622E42C-8E38-4a08-9E8F-54F784652F6BAcpiTableDxe/9622E42C-8E38-4a08-9E8F-54F784652F6BSEC3.ui |
| 9B28C01F-29B8-4EB1-AD7F-80D6A775528BSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/9B28C01F-29B8-4EB1-AD7F-80D6A775528BRpmDxe/9B28C01F-29B8-4EB1-AD7F-80D6A775528BSEC1.1.dpx |
| 9B28C01F-29B8-4EB1-AD7F-80D6A775528BSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9B28C01F-29B8-4EB1-AD7F-80D6A775528BRpmDxe/9B28C01F-29B8-4EB1-AD7F-80D6A775528BSEC1.1.dpx.txt |
| 9B28C01F-29B8-4EB1-AD7F-80D6A775528BSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/9B28C01F-29B8-4EB1-AD7F-80D6A775528BRpmDxe/9B28C01F-29B8-4EB1-AD7F-80D6A775528BSEC2.1.pe32 |
| 9B28C01F-29B8-4EB1-AD7F-80D6A775528BSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9B28C01F-29B8-4EB1-AD7F-80D6A775528BRpmDxe/9B28C01F-29B8-4EB1-AD7F-80D6A775528BSEC2.1.pe32.txt |
| 9B28C01F-29B8-4EB1-AD7F-80D6A775528BSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/9B28C01F-29B8-4EB1-AD7F-80D6A775528BRpmDxe/9B28C01F-29B8-4EB1-AD7F-80D6A775528BSEC3.ui |
| 9B680FCE-AD6B-4F3A-B60B-F59899003443SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/9B680FCE-AD6B-4F3A-B60B-F59899003443DevicePathDxe/9B680FCE-AD6B-4F3A-B60B-F59899003443SEC1.1.dpx |
| 9B680FCE-AD6B-4F3A-B60B-F59899003443SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9B680FCE-AD6B-4F3A-B60B-F59899003443DevicePathDxe/9B680FCE-AD6B-4F3A-B60B-F59899003443SEC1.1.dpx.txt |
| 9B680FCE-AD6B-4F3A-B60B-F59899003443SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/9B680FCE-AD6B-4F3A-B60B-F59899003443DevicePathDxe/9B680FCE-AD6B-4F3A-B60B-F59899003443SEC2.1.pe32 |
| 9B680FCE-AD6B-4F3A-B60B-F59899003443SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9B680FCE-AD6B-4F3A-B60B-F59899003443DevicePathDxe/9B680FCE-AD6B-4F3A-B60B-F59899003443SEC2.1.pe32.txt |
| 9B680FCE-AD6B-4F3A-B60B-F59899003443SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/9B680FCE-AD6B-4F3A-B60B-F59899003443DevicePathDxe/9B680FCE-AD6B-4F3A-B60B-F59899003443SEC3.ui |
| 9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.1fv.sec | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792FVMAIN_COMPACT/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.1fv.sec |
| 9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.1fv.sec.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792FVMAIN_COMPACT/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.1fv.sec.txt |
| 9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.guided | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792FVMAIN_COMPACT/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.guided |
| 9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.guided.dummy | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792FVMAIN_COMPACT/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.guided.dummy |
| 9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.guided.dummy.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792FVMAIN_COMPACT/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.guided.dummy.txt |
| 9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.guided.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792FVMAIN_COMPACT/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.guided.txt |
| 9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.tmp | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792FVMAIN_COMPACT/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792SEC1.tmp |
| a4c429b1-046a-4e7d-afbc-c6988e8fe7ccSEC1.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/a4c429b1-046a-4e7d-afbc-c6988e8fe7ccFVMAIN_COMPACT/a4c429b1-046a-4e7d-afbc-c6988e8fe7ccSEC1.ui |
| a4c429b1-046a-4e7d-afbc-c6988e8fe7ccSEC2.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/a4c429b1-046a-4e7d-afbc-c6988e8fe7ccFVMAIN_COMPACT/a4c429b1-046a-4e7d-afbc-c6988e8fe7ccSEC2.raw |
| a4c429b1-046a-4e7d-afbc-c6988e8fe7ccSEC2.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/a4c429b1-046a-4e7d-afbc-c6988e8fe7ccFVMAIN_COMPACT/a4c429b1-046a-4e7d-afbc-c6988e8fe7ccSEC2.raw.txt |
| AD608272-D07F-4964-801E-7BD3B7888652SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/AD608272-D07F-4964-801E-7BD3B7888652MonotonicCounterRuntimeDxe/AD608272-D07F-4964-801E-7BD3B7888652SEC1.1.dpx |
| AD608272-D07F-4964-801E-7BD3B7888652SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/AD608272-D07F-4964-801E-7BD3B7888652MonotonicCounterRuntimeDxe/AD608272-D07F-4964-801E-7BD3B7888652SEC1.1.dpx.txt |
| AD608272-D07F-4964-801E-7BD3B7888652SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/AD608272-D07F-4964-801E-7BD3B7888652MonotonicCounterRuntimeDxe/AD608272-D07F-4964-801E-7BD3B7888652SEC2.1.pe32 |
| AD608272-D07F-4964-801E-7BD3B7888652SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/AD608272-D07F-4964-801E-7BD3B7888652MonotonicCounterRuntimeDxe/AD608272-D07F-4964-801E-7BD3B7888652SEC2.1.pe32.txt |
| AD608272-D07F-4964-801E-7BD3B7888652SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/AD608272-D07F-4964-801E-7BD3B7888652MonotonicCounterRuntimeDxe/AD608272-D07F-4964-801E-7BD3B7888652SEC3.ui |
| B336F62D-4135-4A55-AE4E-4971BBF0885DSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/B336F62D-4135-4A55-AE4E-4971BBF0885DRealTimeClock/B336F62D-4135-4A55-AE4E-4971BBF0885DSEC1.1.dpx |
| B336F62D-4135-4A55-AE4E-4971BBF0885DSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B336F62D-4135-4A55-AE4E-4971BBF0885DRealTimeClock/B336F62D-4135-4A55-AE4E-4971BBF0885DSEC1.1.dpx.txt |
| B336F62D-4135-4A55-AE4E-4971BBF0885DSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/B336F62D-4135-4A55-AE4E-4971BBF0885DRealTimeClock/B336F62D-4135-4A55-AE4E-4971BBF0885DSEC2.1.pe32 |
| B336F62D-4135-4A55-AE4E-4971BBF0885DSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B336F62D-4135-4A55-AE4E-4971BBF0885DRealTimeClock/B336F62D-4135-4A55-AE4E-4971BBF0885DSEC2.1.pe32.txt |
| B336F62D-4135-4A55-AE4E-4971BBF0885DSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/B336F62D-4135-4A55-AE4E-4971BBF0885DRealTimeClock/B336F62D-4135-4A55-AE4E-4971BBF0885DSEC3.ui |
| B601F8C4-43B7-4784-95B1-F4226CB40CEESEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/B601F8C4-43B7-4784-95B1-F4226CB40CEERuntimeDxe/B601F8C4-43B7-4784-95B1-F4226CB40CEESEC1.1.dpx |
| B601F8C4-43B7-4784-95B1-F4226CB40CEESEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B601F8C4-43B7-4784-95B1-F4226CB40CEERuntimeDxe/B601F8C4-43B7-4784-95B1-F4226CB40CEESEC1.1.dpx.txt |
| B601F8C4-43B7-4784-95B1-F4226CB40CEESEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/B601F8C4-43B7-4784-95B1-F4226CB40CEERuntimeDxe/B601F8C4-43B7-4784-95B1-F4226CB40CEESEC2.1.pe32 |
| B601F8C4-43B7-4784-95B1-F4226CB40CEESEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B601F8C4-43B7-4784-95B1-F4226CB40CEERuntimeDxe/B601F8C4-43B7-4784-95B1-F4226CB40CEESEC2.1.pe32.txt |
| B601F8C4-43B7-4784-95B1-F4226CB40CEESEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/B601F8C4-43B7-4784-95B1-F4226CB40CEERuntimeDxe/B601F8C4-43B7-4784-95B1-F4226CB40CEESEC3.ui |
| B8D9777E-D72A-451F-9BDB-BAFB52A68415SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/B8D9777E-D72A-451F-9BDB-BAFB52A68415ArmCpuDxe/B8D9777E-D72A-451F-9BDB-BAFB52A68415SEC1.1.dpx |
| B8D9777E-D72A-451F-9BDB-BAFB52A68415SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B8D9777E-D72A-451F-9BDB-BAFB52A68415ArmCpuDxe/B8D9777E-D72A-451F-9BDB-BAFB52A68415SEC1.1.dpx.txt |
| B8D9777E-D72A-451F-9BDB-BAFB52A68415SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/B8D9777E-D72A-451F-9BDB-BAFB52A68415ArmCpuDxe/B8D9777E-D72A-451F-9BDB-BAFB52A68415SEC2.1.pe32 |
| B8D9777E-D72A-451F-9BDB-BAFB52A68415SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B8D9777E-D72A-451F-9BDB-BAFB52A68415ArmCpuDxe/B8D9777E-D72A-451F-9BDB-BAFB52A68415SEC2.1.pe32.txt |
| B8D9777E-D72A-451F-9BDB-BAFB52A68415SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/B8D9777E-D72A-451F-9BDB-BAFB52A68415ArmCpuDxe/B8D9777E-D72A-451F-9BDB-BAFB52A68415SEC3.ui |
| B8E62775-BB0A-43f0-A843-5BE8B14F8CCDSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/B8E62775-BB0A-43f0-A843-5BE8B14F8CCDBootGraphicsResourceTableDxe/B8E62775-BB0A-43f0-A843-5BE8B14F8CCDSEC2.1.pe32 |
| B8E62775-BB0A-43f0-A843-5BE8B14F8CCDSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B8E62775-BB0A-43f0-A843-5BE8B14F8CCDBootGraphicsResourceTableDxe/B8E62775-BB0A-43f0-A843-5BE8B14F8CCDSEC2.1.pe32.txt |
| B8E62775-BB0A-43f0-A843-5BE8B14F8CCDSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/B8E62775-BB0A-43f0-A843-5BE8B14F8CCDBootGraphicsResourceTableDxe/B8E62775-BB0A-43f0-A843-5BE8B14F8CCDSEC3.ui |
| cb933912-df8f-4305-b1f9-7b44fa11395cSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/cb933912-df8f-4305-b1f9-7b44fa11395cAcpiPlatform/cb933912-df8f-4305-b1f9-7b44fa11395cSEC1.1.dpx |
| cb933912-df8f-4305-b1f9-7b44fa11395cSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/cb933912-df8f-4305-b1f9-7b44fa11395cAcpiPlatform/cb933912-df8f-4305-b1f9-7b44fa11395cSEC1.1.dpx.txt |
| cb933912-df8f-4305-b1f9-7b44fa11395cSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/cb933912-df8f-4305-b1f9-7b44fa11395cAcpiPlatform/cb933912-df8f-4305-b1f9-7b44fa11395cSEC2.1.pe32 |
| cb933912-df8f-4305-b1f9-7b44fa11395cSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/cb933912-df8f-4305-b1f9-7b44fa11395cAcpiPlatform/cb933912-df8f-4305-b1f9-7b44fa11395cSEC2.1.pe32.txt |
| cb933912-df8f-4305-b1f9-7b44fa11395cSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/cb933912-df8f-4305-b1f9-7b44fa11395cAcpiPlatform/cb933912-df8f-4305-b1f9-7b44fa11395cSEC3.ui |
| CBD2E4D5-7068-4FF5-B462-9822B4AD8D60SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60VariableRuntimeDxe/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60SEC1.1.dpx |
| CBD2E4D5-7068-4FF5-B462-9822B4AD8D60SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60VariableRuntimeDxe/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60SEC1.1.dpx.txt |
| CBD2E4D5-7068-4FF5-B462-9822B4AD8D60SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60VariableRuntimeDxe/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60SEC2.1.pe32 |
| CBD2E4D5-7068-4FF5-B462-9822B4AD8D60SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60VariableRuntimeDxe/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60SEC2.1.pe32.txt |
| CBD2E4D5-7068-4FF5-B462-9822B4AD8D60SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60VariableRuntimeDxe/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60SEC3.ui |
| CCCB0C28-4B24-11d5-9A5A-0090273FC14DSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/CCCB0C28-4B24-11d5-9A5A-0090273FC14DGraphicsConsoleDxe/CCCB0C28-4B24-11d5-9A5A-0090273FC14DSEC2.1.pe32 |
| CCCB0C28-4B24-11d5-9A5A-0090273FC14DSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/CCCB0C28-4B24-11d5-9A5A-0090273FC14DGraphicsConsoleDxe/CCCB0C28-4B24-11d5-9A5A-0090273FC14DSEC2.1.pe32.txt |
| CCCB0C28-4B24-11d5-9A5A-0090273FC14DSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/CCCB0C28-4B24-11d5-9A5A-0090273FC14DGraphicsConsoleDxe/CCCB0C28-4B24-11d5-9A5A-0090273FC14DSEC3.ui |
| CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600EnglishDxe/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600SEC2.1.pe32 |
| CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600EnglishDxe/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600SEC2.1.pe32.txt |
| CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600EnglishDxe/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600SEC3.ui |
| D6A2CB7F-6A18-4e2f-B43B-9920A733700ASEC1.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/D6A2CB7F-6A18-4e2f-B43B-9920A733700ADxeCore/D6A2CB7F-6A18-4e2f-B43B-9920A733700ASEC1.1.pe32 |
| D6A2CB7F-6A18-4e2f-B43B-9920A733700ASEC1.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/D6A2CB7F-6A18-4e2f-B43B-9920A733700ADxeCore/D6A2CB7F-6A18-4e2f-B43B-9920A733700ASEC1.1.pe32.txt |
| D6A2CB7F-6A18-4e2f-B43B-9920A733700ASEC2.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/D6A2CB7F-6A18-4e2f-B43B-9920A733700ADxeCore/D6A2CB7F-6A18-4e2f-B43B-9920A733700ASEC2.ui |
| d78220d3-e5b5-4e80-a5b5-002948b4bb67SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/d78220d3-e5b5-4e80-a5b5-002948b4bb67PreLoaderDxe/d78220d3-e5b5-4e80-a5b5-002948b4bb67SEC1.1.dpx |
| d78220d3-e5b5-4e80-a5b5-002948b4bb67SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/d78220d3-e5b5-4e80-a5b5-002948b4bb67PreLoaderDxe/d78220d3-e5b5-4e80-a5b5-002948b4bb67SEC1.1.dpx.txt |
| d78220d3-e5b5-4e80-a5b5-002948b4bb67SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/d78220d3-e5b5-4e80-a5b5-002948b4bb67PreLoaderDxe/d78220d3-e5b5-4e80-a5b5-002948b4bb67SEC2.1.pe32 |
| d78220d3-e5b5-4e80-a5b5-002948b4bb67SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/d78220d3-e5b5-4e80-a5b5-002948b4bb67PreLoaderDxe/d78220d3-e5b5-4e80-a5b5-002948b4bb67SEC2.1.pe32.txt |
| d78220d3-e5b5-4e80-a5b5-002948b4bb67SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/d78220d3-e5b5-4e80-a5b5-002948b4bb67PreLoaderDxe/d78220d3-e5b5-4e80-a5b5-002948b4bb67SEC3.ui |
| dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SimpleFbDxe/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SEC1.1.dpx |
| dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SimpleFbDxe/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SEC1.1.dpx.txt |
| dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SimpleFbDxe/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SEC2.1.pe32 |
| dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SimpleFbDxe/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SEC2.1.pe32.txt |
| dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SimpleFbDxe/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SEC3.ui |
| DE371F7C-DEC4-4D21-ADF1-593ABCC15882SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/DE371F7C-DEC4-4D21-ADF1-593ABCC15882ArmGicDxe/DE371F7C-DEC4-4D21-ADF1-593ABCC15882SEC1.1.dpx |
| DE371F7C-DEC4-4D21-ADF1-593ABCC15882SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/DE371F7C-DEC4-4D21-ADF1-593ABCC15882ArmGicDxe/DE371F7C-DEC4-4D21-ADF1-593ABCC15882SEC1.1.dpx.txt |
| DE371F7C-DEC4-4D21-ADF1-593ABCC15882SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/DE371F7C-DEC4-4D21-ADF1-593ABCC15882ArmGicDxe/DE371F7C-DEC4-4D21-ADF1-593ABCC15882SEC2.1.pe32 |
| DE371F7C-DEC4-4D21-ADF1-593ABCC15882SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/DE371F7C-DEC4-4D21-ADF1-593ABCC15882ArmGicDxe/DE371F7C-DEC4-4D21-ADF1-593ABCC15882SEC2.1.pe32.txt |
| DE371F7C-DEC4-4D21-ADF1-593ABCC15882SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/DE371F7C-DEC4-4D21-ADF1-593ABCC15882ArmGicDxe/DE371F7C-DEC4-4D21-ADF1-593ABCC15882SEC3.ui |
| e0781fcd-cec3-4415-916d-169faf9675c9SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/e0781fcd-cec3-4415-916d-169faf9675c9QupSpiDxe/e0781fcd-cec3-4415-916d-169faf9675c9SEC1.1.dpx |
| e0781fcd-cec3-4415-916d-169faf9675c9SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/e0781fcd-cec3-4415-916d-169faf9675c9QupSpiDxe/e0781fcd-cec3-4415-916d-169faf9675c9SEC1.1.dpx.txt |
| e0781fcd-cec3-4415-916d-169faf9675c9SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/e0781fcd-cec3-4415-916d-169faf9675c9QupSpiDxe/e0781fcd-cec3-4415-916d-169faf9675c9SEC2.1.pe32 |
| e0781fcd-cec3-4415-916d-169faf9675c9SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/e0781fcd-cec3-4415-916d-169faf9675c9QupSpiDxe/e0781fcd-cec3-4415-916d-169faf9675c9SEC2.1.pe32.txt |
| e0781fcd-cec3-4415-916d-169faf9675c9SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/e0781fcd-cec3-4415-916d-169faf9675c9QupSpiDxe/e0781fcd-cec3-4415-916d-169faf9675c9SEC3.ui |
| e0a46b6c-847e-4256-9ac8-fb405416d792SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/e0a46b6c-847e-4256-9ac8-fb405416d792TimerDxe/e0a46b6c-847e-4256-9ac8-fb405416d792SEC1.1.dpx |
| e0a46b6c-847e-4256-9ac8-fb405416d792SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/e0a46b6c-847e-4256-9ac8-fb405416d792TimerDxe/e0a46b6c-847e-4256-9ac8-fb405416d792SEC1.1.dpx.txt |
| e0a46b6c-847e-4256-9ac8-fb405416d792SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/e0a46b6c-847e-4256-9ac8-fb405416d792TimerDxe/e0a46b6c-847e-4256-9ac8-fb405416d792SEC2.1.pe32 |
| e0a46b6c-847e-4256-9ac8-fb405416d792SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/e0a46b6c-847e-4256-9ac8-fb405416d792TimerDxe/e0a46b6c-847e-4256-9ac8-fb405416d792SEC2.1.pe32.txt |
| e0a46b6c-847e-4256-9ac8-fb405416d792SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/e0a46b6c-847e-4256-9ac8-fb405416d792TimerDxe/e0a46b6c-847e-4256-9ac8-fb405416d792SEC3.ui |
| E660EA85-058E-4b55-A54B-F02F83A24707SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/E660EA85-058E-4b55-A54B-F02F83A24707DisplayEngine/E660EA85-058E-4b55-A54B-F02F83A24707SEC1.1.dpx |
| E660EA85-058E-4b55-A54B-F02F83A24707SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/E660EA85-058E-4b55-A54B-F02F83A24707DisplayEngine/E660EA85-058E-4b55-A54B-F02F83A24707SEC1.1.dpx.txt |
| E660EA85-058E-4b55-A54B-F02F83A24707SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/E660EA85-058E-4b55-A54B-F02F83A24707DisplayEngine/E660EA85-058E-4b55-A54B-F02F83A24707SEC2.1.pe32 |
| E660EA85-058E-4b55-A54B-F02F83A24707SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/E660EA85-058E-4b55-A54B-F02F83A24707DisplayEngine/E660EA85-058E-4b55-A54B-F02F83A24707SEC2.1.pe32.txt |
| E660EA85-058E-4b55-A54B-F02F83A24707SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/E660EA85-058E-4b55-A54B-F02F83A24707DisplayEngine/E660EA85-058E-4b55-A54B-F02F83A24707SEC3.ui |
| EBf342FE-B1D3-4EF8-957C-8048606FF671SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/EBf342FE-B1D3-4EF8-957C-8048606FF671SetupBrowser/EBf342FE-B1D3-4EF8-957C-8048606FF671SEC1.1.dpx |
| EBf342FE-B1D3-4EF8-957C-8048606FF671SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/EBf342FE-B1D3-4EF8-957C-8048606FF671SetupBrowser/EBf342FE-B1D3-4EF8-957C-8048606FF671SEC1.1.dpx.txt |
| EBf342FE-B1D3-4EF8-957C-8048606FF671SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/EBf342FE-B1D3-4EF8-957C-8048606FF671SetupBrowser/EBf342FE-B1D3-4EF8-957C-8048606FF671SEC2.1.pe32 |
| EBf342FE-B1D3-4EF8-957C-8048606FF671SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/EBf342FE-B1D3-4EF8-957C-8048606FF671SetupBrowser/EBf342FE-B1D3-4EF8-957C-8048606FF671SEC2.1.pe32.txt |
| EBf342FE-B1D3-4EF8-957C-8048606FF671SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/EBf342FE-B1D3-4EF8-957C-8048606FF671SetupBrowser/EBf342FE-B1D3-4EF8-957C-8048606FF671SEC3.ui |
| EBF8ED7C-0DD1-4787-84F1-F48D537DCACFSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFDriverHealthManagerDxe/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFSEC1.1.dpx |
| EBF8ED7C-0DD1-4787-84F1-F48D537DCACFSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFDriverHealthManagerDxe/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFSEC1.1.dpx.txt |
| EBF8ED7C-0DD1-4787-84F1-F48D537DCACFSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFDriverHealthManagerDxe/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFSEC2.1.pe32 |
| EBF8ED7C-0DD1-4787-84F1-F48D537DCACFSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFDriverHealthManagerDxe/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFSEC2.1.pe32.txt |
| EBF8ED7C-0DD1-4787-84F1-F48D537DCACFSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFDriverHealthManagerDxe/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFSEC3.ui |
| F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8WatchdogTimer/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8SEC1.1.dpx |
| F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8WatchdogTimer/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8SEC1.1.dpx.txt |
| F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8WatchdogTimer/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8SEC2.1.pe32 |
| F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8WatchdogTimer/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8SEC2.1.pe32.txt |
| F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8WatchdogTimer/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8SEC3.ui |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SynapticsTouchDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SEC1.1.dpx |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SynapticsTouchDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SEC1.1.dpx.txt |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SynapticsTouchDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SEC2.1.pe32 |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SynapticsTouchDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SEC2.1.pe32.txt |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SynapticsTouchDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SEC3.ui |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SynapticsTouchDeviceDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SEC1.1.dpx |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SynapticsTouchDeviceDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SEC1.1.dpx.txt |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SynapticsTouchDeviceDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SEC2.1.pe32 |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SynapticsTouchDeviceDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SEC2.1.pe32.txt |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SynapticsTouchDeviceDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SEC3.ui |
| F0E6A44F-7195-41c3-AC64-54F202CD0A21SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/F0E6A44F-7195-41c3-AC64-54F202CD0A21SecureBootConfigDxe/F0E6A44F-7195-41c3-AC64-54F202CD0A21SEC1.1.dpx |
| F0E6A44F-7195-41c3-AC64-54F202CD0A21SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F0E6A44F-7195-41c3-AC64-54F202CD0A21SecureBootConfigDxe/F0E6A44F-7195-41c3-AC64-54F202CD0A21SEC1.1.dpx.txt |
| F0E6A44F-7195-41c3-AC64-54F202CD0A21SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/F0E6A44F-7195-41c3-AC64-54F202CD0A21SecureBootConfigDxe/F0E6A44F-7195-41c3-AC64-54F202CD0A21SEC2.1.pe32 |
| F0E6A44F-7195-41c3-AC64-54F202CD0A21SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F0E6A44F-7195-41c3-AC64-54F202CD0A21SecureBootConfigDxe/F0E6A44F-7195-41c3-AC64-54F202CD0A21SEC2.1.pe32.txt |
| F0E6A44F-7195-41c3-AC64-54F202CD0A21SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/F0E6A44F-7195-41c3-AC64-54F202CD0A21SecureBootConfigDxe/F0E6A44F-7195-41c3-AC64-54F202CD0A21SEC3.ui |
| SecureBootConfigDxe.offset | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F0E6A44F-7195-41c3-AC64-54F202CD0A21SecureBootConfigDxe/SecureBootConfigDxe.offset |
| SecureBootConfigDxeOffset.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/F0E6A44F-7195-41c3-AC64-54F202CD0A21SecureBootConfigDxe/SecureBootConfigDxeOffset.raw |
| SecureBootConfigDxeOffset.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F0E6A44F-7195-41c3-AC64-54F202CD0A21SecureBootConfigDxe/SecureBootConfigDxeOffset.raw.txt |
| F74D20EE-37E7-48FC-97F7-9B1047749C69SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/F74D20EE-37E7-48FC-97F7-9B1047749C69LogoDxe/F74D20EE-37E7-48FC-97F7-9B1047749C69SEC1.1.dpx |
| F74D20EE-37E7-48FC-97F7-9B1047749C69SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F74D20EE-37E7-48FC-97F7-9B1047749C69LogoDxe/F74D20EE-37E7-48FC-97F7-9B1047749C69SEC1.1.dpx.txt |
| F74D20EE-37E7-48FC-97F7-9B1047749C69SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/F74D20EE-37E7-48FC-97F7-9B1047749C69LogoDxe/F74D20EE-37E7-48FC-97F7-9B1047749C69SEC2.1.pe32 |
| F74D20EE-37E7-48FC-97F7-9B1047749C69SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F74D20EE-37E7-48FC-97F7-9B1047749C69LogoDxe/F74D20EE-37E7-48FC-97F7-9B1047749C69SEC2.1.pe32.txt |
| F74D20EE-37E7-48FC-97F7-9B1047749C69SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/F74D20EE-37E7-48FC-97F7-9B1047749C69LogoDxe/F74D20EE-37E7-48FC-97F7-9B1047749C69SEC3.ui |
| F80697E9-7FD6-4665-8646-88E33EF71DFCSEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/F80697E9-7FD6-4665-8646-88E33EF71DFCSecurityStubDxe/F80697E9-7FD6-4665-8646-88E33EF71DFCSEC1.1.dpx |
| F80697E9-7FD6-4665-8646-88E33EF71DFCSEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F80697E9-7FD6-4665-8646-88E33EF71DFCSecurityStubDxe/F80697E9-7FD6-4665-8646-88E33EF71DFCSEC1.1.dpx.txt |
| F80697E9-7FD6-4665-8646-88E33EF71DFCSEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/F80697E9-7FD6-4665-8646-88E33EF71DFCSecurityStubDxe/F80697E9-7FD6-4665-8646-88E33EF71DFCSEC2.1.pe32 |
| F80697E9-7FD6-4665-8646-88E33EF71DFCSEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F80697E9-7FD6-4665-8646-88E33EF71DFCSecurityStubDxe/F80697E9-7FD6-4665-8646-88E33EF71DFCSEC2.1.pe32.txt |
| F80697E9-7FD6-4665-8646-88E33EF71DFCSEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/F80697E9-7FD6-4665-8646-88E33EF71DFCSecurityStubDxe/F80697E9-7FD6-4665-8646-88E33EF71DFCSEC3.ui |
| F9D88642-0737-49bc-81B5-6889CD57D9EASEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/F9D88642-0737-49bc-81B5-6889CD57D9EASmbiosDxe/F9D88642-0737-49bc-81B5-6889CD57D9EASEC1.1.dpx |
| F9D88642-0737-49bc-81B5-6889CD57D9EASEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F9D88642-0737-49bc-81B5-6889CD57D9EASmbiosDxe/F9D88642-0737-49bc-81B5-6889CD57D9EASEC1.1.dpx.txt |
| F9D88642-0737-49bc-81B5-6889CD57D9EASEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/F9D88642-0737-49bc-81B5-6889CD57D9EASmbiosDxe/F9D88642-0737-49bc-81B5-6889CD57D9EASEC2.1.pe32 |
| F9D88642-0737-49bc-81B5-6889CD57D9EASEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F9D88642-0737-49bc-81B5-6889CD57D9EASmbiosDxe/F9D88642-0737-49bc-81B5-6889CD57D9EASEC2.1.pe32.txt |
| F9D88642-0737-49bc-81B5-6889CD57D9EASEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/F9D88642-0737-49bc-81B5-6889CD57D9EASmbiosDxe/F9D88642-0737-49bc-81B5-6889CD57D9EASEC3.ui |
| FDF13B88-C609-4B9A-87B8-A8C08A1134A8SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SmemPtableDxe/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SEC1.1.dpx |
| FDF13B88-C609-4B9A-87B8-A8C08A1134A8SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SmemPtableDxe/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SEC1.1.dpx.txt |
| FDF13B88-C609-4B9A-87B8-A8C08A1134A8SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SmemPtableDxe/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SEC2.1.pe32 |
| FDF13B88-C609-4B9A-87B8-A8C08A1134A8SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SmemPtableDxe/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SEC2.1.pe32.txt |
| FDF13B88-C609-4B9A-87B8-A8C08A1134A8SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SmemPtableDxe/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SEC3.ui |
| FE91262A-C2C2-43B0-8D3C-464DF599E470SEC1.1.dpx | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/Ffs/FE91262A-C2C2-43B0-8D3C-464DF599E470SmemDxe/FE91262A-C2C2-43B0-8D3C-464DF599E470SEC1.1.dpx |
| FE91262A-C2C2-43B0-8D3C-464DF599E470SEC1.1.dpx.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/FE91262A-C2C2-43B0-8D3C-464DF599E470SmemDxe/FE91262A-C2C2-43B0-8D3C-464DF599E470SEC1.1.dpx.txt |
| FE91262A-C2C2-43B0-8D3C-464DF599E470SEC2.1.pe32 | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/FE91262A-C2C2-43B0-8D3C-464DF599E470SmemDxe/FE91262A-C2C2-43B0-8D3C-464DF599E470SEC2.1.pe32 |
| FE91262A-C2C2-43B0-8D3C-464DF599E470SEC2.1.pe32.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/FE91262A-C2C2-43B0-8D3C-464DF599E470SmemDxe/FE91262A-C2C2-43B0-8D3C-464DF599E470SEC2.1.pe32.txt |
| FE91262A-C2C2-43B0-8D3C-464DF599E470SEC3.ui | Unknown (non-PE) | Configuration/metadata/resource | MSM8994.UEFI.Lumia.950.XL/Ffs/FE91262A-C2C2-43B0-8D3C-464DF599E470SmemDxe/FE91262A-C2C2-43B0-8D3C-464DF599E470SEC3.ui |
| GuidedSectionTools.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/GuidedSectionTools.txt |
| Origa2Auth.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Battery/Origa2Auth/arm/Origa2Auth.sys |
| Origa2Auth.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Battery/Origa2Auth/arm64/Origa2Auth.sys |
| origa2auth.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Battery/Origa2Auth/origa2auth.arm.cat |
| origa2auth.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Battery/Origa2Auth/origa2auth.arm64.cat |
| Origa2Auth.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/Battery/Origa2Auth/Origa2Auth.inf |
| mmo_sec_driver.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Security/arm/mmo_sec_driver.sys |
| mmo_sec_driver.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Security/arm64/mmo_sec_driver.sys |
| mmo_sec_driver.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Security/mmo_sec_driver.arm.cat |
| mmo_sec_driver.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Security/mmo_sec_driver.arm64.cat |
| mmo_sec_driver.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/Security/mmo_sec_driver.inf |
| npetsec.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Libraries/arm/npetsec.dll |
| npetsec.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Libraries/arm64/npetsec.dll |
| npetsec.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Libraries/npetsec.arm.cat |
| npetsec.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Libraries/npetsec.arm64.cat |
| npetsec.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Libraries/npetsec.inf |
| SecurityRuntime.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/GPS/SecurityRuntime.dll |
| SecRuntime.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/SecRuntime.dll |
| SecurityRuntime.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/SecurityRuntime.dll |
| BinaryPartitionDecrypt.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm/BinaryPartitionDecrypt.dll |
| BinaryPartitionDecrypt.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm64/BinaryPartitionDecrypt.dll |
| qcbcryptcipherkm8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/Crypto/arm/qcbcryptcipherkm8994.sys |
| qcbcryptcipherkm8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/Crypto/arm64/qcbcryptcipherkm8994.sys |
| qcbcryptcipherkm8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/Crypto/qcbcryptcipherkm8994.arm.cat |
| qcbcryptcipherkm8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/Crypto/qcbcryptcipherkm8994.arm64.cat |
| qcbcryptcipherkm8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/Crypto/qcbcryptcipherkm8994.inf |
| PhoneOmSimSec.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/PhoneOmSimSec.dll |
| SecRuntime.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/SecRuntime.dll |
| PhoneOmSimSec.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/PhoneOmSimSec.dll |
| SecRuntime.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/SecRuntime.dll |

### SoC/Bus/Platform — Original FFU (27)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| pci.sys.mui | x86 | Multilingual resource | en-US/pci.sys.mui |
| sercx.sys.mui | x86 | Multilingual resource | en-US/sercx.sys.mui |
| sercx2.sys.mui | x86 | Multilingual resource | en-US/sercx2.sys.mui |
| spbcx.sys.mui | x86 | Multilingual resource | en-US/spbcx.sys.mui |
| msgpioclx.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | msgpioclx.sys |
| MSGPIOWinPhone.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | MSGPIOWinPhone.sys |
| pci.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | pci.sys |
| qcadc8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcadc8994.sys |
| qcadcm8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcadcm8994.sys |
| qccdi8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qccdi8994.sys |
| qcepmadc8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcepmadc8994.sys |
| qcgpio.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcgpio.sys |
| qci2c8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qci2c8994.sys |
| qcmipibif8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcmipibif8994.sys |
| qcocmem8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcocmem8994.sys |
| QCpep8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | QCpep8994.sys |
| qcpil8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcpil8994.sys |
| qcrpen8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcrpen8994.sys |
| qcscm8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcscm8994.sys |
| qcsmd8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcsmd8994.sys |
| qcsmmu8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcsmmu8994.sys |
| qcspi8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcspi8994.sys |
| qcsubsys8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcsubsys8994.sys |
| QcTree8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | QcTree8994.sys |
| SerCx.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | SerCx.sys |
| SerCx2.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | SerCx2.sys |
| SpbCx.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | SpbCx.sys |

### SoC/Bus/Platform — WOA downloaded (88)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| qcsubsys8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Subsystems/arm/qcsubsys8994.sys |
| qcsubsys8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Subsystems/arm64/qcsubsys8994.sys |
| qcsubsys8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Subsystems/qcsubsys8994.arm.cat |
| qcsubsys8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Subsystems/qcsubsys8994.arm64.cat |
| qcsubsys_ffu8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Drivers/Subsystems/qcsubsys_ffu8994.inf |
| QCpep8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.8994_MINIMAL/Drivers/SOC/PowerManagement/arm/QCpep8994.sys |
| QCpep8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.8994_MINIMAL/Drivers/SOC/PowerManagement/arm64/QCpep8994.sys |
| qcpep8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.8994_MINIMAL/Drivers/SOC/PowerManagement/qcpep8994.arm.cat |
| qcpep8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.8994_MINIMAL/Drivers/SOC/PowerManagement/qcpep8994.arm64.cat |
| QCPEP8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.8994_MINIMAL/Drivers/SOC/PowerManagement/QCPEP8994.inf |
| qcpepextension8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcpepextension8994.arm.cat |
| qcpepextension8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcpepextension8994.arm64.cat |
| qcpepextension8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcpepextension8994.inf |
| qcgpio.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/GPIO/arm/qcgpio.sys |
| qcgpio.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/GPIO/arm64/qcgpio.sys |
| qcgpio.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/GPIO/qcgpio.arm.cat |
| qcgpio.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/GPIO/qcgpio.arm64.cat |
| qcgpio.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/GPIO/qcgpio.inf |
| qcpil8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/HexagonLoader/arm/qcpil8994.sys |
| qcpil8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/HexagonLoader/arm64/qcpil8994.sys |
| qcpil8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/HexagonLoader/qcpil8994.arm.cat |
| qcpil8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/HexagonLoader/qcpil8994.arm64.cat |
| qcpil8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/HexagonLoader/qcpil8994.inf |
| qci2c8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/I2C/arm/qci2c8994.sys |
| qci2c8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/I2C/arm64/qci2c8994.sys |
| qci2c8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/I2C/qci2c8994.arm.cat |
| qci2c8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/I2C/qci2c8994.arm64.cat |
| qci2c8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/I2C/qci2c8994.inf |
| qccdi8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ResetPower/arm/qccdi8994.sys |
| qcrpen8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ResetPower/arm/qcrpen8994.sys |
| qccdi8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ResetPower/arm64/qccdi8994.sys |
| qcrpen8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ResetPower/arm64/qcrpen8994.sys |
| qccdi8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ResetPower/qccdi8994.arm.cat |
| qccdi8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ResetPower/qccdi8994.arm64.cat |
| qccdi8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ResetPower/qccdi8994.inf |
| qcrpen8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ResetPower/qcrpen8994.arm.cat |
| qcrpen8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ResetPower/qcrpen8994.arm64.cat |
| qcrpen8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ResetPower/qcrpen8994.inf |
| qcsmmu8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SMMU/arm/qcsmmu8994.sys |
| qcsmmu8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SMMU/arm64/qcsmmu8994.sys |
| qcsmmu8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SMMU/qcsmmu8994.arm.cat |
| qcsmmu8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SMMU/qcsmmu8994.arm64.cat |
| qcsmmu8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SMMU/qcsmmu8994.inf |
| qcspi8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPI/arm/qcspi8994.sys |
| qcspi8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPI/arm64/qcspi8994.sys |
| qcspi8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPI/qcspi8994.arm.cat |
| qcspi8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPI/qcspi8994.arm64.cat |
| qcspi8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/SPI/qcspi8994.inf |
| qcocmem8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/arm/qcocmem8994.sys |
| qcscm8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/arm/qcscm8994.sys |
| qcsmd8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/arm/qcsmd8994.sys |
| qcocmem8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/arm64/qcocmem8994.sys |
| qcscm8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/arm64/qcscm8994.sys |
| qcsmd8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/arm64/qcsmd8994.sys |
| qcocmem8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcocmem8994.arm.cat |
| qcocmem8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcocmem8994.arm64.cat |
| qcocmem8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcocmem8994.inf |
| qcscm8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcscm8994.arm.cat |
| qcscm8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcscm8994.arm64.cat |
| qcscm8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcscm8994.inf |
| qcsmd8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcsmd8994.arm.cat |
| qcsmd8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcsmd8994.arm64.cat |
| qcsmd8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcsmd8994.inf |
| QcTree8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/TrEE/arm/QcTree8994.sys |
| QcTrEE8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/TrEE/arm64/QcTrEE8994.sys |
| qctree8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/TrEE/qctree8994.arm.cat |
| qctree8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/TrEE/qctree8994.arm64.cat |
| QcTree8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/TrEE/QcTree8994.inf |
| qcadc8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/VoltageCurrentMonitoring/arm/qcadc8994.sys |
| qcepmadc8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/VoltageCurrentMonitoring/arm/qcepmadc8994.sys |
| qcadc8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/VoltageCurrentMonitoring/arm64/qcadc8994.sys |
| qcepmadc8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/VoltageCurrentMonitoring/arm64/qcepmadc8994.sys |
| qcadc8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/VoltageCurrentMonitoring/qcadc8994.arm.cat |
| qcadc8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/VoltageCurrentMonitoring/qcadc8994.arm64.cat |
| qcadc8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/VoltageCurrentMonitoring/qcadc8994.inf |
| qcepmadc8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/VoltageCurrentMonitoring/qcepmadc8994.arm.cat |
| qcepmadc8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/VoltageCurrentMonitoring/qcepmadc8994.arm64.cat |
| qcepmadc8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/VoltageCurrentMonitoring/qcepmadc8994.inf |
| qcadcm8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/CalibrationManager/arm/qcadcm8994.sys |
| qcadcm8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/CalibrationManager/arm64/qcadcm8994.sys |
| qcadcm8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/CalibrationManager/qcadcm8994.arm.cat |
| qcadcm8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/CalibrationManager/qcadcm8994.arm64.cat |
| qcadcm_wp8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/CalibrationManager/qcadcm_wp8994.inf |
| qcmipibif8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/MipiBif/arm/qcmipibif8994.sys |
| qcmipibif8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/MipiBif/arm64/qcmipibif8994.sys |
| qcmipibif8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/MipiBif/qcmipibif8994.arm.cat |
| qcmipibif8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/MipiBif/qcmipibif8994.arm64.cat |
| qcmipibif8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/Battery/MipiBif/qcmipibif8994.inf |

### Network — Original FFU (35)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| afd.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | afd.sys |
| agilevpn.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | agilevpn.sys |
| crashdmp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | crashdmp.sys |
| afd.sys.mui | x86 | Multilingual resource | en-US/afd.sys.mui |
| agilevpn.sys.mui | x86 | Multilingual resource | en-US/agilevpn.sys.mui |
| http.sys.mui | x86 | Multilingual resource | en-US/http.sys.mui |
| ipnat.sys.mui | x86 | Multilingual resource | en-US/ipnat.sys.mui |
| ndis.sys.mui | x86 | Multilingual resource | en-US/ndis.sys.mui |
| ndisuio.sys.mui | x86 | Multilingual resource | en-US/ndisuio.sys.mui |
| pacer.sys.mui | x86 | Multilingual resource | en-US/pacer.sys.mui |
| tcpip.sys.mui | x86 | Multilingual resource | en-US/tcpip.sys.mui |
| wfplwfs.sys.mui | x86 | Multilingual resource | en-US/wfplwfs.sys.mui |
| winnat.sys.mui | x86 | Multilingual resource | en-US/winnat.sys.mui |
| FWPKCLNT.SYS | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | FWPKCLNT.SYS |
| http.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | http.sys |
| ipnat.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ipnat.sys |
| msrpc.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | msrpc.sys |
| ndis.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ndis.sys |
| ndiscap.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ndiscap.sys |
| ndisuio.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ndisuio.sys |
| ndiswan.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ndiswan.sys |
| Ndu.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | Ndu.sys |
| NETACT.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | NETACT.sys |
| netio.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | netio.sys |
| nsiproxy.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | nsiproxy.sys |
| pacer.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | pacer.sys |
| rasl2tp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | rasl2tp.sys |
| raspptp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | raspptp.sys |
| rassstp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | rassstp.sys |
| tcpip.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | tcpip.sys |
| tdi.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | tdi.sys |
| tdx.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | tdx.sys |
| wanarp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | wanarp.sys |
| wfplwfs.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | wfplwfs.sys |
| winnat.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | winnat.sys |

### Network — WOA downloaded (14)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| SUPPORT.DESKTOP.EXTRAS.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/SUPPORT.DESKTOP.EXTRAS.json |
| SUPPORT.DESKTOP.MMO_EXTRAS.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/SUPPORT.DESKTOP.MMO_EXTRAS.json |
| mmoamssextension8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Libraries/mmoamssextension8994.arm.cat |
| mmoamssextension8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Libraries/mmoamssextension8994.arm64.cat |
| mmomssextension8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Libraries/mmomssextension8994.inf |
| qcamssextension8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcamssextension8994.arm.cat |
| qcamssextension8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcamssextension8994.arm64.cat |
| qcamssextension8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcamssextension8994.inf |
| qcfmsltransportextension8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcfmsltransportextension8994.arm.cat |
| qcfmsltransportextension8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcfmsltransportextension8994.arm64.cat |
| qcfmsltransportextension8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcfmsltransportextension8994.inf |
| qcgnssextension8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcgnssextension8994.arm.cat |
| qcgnssextension8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcgnssextension8994.arm64.cat |
| qcgnssextension8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Extensions/qcgnssextension8994.inf |

### Filesystem — Original FFU (13)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| ClipSp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ClipSp.sys |
| fltmgr.sys.mui | x86 | Multilingual resource | en-US/fltmgr.sys.mui |
| ntfs.sys.mui | x86 | Multilingual resource | en-US/ntfs.sys.mui |
| wofmob.sys.mui | x86 | Multilingual resource | en-US/wofmob.sys.mui |
| exfat.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | exfat.sys |
| fastfat.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | fastfat.sys |
| fileinfo.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | fileinfo.sys |
| fltMgr.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | fltMgr.sys |
| fs_rec.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | fs_rec.sys |
| ntfs.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ntfs.sys |
| wimfsf.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | wimfsf.sys |
| wimmount.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | wimmount.sys |
| wofmob.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | wofmob.sys |

### System/Kernel — Original FFU (65)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| ABDA.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ABDA.sys |
| ABDO.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ABDO.sys |
| ahcache.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ahcache.sys |
| BtaMPM.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | BtaMPM.sys |
| CAD.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | CAD.sys |
| CEA.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | CEA.sys |
| Classpnp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | Classpnp.sys |
| condrv.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | condrv.sys |
| dumpsd.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | dumpsd.sys |
| hosts | Unknown (non-PE) | Unidentified/non-PE data | etc/hosts |
| networks | Unknown (non-PE) | Unidentified/non-PE data | etc/networks |
| protocol | Unknown (non-PE) | Unidentified/non-PE data | etc/protocol |
| services | Unknown (non-PE) | Unidentified/non-PE data | etc/services |
| FusDcmpi.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | FusDcmpi.sys |
| hdmidpi.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | hdmidpi.sys |
| ice5lp_2k.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ice5lp_2k.sys |
| KNetPwrDepBroker.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | KNetPwrDepBroker.sys |
| ks.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ks.sys |
| mmcss.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | mmcss.sys |
| msfs.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | msfs.sys |
| MsftWdf_User_01_11_00_Inbox_Critical.Wdf | Unknown (non-PE) | Configuration/metadata/resource | MsftWdf_User_01_11_00_Inbox_Critical.Wdf |
| mshwnclx.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | mshwnclx.sys |
| ndproxy.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ndproxy.sys |
| npfs.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | npfs.sys |
| npsvctrig.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | npsvctrig.sys |
| null.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | null.sys |
| pcw.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | pcw.sys |
| pl061gpio.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | pl061gpio.sys |
| qcabd8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcabd8994.sys |
| QCDiagBridge8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | QCDiagBridge8994.sys |
| qcDiagCSI8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcDiagCSI8994.sys |
| qcdiagkernellogging8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcdiagkernellogging8994.sys |
| qcDiagRouter8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcDiagRouter8994.sys |
| qcdxkm8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcdxkm8994.sys |
| qcfmsltransport8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcfmsltransport8994.sys |
| qchwnled8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qchwnled8994.sys |
| QCIMGVER8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | QCIMGVER8994.sys |
| qcipa8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcipa8994.sys |
| qckmbam8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qckmbam8994.sys |
| qclinklocal8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qclinklocal8994.sys |
| qcmbrg8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcmbrg8994.sys |
| QCSSM8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | QCSSM8994.sys |
| qcuart8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | qcuart8994.sys |
| SOCProdTest.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | SOCProdTest.sys |
| Udecx.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | Udecx.sys |
| ufx01000.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | ufx01000.sys |
| LumiaActivityDriver.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/LumiaActivityDriver.dll |
| mgtdyn.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/mgtdyn.dll |
| ngp_drv.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/ngp_drv.dll |
| PosCx.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/PosCx.dll |
| RemotePosDrv.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/RemotePosDrv.dll |
| SdoV2.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/SdoV2.dll |
| SscAlgorithmBridge8994.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/SscAlgorithmBridge8994.dll |
| tyc.dll | ARM32 | User-mode driver/library (UMDF path evidence; DLL) | umdf/tyc.dll |
| umpass.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | umpass.sys |
| vhf.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | vhf.sys |
| watchdog.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | watchdog.sys |
| Wdf01000.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | Wdf01000.sys |
| WdfLdr.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | WdfLdr.sys |
| werkernel.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | werkernel.sys |
| wmilib.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | wmilib.sys |
| wpcrdmp.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | wpcrdmp.sys |
| WppRecorder.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | WppRecorder.sys |
| WUDFPf.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | WUDFPf.sys |
| WUDFRd.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | WUDFRd.sys |

### System/Kernel — WOA downloaded (355)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | HARDWARE.USB.MMO_USBC/Controller/arm/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | HARDWARE.USB.MMO_USBC/Controller/arm/luvcr120.dll |
| tyc.dll | ARM32 | User-mode driver/library (DLL) | HARDWARE.USB.MMO_USBC/Controller/arm/tyc.dll |
| WppRecorderUM.dll | ARM32 | User-mode driver/library (DLL) | HARDWARE.USB.MMO_USBC/Controller/arm/WppRecorderUM.dll |
| tyc.dll | ARM64 | User-mode driver/library (DLL) | HARDWARE.USB.MMO_USBC/Controller/arm64/tyc.dll |
| WppRecorderUM.dll | ARM64 | User-mode driver/library (DLL) | HARDWARE.USB.MMO_USBC/Controller/arm64/WppRecorderUM.dll |
| hdmidpi.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.USB.MMO_USBC/HDMI/arm/hdmidpi.sys |
| hdmidpi.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.USB.MMO_USBC/HDMI/arm64/hdmidpi.sys |
| ice5lp_2k.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.USB.MMO_USBC/PHY/arm/ice5lp_2k.sys |
| Ice5Lp_2k.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | HARDWARE.USB.MMO_USBC/PHY/arm64/Ice5Lp_2k.sys |
| attsdriver.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Audio/ATTS/arm/attsdriver.sys |
| attsdriver.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Audio/ATTS/arm64/attsdriver.sys |
| VisaST.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Audio/Visa/arm/VisaST.sys |
| VisaST.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Audio/Visa/arm64/VisaST.sys |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/GPS/luvcr120.dll |
| ngp_drv.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/GPS/ngp_drv.dll |
| LumiaNull.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Null/arm/LumiaNull.sys |
| LumiaNull.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/Null/arm64/LumiaNull.sys |
| LumiaActivityDetectionV2.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/LumiaActivityDetectionV2.dll |
| LumiaActivityDriver.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/LumiaActivityDriver.dll |
| LumiaGestureRecognition.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/LumiaGestureRecognition.dll |
| LumiaStepCounterV2.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/LumiaStepCounterV2.dll |
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/luvcr120.dll |
| SscAlgorithmBridge8994.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm/SscAlgorithmBridge8994.dll |
| concrt140.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/concrt140.dll |
| LumiaActivityDetectionV2.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/LumiaActivityDetectionV2.dll |
| LumiaActivityDriver.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/LumiaActivityDriver.dll |
| LumiaGestureRecognition.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/LumiaGestureRecognition.dll |
| LumiaStepCounterV2.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/LumiaStepCounterV2.dll |
| msvcp140.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/msvcp140.dll |
| SscAlgorithmBridge8994.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/SscAlgorithmBridge8994.dll |
| vcruntime140.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/arm64/vcruntime140.dll |
| gripdet.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/arm/gripdet.sys |
| proxy_driver.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/arm/proxy_driver.sys |
| gripdet.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/arm64/gripdet.sys |
| proxy_driver.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/arm64/proxy_driver.sys |
| apperso.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Libraries/arm/apperso.dll |
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Libraries/arm/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Libraries/arm/luvcr120.dll |
| apperso.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Libraries/arm64/apperso.dll |
| lavcp120.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Libraries/arm64/lavcp120.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Libraries/arm64/lavcr120.dll |
| cmnet.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/GPS/cmnet.dll |
| CmOemUtil.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/GPS/CmOemUtil.dll |
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/GPS/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/GPS/luvcr120.dll |
| ngp_core.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/GPS/ngp_core.dll |
| ngp_main.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/GPS/ngp_main.dll |
| ngp_svc.exe | ARM32 | Executable/tool | OEM.SOC_QC899X.MMO/Source/Services/GPS/ngp_svc.exe |
| ngp_tp.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/GPS/ngp_tp.dll |
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm/luvcr120.dll |
| Ncsd.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm/Ncsd.dll |
| NcsdPluginSvc.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm/NcsdPluginSvc.dll |
| NcsdRes.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm/NcsdRes.dll |
| OEMServiceHost.exe | ARM32 | Executable/tool | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm/OEMServiceHost.exe |
| phoneinfo.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm/phoneinfo.dll |
| wpcoreutil.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm/wpcoreutil.dll |
| lavcp120.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm64/lavcp120.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm64/lavcr120.dll |
| Ncsd.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm64/Ncsd.dll |
| NcsdPluginSvc.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm64/NcsdPluginSvc.dll |
| NcsdRes.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm64/NcsdRes.dll |
| OEMServiceHost.exe | ARM64 | Executable/tool | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm64/OEMServiceHost.exe |
| phoneinfo.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm64/phoneinfo.dll |
| wpcoreutil.dll | ARM64 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/arm64/wpcoreutil.dll |
| A32To64PanelIntTranslator.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/A32To64PanelIntTranslator.dll |
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/luvcr120.dll |
| NlpmService.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/NlpmService.dll |
| NlpmServiceStub.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/NlpmServiceStub.dll |
| OEMServiceHost.exe | ARM32 | Executable/tool | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/OEMServiceHost.exe |
| shellchromeapi.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/shellchromeapi.dll |
| ShellChromeAssets1440x2560.dll | ARM32 | User-mode driver/library (DLL) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/ShellChromeAssets1440x2560.dll |
| QCDiagBridge8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagBridge/arm/QCDiagBridge8994.sys |
| QCDiagBridge8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagBridge/arm64/QCDiagBridge8994.sys |
| qcDiagCSI8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagCSI/arm/qcDiagCSI8994.sys |
| qcDiagCSI8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagCSI/arm64/qcDiagCSI8994.sys |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagRouter/arm/luvcr120.dll |
| qcdiaglogging8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagRouter/arm/qcdiaglogging8994.dll |
| qcDiagRouter8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagRouter/arm/qcDiagRouter8994.sys |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagRouter/arm64/lavcr120.dll |
| qcdiaglogging8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagRouter/arm64/qcdiaglogging8994.dll |
| qcDiagRouter8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagRouter/arm64/qcDiagRouter8994.sys |
| qclinklocal8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/Linklocal/arm/qclinklocal8994.sys |
| qclinklocal8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/Linklocal/arm64/qclinklocal8994.sys |
| qcmbrg8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/ModemBridge/arm/qcmbrg8994.sys |
| qcmbrg8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/ModemBridge/arm64/qcmbrg8994.sys |
| qcfmsltransport8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/FMRadio/arm/qcfmsltransport8994.sys |
| qcfmsltransport8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/FMRadio/arm64/qcfmsltransport8994.sys |
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/luvcr120.dll |
| qcdx11compiler8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/qcdx11compiler8994.dll |
| qcdx11um8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/qcdx11um8994.dll |
| qcdxkm8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/qcdxkm8994.sys |
| qchdcpumd8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/qchdcpumd8994.dll |
| qcviddecmft8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/qcviddecmft8994.dll |
| QcVidEncmftH2638994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/QcVidEncmftH2638994.dll |
| QcVidEncmftH2648994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/QcVidEncmftH2648994.dll |
| QcVidEncmftHEVC8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/QcVidEncmftHEVC8994.dll |
| QcVidEncMftMPEG48994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/QcVidEncMftMPEG48994.dll |
| qcvidencum8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm/qcvidencum8994.dll |
| lavcp120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/lavcp120.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/lavcr120.dll |
| qcdx11arm64compiler8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/qcdx11arm64compiler8994.dll |
| qcdx11arm64um8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/qcdx11arm64um8994.dll |
| qcdxkm8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/qcdxkm8994.sys |
| qchdcpumd8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/qchdcpumd8994.dll |
| qcviddecarm64mft8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/qcviddecarm64mft8994.dll |
| QcVidEncarm64mftH2638994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/QcVidEncarm64mftH2638994.dll |
| QcVidEncarm64mftH2648994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/QcVidEncarm64mftH2648994.dll |
| QcVidEncarm64mftHEVC8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/QcVidEncarm64mftHEVC8994.dll |
| QcVidEncarm64MftMPEG48994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/QcVidEncarm64MftMPEG48994.dll |
| qcvidencarm64um8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/arm64/qcvidencarm64um8994.dll |
| qcdx11x86compiler8994.DLL | x86 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/x86/qcdx11x86compiler8994.DLL |
| qcdx11x86um8994.dll | x86 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/x86/qcdx11x86um8994.dll |
| qcnull.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/arm/qcnull.sys |
| qcnull.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/arm64/qcnull.sys |
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm/luvcr120.dll |
| phoneinfo.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm/phoneinfo.dll |
| qcimssink8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm/qcimssink8994.dll |
| qcimssrc8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm/qcimssrc8994.dll |
| qcimsVT8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm/qcimsVT8994.dll |
| qcimsvtmf8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm/qcimsvtmf8994.dll |
| lavcp120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm64/lavcp120.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm64/lavcr120.dll |
| phoneinfo.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm64/phoneinfo.dll |
| qcimssink8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm64/qcimssink8994.dll |
| qcimssrc8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm64/qcimssrc8994.dll |
| qcimsVT8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm64/qcimsVT8994.dll |
| qcimsvtmf8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm64/qcimsvtmf8994.dll |
| vcel8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/arm64/vcel8994.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/FMRadio/arm/luvcr120.dll |
| qcfmslminiport.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/FMRadio/arm/qcfmslminiport.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/FMRadio/arm64/lavcr120.dll |
| qcfmslminiport.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/FMRadio/arm64/qcfmslminiport.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Audio/arm/luvcr120.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Audio/arm64/lavcr120.dll |
| cmnet.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm/cmnet.dll |
| CmOemUtil.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm/CmOemUtil.dll |
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm/luvcr120.dll |
| qcImsDataDaemon8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm/qcImsDataDaemon8994.dll |
| qcImsQMIDaemon8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm/qcImsQMIDaemon8994.dll |
| qcimsRTPSvc8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm/qcimsRTPSvc8994.dll |
| qcimsVTWNIsvc8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm/qcimsVTWNIsvc8994.dll |
| cmnet.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm64/cmnet.dll |
| CmOemUtil.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm64/CmOemUtil.dll |
| lavcp120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm64/lavcp120.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm64/lavcr120.dll |
| qcImsDataDaemon8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm64/qcImsDataDaemon8994.dll |
| qcImsQMIDaemon8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm64/qcImsQMIDaemon8994.dll |
| qcimsRTPSvc8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm64/qcimsRTPSvc8994.dll |
| qcimsVTWNIsvc8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/arm64/qcimsVTWNIsvc8994.dll |
| ConnectionManagerClientDLL.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/RCS/ConnectionManagerClientDLL.dll |
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/RCS/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/RCS/luvcr120.dll |
| qcdiaglogging8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/RCS/qcdiaglogging8994.dll |
| QcRCSPresSvc8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/RCS/QcRCSPresSvc8994.dll |
| RCS.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/RCS/RCS.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Shutdown/arm/luvcr120.dll |
| QcShutdownSvc8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Shutdown/arm/QcShutdownSvc8994.dll |
| concrt140.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Shutdown/arm64/concrt140.dll |
| msvcp140.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Shutdown/arm64/msvcp140.dll |
| QcShutdownSvc8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Shutdown/arm64/QcShutdownSvc8994.dll |
| vcruntime140.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/Shutdown/arm64/vcruntime140.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/WLAN/arm/luvcr120.dll |
| concrt140.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/WLAN/arm64/concrt140.dll |
| msvcp140.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/WLAN/arm64/msvcp140.dll |
| vcruntime140.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE/Source/Services/WLAN/arm64/vcruntime140.dll |
| HalExtQCTimer.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/HALs/arm/HalExtQCTimer.dll |
| HalExtQCWdogTimer.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/HALs/arm/HalExtQCWdogTimer.dll |
| HalExtQCTimer.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/HALs/arm64/HalExtQCTimer.dll |
| HalExtQCWdogTimer.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/HALs/arm64/HalExtQCWdogTimer.dll |
| ABDA.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/arm/ABDA.sys |
| ABDO.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/arm/ABDO.sys |
| qcabd8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/arm/qcabd8994.sys |
| ABDA.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/arm64/ABDA.sys |
| ABDO.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/arm64/ABDO.sys |
| qcabd8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/arm64/qcabd8994.sys |
| qcqdss8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/Diagnostic/arm/qcqdss8994.sys |
| qcqdss8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/Diagnostic/arm64/qcqdss8994.sys |
| qchwnled8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/LED/arm/qchwnled8994.sys |
| qchwnled8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/LED/arm64/qchwnled8994.sys |
| qckmbam8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/arm/qckmbam8994.sys |
| QCSSM8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/arm/QCSSM8994.sys |
| qckmbam8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/arm64/qckmbam8994.sys |
| QCSSM8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/arm64/QCSSM8994.sys |
| qcuart8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/UART/arm/qcuart8994.sys |
| qcuart8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/UART/arm64/qcuart8994.sys |
| qcipa8994.sys | ARM32 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.LATE_SOC/arm/qcipa8994.sys |
| qcipa8994.sys | ARM64 | Kernel-mode driver (extension/path; PE metadata separately verified) | PLATFORM.SOC_QC899X.LATE_SOC/arm64/qcipa8994.sys |
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Wave/arm/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Wave/arm/luvcr120.dll |
| ProxyAPO.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Wave/arm/ProxyAPO.dll |
| lavcp120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Wave/arm64/lavcp120.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Wave/arm64/lavcr120.dll |
| ProxyAPO.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/Wave/arm64/ProxyAPO.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm/luvcr120.dll |
| qccium8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm/qccium8994.dll |
| qcsium8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm/qcsium8994.dll |
| qsocketipcrum8994.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm/qsocketipcrum8994.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm64/lavcr120.dll |
| qccium8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm64/qccium8994.dll |
| qcsium8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm64/qcsium8994.dll |
| qsocketipcrum8994.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/Cellular/IPCRouter/arm64/qsocketipcrum8994.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/GPS/lavcr120.dll |
| qcgnss.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Drivers/GPS/qcgnss.dll |
| luvcp120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/arm/luvcp120.dll |
| luvcr120.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/arm/luvcr120.dll |
| QCListenSoundModel.dll | ARM32 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/arm/QCListenSoundModel.dll |
| lavcp120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/arm64/lavcp120.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/arm64/lavcr120.dll |
| QCListenSoundModel.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/arm64/QCListenSoundModel.dll |
| cmnet.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Services/GPS/cmnet.dll |
| CmOemUtil.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Services/GPS/CmOemUtil.dll |
| lavcr120.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Services/GPS/lavcr120.dll |
| QcGnssSvc.dll | ARM64 | User-mode driver/library (DLL) | PLATFORM.SOC_QC899X.MMO/Services/GPS/QcGnssSvc.dll |
| ApplicationProvisioner.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.BASE/Setup/arm/ApplicationProvisioner.exe |
| devcon.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.BASE/Setup/arm/devcon.exe |
| SilentProvisioner.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.BASE/Setup/arm/SilentProvisioner.exe |
| SilentProvisionerL.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.BASE/Setup/arm/SilentProvisionerL.exe |
| ApplicationProvisioner.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.BASE/Setup/arm64/ApplicationProvisioner.exe |
| devcon.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.BASE/Setup/arm64/devcon.exe |
| SilentProvisioner.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.BASE/Setup/arm64/SilentProvisioner.exe |
| SilentProvisionerL.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.BASE/Setup/arm64/SilentProvisionerL.exe |
| Microsoft.Toolkit.Win32.UI.XamlHost.dll | x86 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Tools/Dock/Microsoft.Toolkit.Win32.UI.XamlHost.dll |
| FMInterfaceSvc.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/FMRadio/arm/FMInterfaceSvc.exe |
| FMInterfaceSvc.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/FMRadio/arm64/FMInterfaceSvc.exe |
| MMODeviceProvisioningPartitionService.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/arm/MMODeviceProvisioningPartitionService.exe |
| MobileAmbientLightService.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/arm/MobileAmbientLightService.exe |
| MobileFrequencyModulationService.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/arm/MobileFrequencyModulationService.exe |
| QualcommLegacyAdrenoInitializationService.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/arm/QualcommLegacyAdrenoInitializationService.exe |
| MMODeviceProvisioningPartitionService.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/arm64/MMODeviceProvisioningPartitionService.exe |
| MobileAmbientLightService.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/arm64/MobileAmbientLightService.exe |
| MobileFrequencyModulationService.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/arm64/MobileFrequencyModulationService.exe |
| QualcommLegacyAdrenoInitializationService.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/arm64/QualcommLegacyAdrenoInitializationService.exe |
| MMOPanelColorProfileService.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/arm/MMOPanelColorProfileService.exe |
| MobileAutoRotationService.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/arm/MobileAutoRotationService.exe |
| MMOPanelColorProfileService.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/arm64/MMOPanelColorProfileService.exe |
| MobileAutoRotationService.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/arm64/MobileAutoRotationService.exe |
| Mtp.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/Mtp.dll |
| MtpDbService.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/MtpDbService.dll |
| MtpEtwResources.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/MtpEtwResources.dll |
| MtpSvc.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/MtpSvc.dll |
| AgHostSvcs.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/AgHostSvcs.dll |
| AppChromeAPI.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/AppChromeAPI.dll |
| BNSClient.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/BNSClient.dll |
| BNSErr.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/BNSErr.dll |
| CallsSettings.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/CallsSettings.dll |
| certvalidator.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/certvalidator.dll |
| cmnet.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/cmnet.dll |
| CommonUtils.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/CommonUtils.dll |
| CommsAssistantModeUtilRes.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/CommsAssistantModeUtilRes.dll |
| CommsPlatformHelperUtil.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/CommsPlatformHelperUtil.dll |
| CommsTimeUtil.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/CommsTimeUtil.dll |
| CommsTimeUtilRes.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/CommsTimeUtilRes.dll |
| CspIms.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/CspIms.dll |
| dwmmobile.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/dwmmobile.dll |
| EmClient.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/EmClient.dll |
| EmSvcs.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/EmSvcs.dll |
| epd.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/epd.dll |
| errorhandlingext.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/errorhandlingext.dll |
| eventsnd.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/eventsnd.dll |
| MediaService.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/MediaService.dll |
| MessagingDataModel.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/MessagingDataModel.dll |
| MessagingMmsProvisioning.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/MessagingMmsProvisioning.dll |
| MessagingMmsTransport.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/MessagingMmsTransport.exe |
| MessagingMmsWapPushClient.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/MessagingMmsWapPushClient.exe |
| MessagingProviders.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/MessagingProviders.dll |
| MessagingRes.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/MessagingRes.dll |
| MessagingSettingsHandlers.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/MessagingSettingsHandlers.dll |
| MessagingSiSlClient.exe | ARM32 | Executable/tool | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/MessagingSiSlClient.exe |
| MessagingSmsTransport.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/MessagingSmsTransport.dll |
| ModemConfigCsp.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/ModemConfigCsp.dll |
| napdefnodeprocessor.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/napdefnodeprocessor.dll |
| phoneinfo.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/phoneinfo.dll |
| PhoneVoicemail.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/PhoneVoicemail.dll |
| PlatformInterop.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/PlatformInterop.dll |
| ShellChromeAPI.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/ShellChromeAPI.dll |
| SimPhonebookOM.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/SimPhonebookOM.dll |
| slh.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/slh.dll |
| SprintCSP.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/SprintCSP.dll |
| SyncPhoneUtil.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/SyncPhoneUtil.dll |
| TaskHostCore.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/TaskHostCore.dll |
| TaskHostSvcs.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/TaskHostSvcs.dll |
| uixmobile.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/uixmobile.dll |
| uixmobileres.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/uixmobileres.dll |
| uixn.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/uixn.dll |
| uixrender.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/uixrender.dll |
| uixsup.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/uixsup.dll |
| uixwer.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/uixwer.dll |
| UtkService.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/UtkService.dll |
| wpcoreutil.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/wpcoreutil.dll |
| wpglobutil.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/wpglobutil.dll |
| YPerfHealthLogger.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/YPerfHealthLogger.dll |
| ZMediaQueueClient.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/ZMediaQueueClient.dll |
| ZTrace.dll | ARM32 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/ZTrace.dll |
| AgHostSvcs.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/AgHostSvcs.dll |
| AppChromeAPI.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/AppChromeAPI.dll |
| BNSClient.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/BNSClient.dll |
| BNSErr.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/BNSErr.dll |
| CallsSettings.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/CallsSettings.dll |
| certvalidator.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/certvalidator.dll |
| cmnet.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/cmnet.dll |
| CommonUtils.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/CommonUtils.dll |
| CommsAssistantModeUtilRes.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/CommsAssistantModeUtilRes.dll |
| CommsPlatformHelperUtil.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/CommsPlatformHelperUtil.dll |
| CommsTimeUtil.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/CommsTimeUtil.dll |
| CommsTimeUtilRes.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/CommsTimeUtilRes.dll |
| CspIms.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/CspIms.dll |
| dwmmobile.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/dwmmobile.dll |
| EmClient.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/EmClient.dll |
| EmSvcs.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/EmSvcs.dll |
| epd.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/epd.dll |
| errorhandlingext.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/errorhandlingext.dll |
| eventsnd.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/eventsnd.dll |
| MediaService.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MediaService.dll |
| MessagingDataModel.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MessagingDataModel.dll |
| MessagingMmsProvisioning.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MessagingMmsProvisioning.dll |
| MessagingMmsTransport.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MessagingMmsTransport.exe |
| MessagingMmsWapPushClient.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MessagingMmsWapPushClient.exe |
| MessagingProviders.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MessagingProviders.dll |
| MessagingRes.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MessagingRes.dll |
| MessagingSettingsHandlers.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MessagingSettingsHandlers.dll |
| MessagingSiSlClient.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MessagingSiSlClient.exe |
| MessagingSmsTransport.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MessagingSmsTransport.dll |
| MobileNetworkingService.exe | ARM64 | Executable/tool | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/MobileNetworkingService.exe |
| ModemConfigCsp.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/ModemConfigCsp.dll |
| napdefnodeprocessor.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/napdefnodeprocessor.dll |
| phoneinfo.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/phoneinfo.dll |
| PhoneProviders.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/PhoneProviders.dll |
| PhoneVoicemail.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/PhoneVoicemail.dll |
| PlatformInterop.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/PlatformInterop.dll |
| ShellChromeAPI.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/ShellChromeAPI.dll |
| SimPhonebookOM.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/SimPhonebookOM.dll |
| slh.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/slh.dll |
| SprintCSP.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/SprintCSP.dll |
| SyncPhoneUtil.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/SyncPhoneUtil.dll |
| TaskHostCore.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/TaskHostCore.dll |
| TaskHostSvcs.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/TaskHostSvcs.dll |
| uixmobile.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/uixmobile.dll |
| uixmobileres.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/uixmobileres.dll |
| uixn.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/uixn.dll |
| uixrender.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/uixrender.dll |
| uixsup.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/uixsup.dll |
| uixwer.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/uixwer.dll |
| UtkService.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/UtkService.dll |
| wpcoreutil.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/wpcoreutil.dll |
| wpglobutil.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/wpglobutil.dll |
| YPerfHealthLogger.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/YPerfHealthLogger.dll |
| ZMediaQueueClient.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/ZMediaQueueClient.dll |
| ZTrace.dll | ARM64 | User-mode driver/library (DLL) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/ZTrace.dll |

### UEFI/Firmware — Original FFU (5)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| nvm_tlv_3.0.bin | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | nvm_tlv_3.0.bin |
| nvm_tlv_3.2.bin | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | nvm_tlv_3.2.bin |
| rampatch_tlv_3.0.tlv | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | rampatch_tlv_3.0.tlv |
| rampatch_tlv_3.2.tlv | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | rampatch_tlv_3.2.tlv |
| SynaFWVendor1.img | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | SynaFWVendor1.img |

### UEFI/Firmware — WOA downloaded (265)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| 950 XL.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | Deployment-Scripts/Lumia/Extra/UEFI Update/950 XL.txt |
| 950.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | Deployment-Scripts/Lumia/Extra/UEFI Update/950.txt |
| Codec_cal_8994.acdb | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/ACSP/Codec_cal_8994.acdb |
| General_cal_8994.acdb | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/ACSP/General_cal_8994.acdb |
| Global_cal_8994.acdb | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/ACSP/Global_cal_8994.acdb |
| Handset_cal_8994.acdb | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/ACSP/Handset_cal_8994.acdb |
| Hdmi_cal_8994.acdb | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/ACSP/Hdmi_cal_8994.acdb |
| Headset_cal_8994.acdb | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/ACSP/Headset_cal_8994.acdb |
| Speaker_cal_8994.acdb | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/ACSP/Speaker_cal_8994.acdb |
| qccpe8994.mbn | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/AUDDEV/qccpe8994.mbn |
| nvm_tlv_3.0.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Bluetooth/nvm_tlv_3.0.bin |
| nvm_tlv_3.2.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Bluetooth/nvm_tlv_3.2.bin |
| rampatch_tlv_3.0.tlv | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Bluetooth/rampatch_tlv_3.0.tlv |
| rampatch_tlv_3.2.tlv | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Bluetooth/rampatch_tlv_3.2.tlv |
| qcvss8994.mbn | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Graphics/DX/qcvss8994.mbn |
| qcadsp8994.mbn | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Subsystems/qcadsp8994.mbn |
| qcdsp1v28994.mbn | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Subsystems/qcdsp1v28994.mbn |
| qcdsp28994.mbn | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Subsystems/qcdsp28994.mbn |
| SynaFWVendor1.img | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Touch/SynaFWVendor1.img |
| MSM8994.UEFI.Lumia.950.XL.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/MSM8994.UEFI.Lumia.950.XL.json |
| UEFI Loader for 8992 and 8994.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/UEFI Loader for 8992 and 8994.json |
| UEFI.elf | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/ELF/UEFI.elf |
| 0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8B.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BScsiBus/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8B.ffs |
| 0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8B.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BScsiBus/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8B.ffs.txt |
| 0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8B.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8BScsiBus/0167CCC4-D0F7-4f21-A3EF-9E64B7CDCE8B.map |
| 058f0796-85a9-4cfa-8b84-04bd0d218ddb.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/058f0796-85a9-4cfa-8b84-04bd0d218ddbPCIExpressConfiguratorDxe/058f0796-85a9-4cfa-8b84-04bd0d218ddb.ffs |
| 058f0796-85a9-4cfa-8b84-04bd0d218ddb.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/058f0796-85a9-4cfa-8b84-04bd0d218ddbPCIExpressConfiguratorDxe/058f0796-85a9-4cfa-8b84-04bd0d218ddb.ffs.txt |
| 058f0796-85a9-4cfa-8b84-04bd0d218ddb.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/058f0796-85a9-4cfa-8b84-04bd0d218ddbPCIExpressConfiguratorDxe/058f0796-85a9-4cfa-8b84-04bd0d218ddb.map |
| 0A66E322-3740-4cce-AD62-BD172CECCA35.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/0A66E322-3740-4cce-AD62-BD172CECCA35ScsiDisk/0A66E322-3740-4cce-AD62-BD172CECCA35.ffs |
| 0A66E322-3740-4cce-AD62-BD172CECCA35.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/0A66E322-3740-4cce-AD62-BD172CECCA35ScsiDisk/0A66E322-3740-4cce-AD62-BD172CECCA35.ffs.txt |
| 0A66E322-3740-4cce-AD62-BD172CECCA35.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/0A66E322-3740-4cce-AD62-BD172CECCA35ScsiDisk/0A66E322-3740-4cce-AD62-BD172CECCA35.map |
| 16036A73-E8EF-46D0-953C-9B8E96527D13.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/16036A73-E8EF-46D0-953C-9B8E96527D13Reset/16036A73-E8EF-46D0-953C-9B8E96527D13.ffs |
| 16036A73-E8EF-46D0-953C-9B8E96527D13.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/16036A73-E8EF-46D0-953C-9B8E96527D13Reset/16036A73-E8EF-46D0-953C-9B8E96527D13.ffs.txt |
| 16036A73-E8EF-46D0-953C-9B8E96527D13.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/16036A73-E8EF-46D0-953C-9B8E96527D13Reset/16036A73-E8EF-46D0-953C-9B8E96527D13.map |
| 1FA1F39E-FEFF-4aae-BD7B-38A070A3B609.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609PartitionDxe/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609.ffs |
| 1FA1F39E-FEFF-4aae-BD7B-38A070A3B609.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609PartitionDxe/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609.ffs.txt |
| 1FA1F39E-FEFF-4aae-BD7B-38A070A3B609.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609PartitionDxe/1FA1F39E-FEFF-4aae-BD7B-38A070A3B609.map |
| 30aa890e-af4b-4c90-a421-19d1d845d687.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/30aa890e-af4b-4c90-a421-19d1d845d687RuntimeMemoryConfigDxe/30aa890e-af4b-4c90-a421-19d1d845d687.ffs |
| 30aa890e-af4b-4c90-a421-19d1d845d687.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/30aa890e-af4b-4c90-a421-19d1d845d687RuntimeMemoryConfigDxe/30aa890e-af4b-4c90-a421-19d1d845d687.ffs.txt |
| 30aa890e-af4b-4c90-a421-19d1d845d687.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/30aa890e-af4b-4c90-a421-19d1d845d687RuntimeMemoryConfigDxe/30aa890e-af4b-4c90-a421-19d1d845d687.map |
| 348C4D62-BFBD-4882-9ECE-C80BB1C4783B.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/348C4D62-BFBD-4882-9ECE-C80BB1C4783BHiiDatabase/348C4D62-BFBD-4882-9ECE-C80BB1C4783B.ffs |
| 348C4D62-BFBD-4882-9ECE-C80BB1C4783B.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/348C4D62-BFBD-4882-9ECE-C80BB1C4783BHiiDatabase/348C4D62-BFBD-4882-9ECE-C80BB1C4783B.ffs.txt |
| 348C4D62-BFBD-4882-9ECE-C80BB1C4783B.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/348C4D62-BFBD-4882-9ECE-C80BB1C4783BHiiDatabase/348C4D62-BFBD-4882-9ECE-C80BB1C4783B.map |
| 36BCBC50-2FD8-42D8-9A52-F215BC158A1B.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSsbiDxe/36BCBC50-2FD8-42D8-9A52-F215BC158A1B.ffs |
| 36BCBC50-2FD8-42D8-9A52-F215BC158A1B.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSsbiDxe/36BCBC50-2FD8-42D8-9A52-F215BC158A1B.ffs.txt |
| 36BCBC50-2FD8-42D8-9A52-F215BC158A1B.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/36BCBC50-2FD8-42D8-9A52-F215BC158A1BSsbiDxe/36BCBC50-2FD8-42D8-9A52-F215BC158A1B.map |
| 39A24CF8-411E-48EB-8BEA-3ED07327F400.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/39A24CF8-411E-48EB-8BEA-3ED07327F400GenericKeypadDeviceDxe/39A24CF8-411E-48EB-8BEA-3ED07327F400.ffs |
| 39A24CF8-411E-48EB-8BEA-3ED07327F400.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/39A24CF8-411E-48EB-8BEA-3ED07327F400GenericKeypadDeviceDxe/39A24CF8-411E-48EB-8BEA-3ED07327F400.ffs.txt |
| 39A24CF8-411E-48EB-8BEA-3ED07327F400.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/39A24CF8-411E-48EB-8BEA-3ED07327F400GenericKeypadDeviceDxe/39A24CF8-411E-48EB-8BEA-3ED07327F400.map |
| 3A732816-39DF-4AB8-963C-E9D93D42F025.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/3A732816-39DF-4AB8-963C-E9D93D42F025GpioTlmmInterruptDxe/3A732816-39DF-4AB8-963C-E9D93D42F025.ffs |
| 3A732816-39DF-4AB8-963C-E9D93D42F025.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/3A732816-39DF-4AB8-963C-E9D93D42F025GpioTlmmInterruptDxe/3A732816-39DF-4AB8-963C-E9D93D42F025.ffs.txt |
| 3A732816-39DF-4AB8-963C-E9D93D42F025.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/3A732816-39DF-4AB8-963C-E9D93D42F025GpioTlmmInterruptDxe/3A732816-39DF-4AB8-963C-E9D93D42F025.map |
| 3EBA1869-45CA-41E1-AD6B-40BA8012A538.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/3EBA1869-45CA-41E1-AD6B-40BA8012A538ClockDxe/3EBA1869-45CA-41E1-AD6B-40BA8012A538.ffs |
| 3EBA1869-45CA-41E1-AD6B-40BA8012A538.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/3EBA1869-45CA-41E1-AD6B-40BA8012A538ClockDxe/3EBA1869-45CA-41E1-AD6B-40BA8012A538.ffs.txt |
| 3EBA1869-45CA-41E1-AD6B-40BA8012A538.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/3EBA1869-45CA-41E1-AD6B-40BA8012A538ClockDxe/3EBA1869-45CA-41E1-AD6B-40BA8012A538.map |
| 408edcec-cf6d-477c-a5a8-b4844e3de281.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/408edcec-cf6d-477c-a5a8-b4844e3de281ConSplitterDxe/408edcec-cf6d-477c-a5a8-b4844e3de281.ffs |
| 408edcec-cf6d-477c-a5a8-b4844e3de281.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/408edcec-cf6d-477c-a5a8-b4844e3de281ConSplitterDxe/408edcec-cf6d-477c-a5a8-b4844e3de281.ffs.txt |
| 408edcec-cf6d-477c-a5a8-b4844e3de281.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/408edcec-cf6d-477c-a5a8-b4844e3de281ConSplitterDxe/408edcec-cf6d-477c-a5a8-b4844e3de281.map |
| 42857F0A-13F2-4B21-8A23-53D3F714B840.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/42857F0A-13F2-4B21-8A23-53D3F714B840CapsuleRuntimeDxe/42857F0A-13F2-4B21-8A23-53D3F714B840.ffs |
| 42857F0A-13F2-4B21-8A23-53D3F714B840.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/42857F0A-13F2-4B21-8A23-53D3F714B840CapsuleRuntimeDxe/42857F0A-13F2-4B21-8A23-53D3F714B840.ffs.txt |
| 42857F0A-13F2-4B21-8A23-53D3F714B840.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/42857F0A-13F2-4B21-8A23-53D3F714B840CapsuleRuntimeDxe/42857F0A-13F2-4B21-8A23-53D3F714B840.map |
| 462CAA21-7614-4503-836E-8AB6F4662331.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/462CAA21-7614-4503-836E-8AB6F4662331UiApp/462CAA21-7614-4503-836E-8AB6F4662331.ffs |
| 462CAA21-7614-4503-836E-8AB6F4662331.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/462CAA21-7614-4503-836E-8AB6F4662331UiApp/462CAA21-7614-4503-836E-8AB6F4662331.ffs.txt |
| 462CAA21-7614-4503-836E-8AB6F4662331.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/462CAA21-7614-4503-836E-8AB6F4662331UiApp/462CAA21-7614-4503-836E-8AB6F4662331.map |
| 463C9415-765B-4AE8-9B1A-AA5C6ECB2892.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/463C9415-765B-4AE8-9B1A-AA5C6ECB2892KeypadDxe/463C9415-765B-4AE8-9B1A-AA5C6ECB2892.ffs |
| 463C9415-765B-4AE8-9B1A-AA5C6ECB2892.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/463C9415-765B-4AE8-9B1A-AA5C6ECB2892KeypadDxe/463C9415-765B-4AE8-9B1A-AA5C6ECB2892.ffs.txt |
| 463C9415-765B-4AE8-9B1A-AA5C6ECB2892.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/463C9415-765B-4AE8-9B1A-AA5C6ECB2892KeypadDxe/463C9415-765B-4AE8-9B1A-AA5C6ECB2892.map |
| 480C5DE7-8A8A-4675-9EC1-38BB5257D923.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/480C5DE7-8A8A-4675-9EC1-38BB5257D923SpmiDxe/480C5DE7-8A8A-4675-9EC1-38BB5257D923.ffs |
| 480C5DE7-8A8A-4675-9EC1-38BB5257D923.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/480C5DE7-8A8A-4675-9EC1-38BB5257D923SpmiDxe/480C5DE7-8A8A-4675-9EC1-38BB5257D923.ffs.txt |
| 480C5DE7-8A8A-4675-9EC1-38BB5257D923.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/480C5DE7-8A8A-4675-9EC1-38BB5257D923SpmiDxe/480C5DE7-8A8A-4675-9EC1-38BB5257D923.map |
| 4C6E0267-C77D-410D-8100-1495911A989D.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/4C6E0267-C77D-410D-8100-1495911A989DMetronomeDxe/4C6E0267-C77D-410D-8100-1495911A989D.ffs |
| 4C6E0267-C77D-410D-8100-1495911A989D.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/4C6E0267-C77D-410D-8100-1495911A989DMetronomeDxe/4C6E0267-C77D-410D-8100-1495911A989D.ffs.txt |
| 4C6E0267-C77D-410D-8100-1495911A989D.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/4C6E0267-C77D-410D-8100-1495911A989DMetronomeDxe/4C6E0267-C77D-410D-8100-1495911A989D.map |
| 50A15B6F-E3A9-4192-9640-369CB367C4DE.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/50A15B6F-E3A9-4192-9640-369CB367C4DESmBiosTableDxe/50A15B6F-E3A9-4192-9640-369CB367C4DE.ffs |
| 50A15B6F-E3A9-4192-9640-369CB367C4DE.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/50A15B6F-E3A9-4192-9640-369CB367C4DESmBiosTableDxe/50A15B6F-E3A9-4192-9640-369CB367C4DE.ffs.txt |
| 50A15B6F-E3A9-4192-9640-369CB367C4DE.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/50A15B6F-E3A9-4192-9640-369CB367C4DESmBiosTableDxe/50A15B6F-E3A9-4192-9640-369CB367C4DE.map |
| 51ccf399-4fdf-4e55-a45b-e123f84d456a.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/51ccf399-4fdf-4e55-a45b-e123f84d456aConPlatformDxe/51ccf399-4fdf-4e55-a45b-e123f84d456a.ffs |
| 51ccf399-4fdf-4e55-a45b-e123f84d456a.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/51ccf399-4fdf-4e55-a45b-e123f84d456aConPlatformDxe/51ccf399-4fdf-4e55-a45b-e123f84d456a.ffs.txt |
| 51ccf399-4fdf-4e55-a45b-e123f84d456a.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/51ccf399-4fdf-4e55-a45b-e123f84d456aConPlatformDxe/51ccf399-4fdf-4e55-a45b-e123f84d456a.map |
| 56C743C0-499B-4734-9BE3-24ABFB1BB8E3.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/56C743C0-499B-4734-9BE3-24ABFB1BB8E3GpioTlmmDxe/56C743C0-499B-4734-9BE3-24ABFB1BB8E3.ffs |
| 56C743C0-499B-4734-9BE3-24ABFB1BB8E3.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/56C743C0-499B-4734-9BE3-24ABFB1BB8E3GpioTlmmDxe/56C743C0-499B-4734-9BE3-24ABFB1BB8E3.ffs.txt |
| 56C743C0-499B-4734-9BE3-24ABFB1BB8E3.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/56C743C0-499B-4734-9BE3-24ABFB1BB8E3GpioTlmmDxe/56C743C0-499B-4734-9BE3-24ABFB1BB8E3.map |
| 5ADB020E-F758-4B04-A2F6-962E5F6BE4CB.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBI2cQupDxe/5ADB020E-F758-4B04-A2F6-962E5F6BE4CB.ffs |
| 5ADB020E-F758-4B04-A2F6-962E5F6BE4CB.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBI2cQupDxe/5ADB020E-F758-4B04-A2F6-962E5F6BE4CB.ffs.txt |
| 5ADB020E-F758-4B04-A2F6-962E5F6BE4CB.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/5ADB020E-F758-4B04-A2F6-962E5F6BE4CBI2cQupDxe/5ADB020E-F758-4B04-A2F6-962E5F6BE4CB.map |
| 5af45c60-a0cd-4aab-b6f4-b1c07c347ad7.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/5af45c60-a0cd-4aab-b6f4-b1c07c347ad7FVMAIN/5af45c60-a0cd-4aab-b6f4-b1c07c347ad7.ffs |
| 5af45c60-a0cd-4aab-b6f4-b1c07c347ad7.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/5af45c60-a0cd-4aab-b6f4-b1c07c347ad7FVMAIN/5af45c60-a0cd-4aab-b6f4-b1c07c347ad7.ffs.txt |
| 5af45c60-a0cd-4aab-b6f4-b1c07c347ad8.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/5af45c60-a0cd-4aab-b6f4-b1c07c347ad8FVMAIN/5af45c60-a0cd-4aab-b6f4-b1c07c347ad8.ffs |
| 5af45c60-a0cd-4aab-b6f4-b1c07c347ad8.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/5af45c60-a0cd-4aab-b6f4-b1c07c347ad8FVMAIN/5af45c60-a0cd-4aab-b6f4-b1c07c347ad8.ffs.txt |
| 5fdf5e3c-6b70-4acc-8330-63a673924a46.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/5fdf5e3c-6b70-4acc-8330-63a673924a46FVMAIN/5fdf5e3c-6b70-4acc-8330-63a673924a46.ffs |
| 5fdf5e3c-6b70-4acc-8330-63a673924a46.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/5fdf5e3c-6b70-4acc-8330-63a673924a46FVMAIN/5fdf5e3c-6b70-4acc-8330-63a673924a46.ffs.txt |
| 6914BF99-1BAB-4042-A266-B206374E0239.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/6914BF99-1BAB-4042-A266-B206374E0239BamDxe/6914BF99-1BAB-4042-A266-B206374E0239.ffs |
| 6914BF99-1BAB-4042-A266-B206374E0239.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6914BF99-1BAB-4042-A266-B206374E0239BamDxe/6914BF99-1BAB-4042-A266-B206374E0239.ffs.txt |
| 6914BF99-1BAB-4042-A266-B206374E0239.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6914BF99-1BAB-4042-A266-B206374E0239BamDxe/6914BF99-1BAB-4042-A266-B206374E0239.map |
| 6AF42ED6-2B48-4433-8385-A5D400409254.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/6AF42ED6-2B48-4433-8385-A5D400409254BoardDxe/6AF42ED6-2B48-4433-8385-A5D400409254.ffs |
| 6AF42ED6-2B48-4433-8385-A5D400409254.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6AF42ED6-2B48-4433-8385-A5D400409254BoardDxe/6AF42ED6-2B48-4433-8385-A5D400409254.ffs.txt |
| 6AF42ED6-2B48-4433-8385-A5D400409254.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6AF42ED6-2B48-4433-8385-A5D400409254BoardDxe/6AF42ED6-2B48-4433-8385-A5D400409254.map |
| 6B38F7B4-AD98-40e9-9093-ACA2B5A253C4.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4DiskIoDxe/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4.ffs |
| 6B38F7B4-AD98-40e9-9093-ACA2B5A253C4.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4DiskIoDxe/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4.ffs.txt |
| 6B38F7B4-AD98-40e9-9093-ACA2B5A253C4.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4DiskIoDxe/6B38F7B4-AD98-40e9-9093-ACA2B5A253C4.map |
| 6D33944A-EC75-4855-A54D-809C75241F6C.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/6D33944A-EC75-4855-A54D-809C75241F6CBdsDxe/6D33944A-EC75-4855-A54D-809C75241F6C.ffs |
| 6D33944A-EC75-4855-A54D-809C75241F6C.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6D33944A-EC75-4855-A54D-809C75241F6CBdsDxe/6D33944A-EC75-4855-A54D-809C75241F6C.ffs.txt |
| 6D33944A-EC75-4855-A54D-809C75241F6C.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/6D33944A-EC75-4855-A54D-809C75241F6CBdsDxe/6D33944A-EC75-4855-A54D-809C75241F6C.map |
| 79E4A61C-ED73-4312-94FE-E3E7563362A9.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/79E4A61C-ED73-4312-94FE-E3E7563362A9PrintDxe/79E4A61C-ED73-4312-94FE-E3E7563362A9.ffs |
| 79E4A61C-ED73-4312-94FE-E3E7563362A9.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/79E4A61C-ED73-4312-94FE-E3E7563362A9PrintDxe/79E4A61C-ED73-4312-94FE-E3E7563362A9.ffs.txt |
| 79E4A61C-ED73-4312-94FE-E3E7563362A9.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/79E4A61C-ED73-4312-94FE-E3E7563362A9PrintDxe/79E4A61C-ED73-4312-94FE-E3E7563362A9.map |
| 7E374E25-8E01-4FEE-87F2-390C23C606CD.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CD.ffs |
| 7E374E25-8E01-4FEE-87F2-390C23C606CD.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CD.ffs.txt |
| 80CF7257-87AB-47f9-A3FE-D50B76D89541.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/80CF7257-87AB-47f9-A3FE-D50B76D89541PcdDxe/80CF7257-87AB-47f9-A3FE-D50B76D89541.ffs |
| 80CF7257-87AB-47f9-A3FE-D50B76D89541.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/80CF7257-87AB-47f9-A3FE-D50B76D89541PcdDxe/80CF7257-87AB-47f9-A3FE-D50B76D89541.ffs.txt |
| 80CF7257-87AB-47f9-A3FE-D50B76D89541.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/80CF7257-87AB-47f9-A3FE-D50B76D89541PcdDxe/80CF7257-87AB-47f9-A3FE-D50B76D89541.map |
| 826F75D7-0934-4B02-98B9-6FFD287CFE04.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/826F75D7-0934-4B02-98B9-6FFD287CFE04Pm8x41Dxe/826F75D7-0934-4B02-98B9-6FFD287CFE04.ffs |
| 826F75D7-0934-4B02-98B9-6FFD287CFE04.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/826F75D7-0934-4B02-98B9-6FFD287CFE04Pm8x41Dxe/826F75D7-0934-4B02-98B9-6FFD287CFE04.ffs.txt |
| 826F75D7-0934-4B02-98B9-6FFD287CFE04.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/826F75D7-0934-4B02-98B9-6FFD287CFE04Pm8x41Dxe/826F75D7-0934-4B02-98B9-6FFD287CFE04.map |
| 891F2B63-4ED3-4305-A660-016D02810541.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/891F2B63-4ED3-4305-A660-016D02810541MMCHS/891F2B63-4ED3-4305-A660-016D02810541.ffs |
| 891F2B63-4ED3-4305-A660-016D02810541.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/891F2B63-4ED3-4305-A660-016D02810541MMCHS/891F2B63-4ED3-4305-A660-016D02810541.ffs.txt |
| 891F2B63-4ED3-4305-A660-016D02810541.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/891F2B63-4ED3-4305-A660-016D02810541MMCHS/891F2B63-4ED3-4305-A660-016D02810541.map |
| 8AF09F13-44C5-96EC-1437-DD899CB5EE5D.efi | ARM64 | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/8AF09F13-44C5-96EC-1437-DD899CB5EE5DSec/8AF09F13-44C5-96EC-1437-DD899CB5EE5D.efi |
| 8AF09F13-44C5-96EC-1437-DD899CB5EE5D.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/8AF09F13-44C5-96EC-1437-DD899CB5EE5DSec/8AF09F13-44C5-96EC-1437-DD899CB5EE5D.ffs |
| 8AF09F13-44C5-96EC-1437-DD899CB5EE5D.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/8AF09F13-44C5-96EC-1437-DD899CB5EE5DSec/8AF09F13-44C5-96EC-1437-DD899CB5EE5D.ffs.txt |
| 8AF09F13-44C5-96EC-1437-DD899CB5EE5D.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/8AF09F13-44C5-96EC-1437-DD899CB5EE5DSec/8AF09F13-44C5-96EC-1437-DD899CB5EE5D.map |
| 8AF09F13-44C5-96EC-1437-DD899CB5EE5D.stripped | ARM64 | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/8AF09F13-44C5-96EC-1437-DD899CB5EE5DSec/8AF09F13-44C5-96EC-1437-DD899CB5EE5D.stripped |
| 8AF09F13-44C5-96EC-1437-DD899CB5EE5DTe.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/8AF09F13-44C5-96EC-1437-DD899CB5EE5DSec/8AF09F13-44C5-96EC-1437-DD899CB5EE5DTe.raw |
| 93be6759-7d1a-4d69-986d-d78e54c9f930.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/93be6759-7d1a-4d69-986d-d78e54c9f930BootSplashApp/93be6759-7d1a-4d69-986d-d78e54c9f930.ffs |
| 93be6759-7d1a-4d69-986d-d78e54c9f930.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/93be6759-7d1a-4d69-986d-d78e54c9f930BootSplashApp/93be6759-7d1a-4d69-986d-d78e54c9f930.ffs.txt |
| 93be6759-7d1a-4d69-986d-d78e54c9f930.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/93be6759-7d1a-4d69-986d-d78e54c9f930BootSplashApp/93be6759-7d1a-4d69-986d-d78e54c9f930.map |
| 961578FE-B6B7-44c3-AF35-6BC705CD2B1F.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/961578FE-B6B7-44c3-AF35-6BC705CD2B1FFat/961578FE-B6B7-44c3-AF35-6BC705CD2B1F.ffs |
| 961578FE-B6B7-44c3-AF35-6BC705CD2B1F.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/961578FE-B6B7-44c3-AF35-6BC705CD2B1FFat/961578FE-B6B7-44c3-AF35-6BC705CD2B1F.ffs.txt |
| 961578FE-B6B7-44c3-AF35-6BC705CD2B1F.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/961578FE-B6B7-44c3-AF35-6BC705CD2B1FFat/961578FE-B6B7-44c3-AF35-6BC705CD2B1F.map |
| 9622E42C-8E38-4a08-9E8F-54F784652F6B.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/9622E42C-8E38-4a08-9E8F-54F784652F6BAcpiTableDxe/9622E42C-8E38-4a08-9E8F-54F784652F6B.ffs |
| 9622E42C-8E38-4a08-9E8F-54F784652F6B.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9622E42C-8E38-4a08-9E8F-54F784652F6BAcpiTableDxe/9622E42C-8E38-4a08-9E8F-54F784652F6B.ffs.txt |
| 9622E42C-8E38-4a08-9E8F-54F784652F6B.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9622E42C-8E38-4a08-9E8F-54F784652F6BAcpiTableDxe/9622E42C-8E38-4a08-9E8F-54F784652F6B.map |
| 9B28C01F-29B8-4EB1-AD7F-80D6A775528B.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/9B28C01F-29B8-4EB1-AD7F-80D6A775528BRpmDxe/9B28C01F-29B8-4EB1-AD7F-80D6A775528B.ffs |
| 9B28C01F-29B8-4EB1-AD7F-80D6A775528B.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9B28C01F-29B8-4EB1-AD7F-80D6A775528BRpmDxe/9B28C01F-29B8-4EB1-AD7F-80D6A775528B.ffs.txt |
| 9B28C01F-29B8-4EB1-AD7F-80D6A775528B.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9B28C01F-29B8-4EB1-AD7F-80D6A775528BRpmDxe/9B28C01F-29B8-4EB1-AD7F-80D6A775528B.map |
| 9B680FCE-AD6B-4F3A-B60B-F59899003443.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/9B680FCE-AD6B-4F3A-B60B-F59899003443DevicePathDxe/9B680FCE-AD6B-4F3A-B60B-F59899003443.ffs |
| 9B680FCE-AD6B-4F3A-B60B-F59899003443.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9B680FCE-AD6B-4F3A-B60B-F59899003443DevicePathDxe/9B680FCE-AD6B-4F3A-B60B-F59899003443.ffs.txt |
| 9B680FCE-AD6B-4F3A-B60B-F59899003443.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9B680FCE-AD6B-4F3A-B60B-F59899003443DevicePathDxe/9B680FCE-AD6B-4F3A-B60B-F59899003443.map |
| 9E21FD93-9C72-4c15-8C4B-E77F1DB2D792.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792FVMAIN_COMPACT/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792.ffs |
| 9E21FD93-9C72-4c15-8C4B-E77F1DB2D792.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792FVMAIN_COMPACT/9E21FD93-9C72-4c15-8C4B-E77F1DB2D792.ffs.txt |
| a4c429b1-046a-4e7d-afbc-c6988e8fe7cc.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/a4c429b1-046a-4e7d-afbc-c6988e8fe7ccFVMAIN_COMPACT/a4c429b1-046a-4e7d-afbc-c6988e8fe7cc.ffs |
| a4c429b1-046a-4e7d-afbc-c6988e8fe7cc.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/a4c429b1-046a-4e7d-afbc-c6988e8fe7ccFVMAIN_COMPACT/a4c429b1-046a-4e7d-afbc-c6988e8fe7cc.ffs.txt |
| AD608272-D07F-4964-801E-7BD3B7888652.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/AD608272-D07F-4964-801E-7BD3B7888652MonotonicCounterRuntimeDxe/AD608272-D07F-4964-801E-7BD3B7888652.ffs |
| AD608272-D07F-4964-801E-7BD3B7888652.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/AD608272-D07F-4964-801E-7BD3B7888652MonotonicCounterRuntimeDxe/AD608272-D07F-4964-801E-7BD3B7888652.ffs.txt |
| AD608272-D07F-4964-801E-7BD3B7888652.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/AD608272-D07F-4964-801E-7BD3B7888652MonotonicCounterRuntimeDxe/AD608272-D07F-4964-801E-7BD3B7888652.map |
| B336F62D-4135-4A55-AE4E-4971BBF0885D.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/B336F62D-4135-4A55-AE4E-4971BBF0885DRealTimeClock/B336F62D-4135-4A55-AE4E-4971BBF0885D.ffs |
| B336F62D-4135-4A55-AE4E-4971BBF0885D.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B336F62D-4135-4A55-AE4E-4971BBF0885DRealTimeClock/B336F62D-4135-4A55-AE4E-4971BBF0885D.ffs.txt |
| B336F62D-4135-4A55-AE4E-4971BBF0885D.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B336F62D-4135-4A55-AE4E-4971BBF0885DRealTimeClock/B336F62D-4135-4A55-AE4E-4971BBF0885D.map |
| B601F8C4-43B7-4784-95B1-F4226CB40CEE.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/B601F8C4-43B7-4784-95B1-F4226CB40CEERuntimeDxe/B601F8C4-43B7-4784-95B1-F4226CB40CEE.ffs |
| B601F8C4-43B7-4784-95B1-F4226CB40CEE.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B601F8C4-43B7-4784-95B1-F4226CB40CEERuntimeDxe/B601F8C4-43B7-4784-95B1-F4226CB40CEE.ffs.txt |
| B601F8C4-43B7-4784-95B1-F4226CB40CEE.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B601F8C4-43B7-4784-95B1-F4226CB40CEERuntimeDxe/B601F8C4-43B7-4784-95B1-F4226CB40CEE.map |
| B8D9777E-D72A-451F-9BDB-BAFB52A68415.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/B8D9777E-D72A-451F-9BDB-BAFB52A68415ArmCpuDxe/B8D9777E-D72A-451F-9BDB-BAFB52A68415.ffs |
| B8D9777E-D72A-451F-9BDB-BAFB52A68415.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B8D9777E-D72A-451F-9BDB-BAFB52A68415ArmCpuDxe/B8D9777E-D72A-451F-9BDB-BAFB52A68415.ffs.txt |
| B8D9777E-D72A-451F-9BDB-BAFB52A68415.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B8D9777E-D72A-451F-9BDB-BAFB52A68415ArmCpuDxe/B8D9777E-D72A-451F-9BDB-BAFB52A68415.map |
| B8E62775-BB0A-43f0-A843-5BE8B14F8CCD.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/B8E62775-BB0A-43f0-A843-5BE8B14F8CCDBootGraphicsResourceTableDxe/B8E62775-BB0A-43f0-A843-5BE8B14F8CCD.ffs |
| B8E62775-BB0A-43f0-A843-5BE8B14F8CCD.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B8E62775-BB0A-43f0-A843-5BE8B14F8CCDBootGraphicsResourceTableDxe/B8E62775-BB0A-43f0-A843-5BE8B14F8CCD.ffs.txt |
| B8E62775-BB0A-43f0-A843-5BE8B14F8CCD.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/B8E62775-BB0A-43f0-A843-5BE8B14F8CCDBootGraphicsResourceTableDxe/B8E62775-BB0A-43f0-A843-5BE8B14F8CCD.map |
| cb933912-df8f-4305-b1f9-7b44fa11395c.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/cb933912-df8f-4305-b1f9-7b44fa11395cAcpiPlatform/cb933912-df8f-4305-b1f9-7b44fa11395c.ffs |
| cb933912-df8f-4305-b1f9-7b44fa11395c.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/cb933912-df8f-4305-b1f9-7b44fa11395cAcpiPlatform/cb933912-df8f-4305-b1f9-7b44fa11395c.ffs.txt |
| cb933912-df8f-4305-b1f9-7b44fa11395c.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/cb933912-df8f-4305-b1f9-7b44fa11395cAcpiPlatform/cb933912-df8f-4305-b1f9-7b44fa11395c.map |
| CBD2E4D5-7068-4FF5-B462-9822B4AD8D60.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60VariableRuntimeDxe/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60.ffs |
| CBD2E4D5-7068-4FF5-B462-9822B4AD8D60.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60VariableRuntimeDxe/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60.ffs.txt |
| CBD2E4D5-7068-4FF5-B462-9822B4AD8D60.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60VariableRuntimeDxe/CBD2E4D5-7068-4FF5-B462-9822B4AD8D60.map |
| CCCB0C28-4B24-11d5-9A5A-0090273FC14D.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/CCCB0C28-4B24-11d5-9A5A-0090273FC14DGraphicsConsoleDxe/CCCB0C28-4B24-11d5-9A5A-0090273FC14D.ffs |
| CCCB0C28-4B24-11d5-9A5A-0090273FC14D.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/CCCB0C28-4B24-11d5-9A5A-0090273FC14DGraphicsConsoleDxe/CCCB0C28-4B24-11d5-9A5A-0090273FC14D.ffs.txt |
| CCCB0C28-4B24-11d5-9A5A-0090273FC14D.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/CCCB0C28-4B24-11d5-9A5A-0090273FC14DGraphicsConsoleDxe/CCCB0C28-4B24-11d5-9A5A-0090273FC14D.map |
| CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600EnglishDxe/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600.ffs |
| CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600EnglishDxe/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600.ffs.txt |
| CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600EnglishDxe/CD3BAFB6-50FB-4fe8-8E4E-AB74D2C1A600.map |
| D6A2CB7F-6A18-4e2f-B43B-9920A733700A.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/D6A2CB7F-6A18-4e2f-B43B-9920A733700ADxeCore/D6A2CB7F-6A18-4e2f-B43B-9920A733700A.ffs |
| D6A2CB7F-6A18-4e2f-B43B-9920A733700A.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/D6A2CB7F-6A18-4e2f-B43B-9920A733700ADxeCore/D6A2CB7F-6A18-4e2f-B43B-9920A733700A.ffs.txt |
| D6A2CB7F-6A18-4e2f-B43B-9920A733700A.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/D6A2CB7F-6A18-4e2f-B43B-9920A733700ADxeCore/D6A2CB7F-6A18-4e2f-B43B-9920A733700A.map |
| d78220d3-e5b5-4e80-a5b5-002948b4bb67.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/d78220d3-e5b5-4e80-a5b5-002948b4bb67PreLoaderDxe/d78220d3-e5b5-4e80-a5b5-002948b4bb67.ffs |
| d78220d3-e5b5-4e80-a5b5-002948b4bb67.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/d78220d3-e5b5-4e80-a5b5-002948b4bb67PreLoaderDxe/d78220d3-e5b5-4e80-a5b5-002948b4bb67.ffs.txt |
| d78220d3-e5b5-4e80-a5b5-002948b4bb67.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/d78220d3-e5b5-4e80-a5b5-002948b4bb67PreLoaderDxe/d78220d3-e5b5-4e80-a5b5-002948b4bb67.map |
| dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SimpleFbDxe/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92.ffs |
| dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SimpleFbDxe/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92.ffs.txt |
| dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92SimpleFbDxe/dcfd1e6d-788d-4ffc-8e1b-ca2f75651a92.map |
| DE371F7C-DEC4-4D21-ADF1-593ABCC15882.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/DE371F7C-DEC4-4D21-ADF1-593ABCC15882ArmGicDxe/DE371F7C-DEC4-4D21-ADF1-593ABCC15882.ffs |
| DE371F7C-DEC4-4D21-ADF1-593ABCC15882.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/DE371F7C-DEC4-4D21-ADF1-593ABCC15882ArmGicDxe/DE371F7C-DEC4-4D21-ADF1-593ABCC15882.ffs.txt |
| DE371F7C-DEC4-4D21-ADF1-593ABCC15882.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/DE371F7C-DEC4-4D21-ADF1-593ABCC15882ArmGicDxe/DE371F7C-DEC4-4D21-ADF1-593ABCC15882.map |
| e0781fcd-cec3-4415-916d-169faf9675c9.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/e0781fcd-cec3-4415-916d-169faf9675c9QupSpiDxe/e0781fcd-cec3-4415-916d-169faf9675c9.ffs |
| e0781fcd-cec3-4415-916d-169faf9675c9.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/e0781fcd-cec3-4415-916d-169faf9675c9QupSpiDxe/e0781fcd-cec3-4415-916d-169faf9675c9.ffs.txt |
| e0781fcd-cec3-4415-916d-169faf9675c9.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/e0781fcd-cec3-4415-916d-169faf9675c9QupSpiDxe/e0781fcd-cec3-4415-916d-169faf9675c9.map |
| e0a46b6c-847e-4256-9ac8-fb405416d792.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/e0a46b6c-847e-4256-9ac8-fb405416d792TimerDxe/e0a46b6c-847e-4256-9ac8-fb405416d792.ffs |
| e0a46b6c-847e-4256-9ac8-fb405416d792.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/e0a46b6c-847e-4256-9ac8-fb405416d792TimerDxe/e0a46b6c-847e-4256-9ac8-fb405416d792.ffs.txt |
| e0a46b6c-847e-4256-9ac8-fb405416d792.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/e0a46b6c-847e-4256-9ac8-fb405416d792TimerDxe/e0a46b6c-847e-4256-9ac8-fb405416d792.map |
| E660EA85-058E-4b55-A54B-F02F83A24707.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/E660EA85-058E-4b55-A54B-F02F83A24707DisplayEngine/E660EA85-058E-4b55-A54B-F02F83A24707.ffs |
| E660EA85-058E-4b55-A54B-F02F83A24707.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/E660EA85-058E-4b55-A54B-F02F83A24707DisplayEngine/E660EA85-058E-4b55-A54B-F02F83A24707.ffs.txt |
| E660EA85-058E-4b55-A54B-F02F83A24707.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/E660EA85-058E-4b55-A54B-F02F83A24707DisplayEngine/E660EA85-058E-4b55-A54B-F02F83A24707.map |
| EBf342FE-B1D3-4EF8-957C-8048606FF671.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/EBf342FE-B1D3-4EF8-957C-8048606FF671SetupBrowser/EBf342FE-B1D3-4EF8-957C-8048606FF671.ffs |
| EBf342FE-B1D3-4EF8-957C-8048606FF671.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/EBf342FE-B1D3-4EF8-957C-8048606FF671SetupBrowser/EBf342FE-B1D3-4EF8-957C-8048606FF671.ffs.txt |
| EBf342FE-B1D3-4EF8-957C-8048606FF671.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/EBf342FE-B1D3-4EF8-957C-8048606FF671SetupBrowser/EBf342FE-B1D3-4EF8-957C-8048606FF671.map |
| DriverHealthManagerDxe.offset | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFDriverHealthManagerDxe/DriverHealthManagerDxe.offset |
| DriverHealthManagerDxeOffset.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFDriverHealthManagerDxe/DriverHealthManagerDxeOffset.raw |
| DriverHealthManagerDxeOffset.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFDriverHealthManagerDxe/DriverHealthManagerDxeOffset.raw.txt |
| EBF8ED7C-0DD1-4787-84F1-F48D537DCACF.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFDriverHealthManagerDxe/EBF8ED7C-0DD1-4787-84F1-F48D537DCACF.ffs |
| EBF8ED7C-0DD1-4787-84F1-F48D537DCACF.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFDriverHealthManagerDxe/EBF8ED7C-0DD1-4787-84F1-F48D537DCACF.ffs.txt |
| EBF8ED7C-0DD1-4787-84F1-F48D537DCACF.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/EBF8ED7C-0DD1-4787-84F1-F48D537DCACFDriverHealthManagerDxe/EBF8ED7C-0DD1-4787-84F1-F48D537DCACF.map |
| F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8WatchdogTimer/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8.ffs |
| F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8WatchdogTimer/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8.ffs.txt |
| F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8WatchdogTimer/F099D67F-71AE-4c36-B2A3-DCEB0EB2B7D8.map |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a309.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SynapticsTouchDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309.ffs |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a309.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SynapticsTouchDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309.ffs.txt |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a309.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309SynapticsTouchDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a309.map |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a310.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SynapticsTouchDeviceDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310.ffs |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a310.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SynapticsTouchDeviceDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310.ffs.txt |
| f0d87c5e-4d5d-4fb5-939f-a6768ae8a310.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310SynapticsTouchDeviceDxe/f0d87c5e-4d5d-4fb5-939f-a6768ae8a310.map |
| F0E6A44F-7195-41c3-AC64-54F202CD0A21.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/F0E6A44F-7195-41c3-AC64-54F202CD0A21SecureBootConfigDxe/F0E6A44F-7195-41c3-AC64-54F202CD0A21.ffs |
| F0E6A44F-7195-41c3-AC64-54F202CD0A21.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F0E6A44F-7195-41c3-AC64-54F202CD0A21SecureBootConfigDxe/F0E6A44F-7195-41c3-AC64-54F202CD0A21.ffs.txt |
| F0E6A44F-7195-41c3-AC64-54F202CD0A21.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F0E6A44F-7195-41c3-AC64-54F202CD0A21SecureBootConfigDxe/F0E6A44F-7195-41c3-AC64-54F202CD0A21.map |
| F74D20EE-37E7-48FC-97F7-9B1047749C69.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/F74D20EE-37E7-48FC-97F7-9B1047749C69LogoDxe/F74D20EE-37E7-48FC-97F7-9B1047749C69.ffs |
| F74D20EE-37E7-48FC-97F7-9B1047749C69.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F74D20EE-37E7-48FC-97F7-9B1047749C69LogoDxe/F74D20EE-37E7-48FC-97F7-9B1047749C69.ffs.txt |
| F74D20EE-37E7-48FC-97F7-9B1047749C69.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F74D20EE-37E7-48FC-97F7-9B1047749C69LogoDxe/F74D20EE-37E7-48FC-97F7-9B1047749C69.map |
| F80697E9-7FD6-4665-8646-88E33EF71DFC.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/F80697E9-7FD6-4665-8646-88E33EF71DFCSecurityStubDxe/F80697E9-7FD6-4665-8646-88E33EF71DFC.ffs |
| F80697E9-7FD6-4665-8646-88E33EF71DFC.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F80697E9-7FD6-4665-8646-88E33EF71DFCSecurityStubDxe/F80697E9-7FD6-4665-8646-88E33EF71DFC.ffs.txt |
| F80697E9-7FD6-4665-8646-88E33EF71DFC.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F80697E9-7FD6-4665-8646-88E33EF71DFCSecurityStubDxe/F80697E9-7FD6-4665-8646-88E33EF71DFC.map |
| F9D88642-0737-49bc-81B5-6889CD57D9EA.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/F9D88642-0737-49bc-81B5-6889CD57D9EASmbiosDxe/F9D88642-0737-49bc-81B5-6889CD57D9EA.ffs |
| F9D88642-0737-49bc-81B5-6889CD57D9EA.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F9D88642-0737-49bc-81B5-6889CD57D9EASmbiosDxe/F9D88642-0737-49bc-81B5-6889CD57D9EA.ffs.txt |
| F9D88642-0737-49bc-81B5-6889CD57D9EA.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/F9D88642-0737-49bc-81B5-6889CD57D9EASmbiosDxe/F9D88642-0737-49bc-81B5-6889CD57D9EA.map |
| FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN.Apri | Unknown (non-PE) | Media/application resource | MSM8994.UEFI.Lumia.950.XL/Ffs/FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN/FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN.Apri |
| FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN.Ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN/FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN.Ffs |
| FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN.Ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN/FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN.Ffs.txt |
| FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN.raw | Unknown (non-PE) | Firmware/data blob (format not reverse engineered) | MSM8994.UEFI.Lumia.950.XL/Ffs/FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN/FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN.raw |
| FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN.raw.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN/FC510EE7-FFDC-11D4-BD41-0080C73C8881FVMAIN.raw.txt |
| FDF13B88-C609-4B9A-87B8-A8C08A1134A8.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SmemPtableDxe/FDF13B88-C609-4B9A-87B8-A8C08A1134A8.ffs |
| FDF13B88-C609-4B9A-87B8-A8C08A1134A8.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SmemPtableDxe/FDF13B88-C609-4B9A-87B8-A8C08A1134A8.ffs.txt |
| FDF13B88-C609-4B9A-87B8-A8C08A1134A8.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/FDF13B88-C609-4B9A-87B8-A8C08A1134A8SmemPtableDxe/FDF13B88-C609-4B9A-87B8-A8C08A1134A8.map |
| FE91262A-C2C2-43B0-8D3C-464DF599E470.ffs | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/Ffs/FE91262A-C2C2-43B0-8D3C-464DF599E470SmemDxe/FE91262A-C2C2-43B0-8D3C-464DF599E470.ffs |
| FE91262A-C2C2-43B0-8D3C-464DF599E470.ffs.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/FE91262A-C2C2-43B0-8D3C-464DF599E470SmemDxe/FE91262A-C2C2-43B0-8D3C-464DF599E470.ffs.txt |
| FE91262A-C2C2-43B0-8D3C-464DF599E470.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Ffs/FE91262A-C2C2-43B0-8D3C-464DF599E470SmemDxe/FE91262A-C2C2-43B0-8D3C-464DF599E470.map |
| FvAddress.inf | Not established (non-PE; no architecture assumed) | INF installation manifest | MSM8994.UEFI.Lumia.950.XL/Ffs/FvAddress.inf |
| FVMAIN.inf | Not established (non-PE; no architecture assumed) | INF installation manifest | MSM8994.UEFI.Lumia.950.XL/Ffs/FVMAIN.inf |
| FVMAIN_COMPACT.inf | Not established (non-PE; no architecture assumed) | INF installation manifest | MSM8994.UEFI.Lumia.950.XL/Ffs/FVMAIN_COMPACT.inf |
| FVMAIN.ext | Unknown (non-PE) | Unidentified/non-PE data | MSM8994.UEFI.Lumia.950.XL/FVMAIN.ext |
| FVMAIN.Fv | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/FVMAIN.Fv |
| FVMAIN.Fv.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/FVMAIN.Fv.map |
| FVMAIN.Fv.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/FVMAIN.Fv.txt |
| FVMAIN.inf | Not established (non-PE; no architecture assumed) | INF installation manifest | MSM8994.UEFI.Lumia.950.XL/FVMAIN.inf |
| FVMAIN_COMPACT.Fv | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/FVMAIN_COMPACT.Fv |
| FVMAIN_COMPACT.Fv.map | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/FVMAIN_COMPACT.Fv.map |
| FVMAIN_COMPACT.Fv.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/FVMAIN_COMPACT.Fv.txt |
| FVMAIN_COMPACT.inf | Not established (non-PE; no architecture assumed) | INF installation manifest | MSM8994.UEFI.Lumia.950.XL/FVMAIN_COMPACT.inf |
| Guid.xref | Unknown (non-PE) | Documentation/debug/build metadata | MSM8994.UEFI.Lumia.950.XL/Guid.xref |
| MSM8994_EFI.fd | Unknown (non-PE) | UEFI/firmware component | MSM8994.UEFI.Lumia.950.XL/MSM8994_EFI.fd |
| lpmFont_720P.bin | ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/lpmFont_720P.bin |
| lpmFont_720P_hi.bin | ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/lpmFont_720P_hi.bin |
| lpmFont_FHD.bin | ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/lpmFont_FHD.bin |
| lpmFont_WQHD.bin | ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/lpmFont_WQHD.bin |
| lpmFont_WQHD_hi.bin | ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/lpmFont_WQHD_hi.bin |
| lpmFont_WVGA.bin | ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/lpmFont_WVGA.bin |
| lpmFont_WXGA.bin | ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/arm64/lpmFont_WXGA.bin |
| deDEVoiceActivationModel.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/deDEVoiceActivationModel.bin |
| enAUVoiceActivationModel.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/enAUVoiceActivationModel.bin |
| enCAVoiceActivationModel.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/enCAVoiceActivationModel.bin |
| enGBVoiceActivationModel.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/enGBVoiceActivationModel.bin |
| enINVoiceActivationModel.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/enINVoiceActivationModel.bin |
| enUSVoiceActivationModel.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/enUSVoiceActivationModel.bin |
| esESVoiceActivationModel.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/esESVoiceActivationModel.bin |
| frFRVoiceActivationModel.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/frFRVoiceActivationModel.bin |
| itITVoiceActivationModel.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/itITVoiceActivationModel.bin |
| jaJPVoiceActivationModel.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/jaJPVoiceActivationModel.bin |
| zhCNVoiceActivationModel.bin | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Firmware/data blob (format not reverse engineered) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/zhCNVoiceActivationModel.bin |
| BootShim.efi | ARM32 | UEFI/firmware component | UEFI Loader for 8992 and 8994/ARM/Debug/BootShim.efi |
| BootShim.pdb | ARM32 (path/name/INF evidence; not a PE machine reading) | Documentation/debug/build metadata | UEFI Loader for 8992 and 8994/ARM/Debug/BootShim.pdb |

### Deployment/Package — WOA downloaded (252)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| .gitignore | Unknown (non-PE) | Unidentified/non-PE data | Deployment-Scripts/.gitignore |
| slnx.sqlite | Unknown (non-PE) | Unidentified/non-PE data | Deployment-Scripts/Lumia/.vs/slnx.sqlite |
| cityman_qcacsp8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/ACSP/cityman_qcacsp8994.arm.cat |
| cityman_qcacsp8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/ACSP/cityman_qcacsp8994.arm64.cat |
| cityman_qcacsp_wp8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Drivers/Audio/ACSP/cityman_qcacsp_wp8994.inf |
| cityman_qcdx_ffu8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Graphics/DX/cityman_qcdx_ffu8994.arm.cat |
| cityman_qcdx_ffu8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Drivers/Graphics/DX/cityman_qcdx_ffu8994.arm64.cat |
| cityman_qcdx_ffu8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Drivers/Graphics/DX/cityman_qcdx_ffu8994.inf |
| d03957ff-526f-40a2-a191-f987182046bd.devicemetadata-ms | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | DEVICE.SOC_QC899X.CITYMAN/Settings/d03957ff-526f-40a2-a191-f987182046bd.devicemetadata-ms |
| devicestage.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Settings/devicestage.arm.cat |
| devicestage.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Settings/devicestage.arm64.cat |
| devicestage.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Settings/devicestage.inf |
| oled.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Settings/oled.arm.cat |
| oled.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | DEVICE.SOC_QC899X.CITYMAN/Settings/oled.arm64.cat |
| oled.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | DEVICE.SOC_QC899X.CITYMAN/Settings/oled.inf |
| panelresources.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Source/Graphics/panelresources.arm.cat |
| panelresources.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Source/Graphics/panelresources.arm64.cat |
| PanelResources.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | GRAPHICS.SOC_QC899X.MMO_DESKTOP/Source/Graphics/PanelResources.inf |
| hdmidpi.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.USB.MMO_USBC/HDMI/hdmidpi.arm.cat |
| hdmidpi.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.USB.MMO_USBC/HDMI/hdmidpi.arm64.cat |
| hdmidpi.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.USB.MMO_USBC/HDMI/hdmidpi.inf |
| ice5lp_2k.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.USB.MMO_USBC/PHY/ice5lp_2k.arm.cat |
| ice5lp_2k.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | HARDWARE.USB.MMO_USBC/PHY/ice5lp_2k.arm64.cat |
| ice5lp_2k.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | HARDWARE.USB.MMO_USBC/PHY/ice5lp_2k.inf |
| attsdriver.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Audio/ATTS/attsdriver.arm.cat |
| attsdriver.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Audio/ATTS/attsdriver.arm64.cat |
| attsdriver.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/Audio/ATTS/attsdriver.inf |
| visast.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Audio/Visa/visast.arm.cat |
| visast.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Audio/Visa/visast.arm64.cat |
| VisaST.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/Audio/Visa/VisaST.inf |
| ngp_drv.cat | ARM32 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/GPS/ngp_drv.cat |
| ngp_drv.inf | ARM32 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/GPS/ngp_drv.inf |
| nxppn547.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/NFC/nxppn547.arm.cat |
| nxppn547.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/NFC/nxppn547.arm64.cat |
| NXPPN547.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/NFC/NXPPN547.inf |
| lumianull.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Null/lumianull.arm.cat |
| lumianull.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Null/lumianull.arm64.cat |
| LumiaNull.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/Null/LumiaNull.inf |
| lumiaactivitydriver.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/lumiaactivitydriver.arm.cat |
| lumiaactivitydriver.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/lumiaactivitydriver.arm64.cat |
| LumiaActivityDriver.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/LumiaActivityDriver.inf |
| sscalgorithmbridge.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/sscalgorithmbridge.arm.cat |
| sscalgorithmbridge.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/sscalgorithmbridge.arm64.cat |
| SscAlgorithmBridge8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/Sensors/SscAlgorithmBridge8994.inf |
| gripdet.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/gripdet.arm.cat |
| gripdet.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/gripdet.arm64.cat |
| gripdet.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/gripdet.inf |
| proxy_driver.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/proxy_driver.arm.cat |
| proxy_driver.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/proxy_driver.arm64.cat |
| proxy_driver.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Drivers/SideInteraction/proxy_driver.inf |
| apperso.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Libraries/apperso.arm.cat |
| apperso.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Libraries/apperso.arm64.cat |
| apperso.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Libraries/apperso.inf |
| ngp_svc.cat | ARM32 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Services/GPS/ngp_svc.cat |
| ngp_svc.inf | ARM32 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Services/GPS/ngp_svc.inf |
| ncsdsvc.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/ncsdsvc.arm.cat |
| ncsdsvc.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Services/NCSd/ncsdsvc.arm64.cat |
| NcsdSvc.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Services/NCSd/NcsdSvc.inf |
| nlpmservice.arm64.cat | ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/nlpmservice.arm64.cat |
| NlpmService.inf | ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Services/Nlpm/NlpmService.inf |
| disablehiberboot.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Settings/disablehiberboot.arm.cat |
| disablehiberboot.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | OEM.SOC_QC899X.MMO/Source/Settings/disablehiberboot.arm64.cat |
| disablehiberboot.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | OEM.SOC_QC899X.MMO/Source/Settings/disablehiberboot.inf |
| PPMSettings-8994Profiles.ppkg | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | PLATFORM.SOC_QC899X.8994/ProvisioningPkgs/PPMSettings-8994Profiles.ppkg |
| qcppmsettings8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.8994/ProvisioningPkgs/qcppmsettings8994.arm.cat |
| qcppmsettings8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.8994/ProvisioningPkgs/qcppmsettings8994.arm64.cat |
| qcppmsettings8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.8994/ProvisioningPkgs/qcppmsettings8994.inf |
| qcbtaddvscregistry.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Bluetooth/AddVSCRegistry/qcbtaddvscregistry.arm.cat |
| qcbtaddvscregistry.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Bluetooth/AddVSCRegistry/qcbtaddvscregistry.arm64.cat |
| qcbtaddvscregistry.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Bluetooth/AddVSCRegistry/qcbtaddvscregistry.inf |
| qcdiagbridge8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagBridge/qcdiagbridge8994.arm.cat |
| qcdiagbridge8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagBridge/qcdiagbridge8994.arm64.cat |
| QCDiagBridge8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagBridge/QCDiagBridge8994.inf |
| qcdiagcsi8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagCSI/qcdiagcsi8994.arm.cat |
| qcdiagcsi8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagCSI/qcdiagcsi8994.arm64.cat |
| qcDiagCSI8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagCSI/qcDiagCSI8994.inf |
| qcdiagrouter8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagRouter/qcdiagrouter8994.arm.cat |
| qcdiagrouter8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagRouter/qcdiagrouter8994.arm64.cat |
| qcDiagRouter8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/DiagRouter/qcDiagRouter8994.inf |
| qclinklocal.wp8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/Linklocal/qclinklocal.wp8994.inf |
| qclinklocal8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/Linklocal/qclinklocal8994.arm.cat |
| qclinklocal8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/Linklocal/qclinklocal8994.arm64.cat |
| qcmbrg8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/ModemBridge/qcmbrg8994.arm.cat |
| qcmbrg8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/ModemBridge/qcmbrg8994.arm64.cat |
| qcmbrg8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Cellular/ModemBridge/qcmbrg8994.inf |
| qcfmsltransport8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/FMRadio/qcfmsltransport8994.arm.cat |
| qcfmsltransport8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/FMRadio/qcfmsltransport8994.arm64.cat |
| qcfmsltransport8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/FMRadio/qcfmsltransport8994.inf |
| qcdx_ffu8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/qcdx_ffu8994.arm.cat |
| qcdx_ffu8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/qcdx_ffu8994.arm64.cat |
| qcdx_ffu8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Graphics/qcdx_ffu8994.inf |
| nullresources.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/nullresources.arm.cat |
| nullresources.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/nullresources.arm64.cat |
| NullResources.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/NullResources.inf |
| qcnull.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/qcnull.arm.cat |
| qcnull.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/qcnull.arm64.cat |
| qcnull.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Drivers/Null/qcnull.inf |
| qccomposite.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/qccomposite.arm.cat |
| qccomposite.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Drivers/USBFn/qccomposite.arm64.cat |
| qcims8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcims8994.arm.cat |
| qcims8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcims8994.arm64.cat |
| qcims8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcims8994.inf |
| qcssd8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcssd8994.arm.cat |
| qcssd8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcssd8994.arm64.cat |
| qcssd8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Libraries/Cellular/qcssd8994.inf |
| qcfmslminiport.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/FMRadio/qcfmslminiport.arm.cat |
| qcfmslminiport.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Libraries/FMRadio/qcfmslminiport.arm64.cat |
| qcfmslminiport.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Libraries/FMRadio/qcfmslminiport.inf |
| qcimsdatadaemon8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcimsdatadaemon8994.arm.cat |
| qcimsdatadaemon8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcimsdatadaemon8994.arm64.cat |
| qcImsDataDaemon8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcImsDataDaemon8994.inf |
| qcimsqmidaemon8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcimsqmidaemon8994.arm.cat |
| qcimsqmidaemon8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcimsqmidaemon8994.arm64.cat |
| qcImsQMIDaemon8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcImsQMIDaemon8994.inf |
| qcimsrtpsvc8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcimsrtpsvc8994.arm.cat |
| qcimsrtpsvc8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcimsrtpsvc8994.arm64.cat |
| qcimsRTPSvc8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcimsRTPSvc8994.inf |
| qcimsvtwnisvc8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcimsvtwnisvc8994.arm.cat |
| qcimsvtwnisvc8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcimsvtwnisvc8994.arm64.cat |
| qcimsVTWNIsvc8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Services/Cellular/qcimsVTWNIsvc8994.inf |
| qcshutdownsvc8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Shutdown/qcshutdownsvc8994.arm.cat |
| qcshutdownsvc8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE/Source/Services/Shutdown/qcshutdownsvc8994.arm64.cat |
| qcshutdownsvc8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE/Source/Services/Shutdown/qcshutdownsvc8994.inf |
| halextqctimer.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/HALs/halextqctimer.arm.cat |
| halextqctimer.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/HALs/halextqctimer.arm64.cat |
| halextqctimer8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/HALs/halextqctimer8994.inf |
| halextqcwdogtimer.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/HALs/halextqcwdogtimer.arm.cat |
| halextqcwdogtimer.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/HALs/halextqcwdogtimer.arm64.cat |
| halextqcwdogtimer8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/HALs/halextqcwdogtimer8994.inf |
| abda.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/abda.arm.cat |
| abda.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/abda.arm64.cat |
| ABDA.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/ABDA.inf |
| abdo.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/abdo.arm.cat |
| abdo.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/abdo.arm64.cat |
| ABDO.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/ABDO.inf |
| qcabd8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/qcabd8994.arm.cat |
| qcabd8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/qcabd8994.arm64.cat |
| qcabd8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/ACPI/qcabd8994.inf |
| qcqdss8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/Diagnostic/qcqdss8994.arm.cat |
| qcqdss8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/Diagnostic/qcqdss8994.arm64.cat |
| qcqdss8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/Diagnostic/qcqdss8994.inf |
| qchwnled8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/LED/qchwnled8994.arm.cat |
| qchwnled8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/LED/qchwnled8994.arm64.cat |
| qchwnled8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/LED/qchwnled8994.inf |
| qckmbam8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qckmbam8994.arm.cat |
| qckmbam8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qckmbam8994.arm64.cat |
| qckmbam8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qckmbam8994.inf |
| qcssm8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcssm8994.arm.cat |
| qcssm8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcssm8994.arm64.cat |
| qcssm8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/System/qcssm8994.inf |
| qcuart8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/UART/qcuart8994.arm.cat |
| qcuart8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/UART/qcuart8994.arm64.cat |
| qcuart8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.BASE_MINIMAL/Drivers/SOC/UART/qcuart8994.inf |
| qcipa8994.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.LATE_SOC/qcipa8994.arm.cat |
| qcipa8994.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.LATE_SOC/qcipa8994.arm64.cat |
| qcipa8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.LATE_SOC/qcipa8994.inf |
| qcgnss.cat | ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Drivers/GPS/qcgnss.cat |
| qcgnss8994.inf | ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Drivers/GPS/qcgnss8994.inf |
| qclistensoundmodel.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/qclistensoundmodel.arm.cat |
| qclistensoundmodel.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/qclistensoundmodel.arm64.cat |
| QCListenSoundModel8994.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/QCListenSoundModel8994.inf |
| qcgnsssvc8994.cat | ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO/Services/GPS/qcgnsssvc8994.cat |
| qcgnsssvc8994.inf | ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO/Services/GPS/qcgnsssvc8994.inf |
| modemsetup.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO_DESKTOP/Scripts/modemsetup.arm.cat |
| modemsetup.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO_DESKTOP/Scripts/modemsetup.arm64.cat |
| modemsetup.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO_DESKTOP/Scripts/modemsetup.inf |
| modemresources.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO_DESKTOP/Source/Drivers/Cellular/MBB/modemresources.arm.cat |
| modemresources.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | PLATFORM.SOC_QC899X.MMO_DESKTOP/Source/Drivers/Cellular/MBB/modemresources.arm64.cat |
| ModemResources.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | PLATFORM.SOC_QC899X.MMO_DESKTOP/Source/Drivers/Cellular/MBB/ModemResources.inf |
| phonereleaseversion.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.BASE/Settings/Version/phonereleaseversion.arm.cat |
| phonereleaseversion.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.BASE/Settings/Version/phonereleaseversion.arm64.cat |
| phonereleaseversion.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.BASE/Settings/Version/phonereleaseversion.inf |
| desktopsetup.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.BASE/Setup/desktopsetup.arm.cat |
| desktopsetup.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.BASE/Setup/desktopsetup.arm64.cat |
| desktopsetup.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.BASE/Setup/desktopsetup.inf |
| desktopsignature.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.BASE/Signature/desktopsignature.arm.cat |
| desktopsignature.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.BASE/Signature/desktopsignature.arm64.cat |
| desktopsignature.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.BASE/Signature/desktopsignature.inf |
| Microsoft.CommsPhone_8wekyb3d8bbwe.appxbundle | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/arm/Microsoft.CommsPhone_8wekyb3d8bbwe.appxbundle |
| Microsoft.NET.Native.Framework.2.2.arm_8wekyb3d8bbwe.appx | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/arm/Microsoft.NET.Native.Framework.2.2.arm_8wekyb3d8bbwe.appx |
| Microsoft.NET.Native.Runtime.2.2.arm_8wekyb3d8bbwe.appx | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/arm/Microsoft.NET.Native.Runtime.2.2.arm_8wekyb3d8bbwe.appx |
| Microsoft.UI.Xaml.2.6.arm_8wekyb3d8bbwe.appx | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/arm/Microsoft.UI.Xaml.2.6.arm_8wekyb3d8bbwe.appx |
| Microsoft.VCLibs.140.00.arm_8wekyb3d8bbwe.appx | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/arm/Microsoft.VCLibs.140.00.arm_8wekyb3d8bbwe.appx |
| Microsoft.VCLibs.140.00.UWPDesktop.arm_8wekyb3d8bbwe.appx | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/arm/Microsoft.VCLibs.140.00.UWPDesktop.arm_8wekyb3d8bbwe.appx |
| Microsoft.NET.Native.Framework.2.2_8wekyb3d8bbwe.appx | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/arm64/Microsoft.NET.Native.Framework.2.2_8wekyb3d8bbwe.appx |
| Microsoft.NET.Native.Runtime.2.2_8wekyb3d8bbwe.appx | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/arm64/Microsoft.NET.Native.Runtime.2.2_8wekyb3d8bbwe.appx |
| Microsoft.UI.Xaml.2.6_8wekyb3d8bbwe.appx | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/arm64/Microsoft.UI.Xaml.2.6_8wekyb3d8bbwe.appx |
| Microsoft.VCLibs.140.00.UWPDesktop_8wekyb3d8bbwe.appx | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/arm64/Microsoft.VCLibs.140.00.UWPDesktop_8wekyb3d8bbwe.appx |
| Microsoft.VCLibs.140.00_8wekyb3d8bbwe.appx | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/arm64/Microsoft.VCLibs.140.00_8wekyb3d8bbwe.appx |
| LumiaWOA.Airwaves_btf4vqatnxdpt.appxbundle | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/LumiaWOA.Airwaves_btf4vqatnxdpt.appxbundle |
| LumiaWOA.Chat_btf4vqatnxdpt.appxbundle | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/LumiaWOA.Chat_btf4vqatnxdpt.appxbundle |
| LumiaWOA.Dialer_mgf8b6qyy0nb4.msixbundle | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/LumiaWOA.Dialer_mgf8b6qyy0nb4.msixbundle |
| LumiaWOA.MobileShell_ax9k4b3m2m5jw.msixbundle | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/LumiaWOA.MobileShell_ax9k4b3m2m5jw.msixbundle |
| LumiaWOA.Tips_btf4vqatnxdpt.appxbundle | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.EXTRAS/Source/Applications/LumiaWOA.Tips_btf4vqatnxdpt.appxbundle |
| spapps.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.EXTRAS/Source/Applications/spapps.arm.cat |
| spapps.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.EXTRAS/Source/Applications/spapps.arm64.cat |
| spapps.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.EXTRAS/Source/Applications/spapps.inf |
| LumiaWOA.LumiaApp_btf4vqatnxdpt.msixbundle | ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Applications/LumiaWOA.LumiaApp_btf4vqatnxdpt.msixbundle |
| oemapps.cat | ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Applications/oemapps.cat |
| oemapps.inf | ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Applications/oemapps.inf |
| mtpoem.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/MTP/mtpoem.arm.cat |
| mtpoem.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/MTP/mtpoem.arm64.cat |
| MTPOEM.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/MTP/MTPOEM.inf |
| OEMAvatar_Black.cab | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/MTP/OEMAvatar_Black.cab |
| OEMAvatar_Bright_Blue.cab | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/MTP/OEMAvatar_Bright_Blue.cab |
| OEMAvatar_White.cab | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/MTP/OEMAvatar_White.cab |
| ihvoscustomizations.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/OSCustomizations/ihvoscustomizations.arm.cat |
| ihvoscustomizations.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/OSCustomizations/ihvoscustomizations.arm64.cat |
| ihvoscustomizations.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/OSCustomizations/ihvoscustomizations.inf |
| ProvisionData.cab | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/OSCustomizations/ProvisionData.cab |
| ProvisionDataCriticalSettings.cab | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/OSCustomizations/ProvisionDataCriticalSettings.cab |
| 95357b17-9b6a-490e-8025-9b329f954a2d.devicemetadata-ms | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Settings/95357b17-9b6a-490e-8025-9b329f954a2d.devicemetadata-ms |
| fm radio interface.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/FMRadio/fm radio interface.arm.cat |
| fm radio interface.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/FMRadio/fm radio interface.arm64.cat |
| FM Radio Interface.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/FMRadio/FM Radio Interface.inf |
| mmodeviceprovisioningpartitionservice.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/mmodeviceprovisioningpartitionservice.arm.cat |
| mmodeviceprovisioningpartitionservice.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/mmodeviceprovisioningpartitionservice.arm64.cat |
| MMODeviceProvisioningPartitionService.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/MMODeviceProvisioningPartitionService.inf |
| mobileambientlightservice.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/mobileambientlightservice.arm.cat |
| mobileambientlightservice.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/mobileambientlightservice.arm64.cat |
| MobileAmbientLightService.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/MobileAmbientLightService.inf |
| mobilefrequencymodulationservice.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/mobilefrequencymodulationservice.arm.cat |
| mobilefrequencymodulationservice.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/mobilefrequencymodulationservice.arm64.cat |
| MobileFrequencyModulationService.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/MobileFrequencyModulationService.inf |
| qualcommlegacyadrenoinitializationservice.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/qualcommlegacyadrenoinitializationservice.arm.cat |
| qualcommlegacyadrenoinitializationservice.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/qualcommlegacyadrenoinitializationservice.arm64.cat |
| QualcommLegacyAdrenoInitializationService.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/QualcommLegacyAdrenoInitializationService.inf |
| mmopanelcolorprofileservice.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/mmopanelcolorprofileservice.arm.cat |
| mmopanelcolorprofileservice.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/mmopanelcolorprofileservice.arm64.cat |
| MMOPanelColorProfileService.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/MMOPanelColorProfileService.inf |
| mobileautorotationservice.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/mobileautorotationservice.arm.cat |
| mobileautorotationservice.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/mobileautorotationservice.arm64.cat |
| MobileAutoRotationService.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridgeUser/MobileAutoRotationService.inf |
| 0ecf2029-2c6a-41ae-9e0a-63ffc9ead877.devicemetadata-ms | ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/0ecf2029-2c6a-41ae-9e0a-63ffc9ead877.devicemetadata-ms |
| msavatar.cab | ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/msavatar.cab |
| mtpdesktop.cat | ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/mtpdesktop.cat |
| MTPDesktop.inf | ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/MTPDesktop.inf |
| oemavatar.cab | ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/oemavatar.cab |
| phonent.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Settings/System/phonent.arm.cat |
| phonent.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Settings/System/phonent.arm64.cat |
| phonent.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Settings/System/phonent.inf |
| emb.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_RIL/EMB/emb.arm.cat |
| emb.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_RIL/EMB/emb.arm64.cat |
| emb.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_RIL/EMB/emb.inf |
| windowsphone.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/windowsphone.arm.cat |
| windowsphone.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/windowsphone.arm64.cat |
| WindowsPhone.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/WindowsPhone.inf |
| 2c73f5c3-e950-42e2-9a5d-86da50c117b2.devicemetadata-ms | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MOBILE_RIL_EXTRAS/EMBDeviceMetadata/2c73f5c3-e950-42e2-9a5d-86da50c117b2.devicemetadata-ms |
| 2c73f5c3-e950-42e2-9a5d-86da50c117b3.devicemetadata-ms | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment/package container | SUPPORT.DESKTOP.MOBILE_RIL_EXTRAS/EMBDeviceMetadata/2c73f5c3-e950-42e2-9a5d-86da50c117b3.devicemetadata-ms |
| embdevicemetadata.arm.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_RIL_EXTRAS/EMBDeviceMetadata/embdevicemetadata.arm.cat |
| embdevicemetadata.arm64.cat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Security catalog (signature not validated) | SUPPORT.DESKTOP.MOBILE_RIL_EXTRAS/EMBDeviceMetadata/embdevicemetadata.arm64.cat |
| EMBDeviceMetadata.inf | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | INF installation manifest | SUPPORT.DESKTOP.MOBILE_RIL_EXTRAS/EMBDeviceMetadata/EMBDeviceMetadata.inf |

### Documentation/Metadata — WOA downloaded (31)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| changelog.md | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | Changelog/changelog.md |
| ProjectSettings.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Deployment-Scripts/Lumia/.vs/ProjectSettings.json |
| DualSim.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | Deployment-Scripts/Lumia/Cityman/DualSim.txt |
| SingleSim.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | Deployment-Scripts/Lumia/Cityman/SingleSim.txt |
| Download Everything.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | Deployment-Scripts/Lumia/Extra/Download Everything.txt |
| DualSim.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | Deployment-Scripts/Lumia/Talkman/DualSim.txt |
| SingleSim.txt | Not established (non-PE; no architecture assumed) | Documentation/debug/build metadata | Deployment-Scripts/Lumia/Talkman/SingleSim.txt |
| Changelog.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/Changelog.json |
| Deployment-Scripts.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/Deployment-Scripts.json |
| DEVICE.SOC_QC899X.CITYMAN.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/DEVICE.SOC_QC899X.CITYMAN.json |
| DEVICE.SOC_QC899X.CITYMAN_DESKTOP.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/DEVICE.SOC_QC899X.CITYMAN_DESKTOP.json |
| OEM.SOC_QC899X.MMO.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/OEM.SOC_QC899X.MMO.json |
| OEM.SOC_QC899X.MMO_MINIMAL.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/OEM.SOC_QC899X.MMO_MINIMAL.json |
| PLATFORM.SOC_QC899X.8994.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/PLATFORM.SOC_QC899X.8994.json |
| PLATFORM.SOC_QC899X.8994_MINIMAL.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/PLATFORM.SOC_QC899X.8994_MINIMAL.json |
| PLATFORM.SOC_QC899X.BASE.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/PLATFORM.SOC_QC899X.BASE.json |
| PLATFORM.SOC_QC899X.BASE_MINIMAL.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/PLATFORM.SOC_QC899X.BASE_MINIMAL.json |
| PLATFORM.SOC_QC899X.LATE_SOC.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/PLATFORM.SOC_QC899X.LATE_SOC.json |
| PLATFORM.SOC_QC899X.MMO.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/PLATFORM.SOC_QC899X.MMO.json |
| PLATFORM.SOC_QC899X.MMO_DESKTOP.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/PLATFORM.SOC_QC899X.MMO_DESKTOP.json |
| SUPPORT.DESKTOP.BASE.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/SUPPORT.DESKTOP.BASE.json |
| SUPPORT.DESKTOP.MOBILE_BRIDGE.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/SUPPORT.DESKTOP.MOBILE_BRIDGE.json |
| SUPPORT.DESKTOP.MOBILE_COMPONENTS.json | Not established (non-PE; no architecture assumed) | Configuration/metadata/resource | Metadata/SUPPORT.DESKTOP.MOBILE_COMPONENTS.json |
| Unattend.xml | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | SUPPORT.DESKTOP.BASE/Setup/arm/Unattend.xml |
| Unattend.xml | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | SUPPORT.DESKTOP.BASE/Setup/arm64/Unattend.xml |
| Applications.xml | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/OSCustomizations/Applications.xml |
| countrytable.xml | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/OSCustomizations/countrytable.xml |
| Uicc_Connectivity.xml | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/OSCustomizations/Uicc_Connectivity.xml |
| Uicc_General.xml | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/OSCustomizations/Uicc_General.xml |
| Uicc_RunOnce.xml | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/OSCustomizations/Uicc_RunOnce.xml |
| DeviceSettings.xml | ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/DeviceSettings.xml |

### Media/Resources — Original FFU (6)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| dumpsd.sys.mui | x86 | Multilingual resource | en-US/dumpsd.sys.mui |
| ks.sys.mui | x86 | Multilingual resource | en-US/ks.sys.mui |
| vhf.sys.mui | x86 | Multilingual resource | en-US/vhf.sys.mui |
| wdf01000.sys.mui | x86 | Multilingual resource | en-US/wdf01000.sys.mui |
| wudfpf.sys.mui | x86 | Multilingual resource | en-US/wudfpf.sys.mui |
| mgtdyn.dll.mui | x86 | Multilingual resource | umdf/en-US/mgtdyn.dll.mui |

### Media/Resources — WOA downloaded (16)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| Surface.jpg | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.BASE/Setup/Surface.jpg |
| DevIcon_Black.ico | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/MTP/DevIcon_Black.ico |
| DevIcon_Bright_Blue.ico | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/MTP/DevIcon_Bright_Blue.ico |
| DevIcon_White.ico | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Customizations/MTP/DevIcon_White.ico |
| Microsoft.Toolkit.Win32.UI.XamlHost.pri | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Tools/Dock/Microsoft.Toolkit.Win32.UI.XamlHost.pri |
| MMO.bmp | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_BRIDGE/Services/MobileBridge/MMO.bmp |
| device.ico | ARM64 (path/name/INF evidence; not a PE machine reading) | Media/application resource | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/device.ico |
| MtpSvc.dll.mui | x86 | Multilingual resource | SUPPORT.DESKTOP.MOBILE_COMPONENTS/Source/Services/MTP/MtpSvc.dll.mui |
| CommsAssistantModeUtilRes.dll.mui | x86 | Multilingual resource | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/en-us/CommsAssistantModeUtilRes.dll.mui |
| CommsTimeUtilRes.dll.mui | x86 | Multilingual resource | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/en-us/CommsTimeUtilRes.dll.mui |
| MessagingRes.dll.mui | x86 | Multilingual resource | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/en-us/MessagingRes.dll.mui |
| uixmobileres.dll.mui | x86 | Multilingual resource | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm/en-us/uixmobileres.dll.mui |
| CommsAssistantModeUtilRes.dll.mui | x86 | Multilingual resource | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/en-us/CommsAssistantModeUtilRes.dll.mui |
| CommsTimeUtilRes.dll.mui | x86 | Multilingual resource | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/en-us/CommsTimeUtilRes.dll.mui |
| MessagingRes.dll.mui | x86 | Multilingual resource | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/en-us/MessagingRes.dll.mui |
| uixmobileres.dll.mui | x86 | Multilingual resource | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/en-us/uixmobileres.dll.mui |

### Other/Unknown — Original FFU (5)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| aepnonvolatile.dat | Unknown (non-PE) | Configuration/metadata/resource | aepnonvolatile.dat |
| Data.msc | Unknown (non-PE) | Configuration/metadata/resource | Data.msc |
| lmhosts.sam | Unknown (non-PE) | Configuration/metadata/resource | etc/lmhosts.sam |
| spudconfig.dat | Unknown (non-PE) | Configuration/metadata/resource | spudconfig.dat |
| xprotconfig.dat | Unknown (non-PE) | Configuration/metadata/resource | xprotconfig.dat |

### Other/Unknown — WOA downloaded (22)

| File | Architecture | Type | Relative location |
|---|---|---|---|
| Data.msc | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | DEVICE.SOC_QC899X.CITYMAN/Drivers/WLAN/Data.msc |
| nxppn547fw.dat | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | OEM.SOC_QC899X.MMO/Source/Drivers/NFC/nxppn547fw.dat |
| aepnonvolatile.dat | ARM32 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/AudioExtension/aepnonvolatile.dat |
| spudconfig.dat | ARM32 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/AudioExtension/spudconfig.dat |
| xprotconfig.dat | ARM32 (path/name/INF evidence; not a PE machine reading) | Configuration/metadata/resource | PLATFORM.SOC_QC899X.MMO/Drivers/Audio/AudioExtension/xprotconfig.dat |
| deDEconfig | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/deDEconfig |
| enAUconfig | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/enAUconfig |
| enCAconfig | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/enCAconfig |
| enGBconfig | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/enGBconfig |
| enINconfig | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/enINconfig |
| enUSconfig | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/enUSconfig |
| esESconfig | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/esESconfig |
| frFRconfig | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/frFRconfig |
| itITconfig | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/itITconfig |
| jaJPconfig | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/jaJPconfig |
| zhCNconfig | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Unidentified/non-PE data | PLATFORM.SOC_QC899X.MMO/Services/CortanaActivation/zhCNconfig |
| ModemOobe.cmd | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment script/signature artifact | PLATFORM.SOC_QC899X.MMO_DESKTOP/Scripts/ModemOobe.cmd |
| FirstLogon.cmd | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment script/signature artifact | SUPPORT.DESKTOP.BASE/Setup/FirstLogon.cmd |
| Oobe.cmd | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment script/signature artifact | SUPPORT.DESKTOP.BASE/Setup/Oobe.cmd |
| SpecializeCommands.cmd | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment script/signature artifact | SUPPORT.DESKTOP.BASE/Setup/SpecializeCommands.cmd |
| Microsoft.Toolkit.Win32.UI.XamlHost.winmd | x86 | PE image (nonstandard extension) | SUPPORT.DESKTOP.MMO_EXTRAS/Source/Tools/Dock/Microsoft.Toolkit.Win32.UI.XamlHost.winmd |
| Microsoft-Windows-Telephony-PhoneProviders.sign | ARM32 + ARM64 (path/name/INF evidence; not a PE machine reading) | Deployment script/signature artifact | SUPPORT.DESKTOP.MOBILE_RIL/WindowsPhone/arm64/Microsoft-Windows-Telephony-PhoneProviders.sign |
