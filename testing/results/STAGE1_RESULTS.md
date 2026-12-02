# Stage 1 Physical-Device Results

Status: **DEVICE TESTED — Stage 1 synthetic-root driver load passed. Physical camera capture remains BLOCKED / NOT IMPLEMENTED.**

Evidence: `testing/logs/stage1-online-install.log`, SHA-256 `42FE45463F53A1933F9085A04C16563D2E7E9AE809D27D8536018344EA8B4C01`.

| Check | Result | Evidence / log |
|---|---|---|
| Package hash verification | SUCCESS — OFFLINE COPY | 11 files verified against `deployment-manifest.json` on the phone |
| Test certificate installation | SUCCESS | TrustedPublisher and Root stores accepted `Lumia950XLCamera Development Test` |
| Offline DISM package staging | SUCCESS | DISM exit 0; staged as `oem193.inf`; DriverStore directory `lumia950xlcamera.inf_arm64_adf8ef6b84f437a8` |
| Root test-device creation | SUCCESS | DevCon created `ROOT\CAMERA\0000` |
| Driver installation | SUCCESS | DevCon reported `Drivers installed successfully` |
| Driver loading | SUCCESS | `Lumia950XLCamera` service `STATE: 4 RUNNING`; DevCon reported `Driver is running` |
| AddDevice execution | DEVICE TESTED — INDIRECT | Running AVStream device confirms successful device initialization; no direct debug breakpoint/DbgPrint capture |
| StartDevice execution | DEVICE TESTED — INDIRECT | Device is running without a start error; direct callback tracing was not captured |
| Stop/Remove execution | NOT STARTED | |
| Physical camera enumeration | NOT APPLICABLE TO STAGE 1 | Root-enumerated INF only |
| Sensor communication | NOT IMPLEMENTED | |
| ISP initialization | NOT IMPLEMENTED | |
| Camera stream availability | NOT IMPLEMENTED | No capture filter |
| Actual image capture | NOT IMPLEMENTED | |
| Driver/device removal | NOT STARTED | Keep installed during continued testing; removal remains untested |
| Test-certificate removal | NOT STARTED | Keep installed during continued testing; removal remains untested |
| Boot-configuration restoration | NOT APPLICABLE TO OUR DEPLOYMENT | The log shows test signing and no-integrity-checks were already enabled; my scripts did not change them |

## Device and OS details

- Device: Microsoft Lumia 950 XL (RM-1116).
- Booted Windows version: **10.0.22000.1**, matching the offline image version reported by DISM.
- Boot configuration observed during the test: `testsigning Yes`, `nointegritychecks Yes`, recovery enabled. These were pre-existing settings, not changes made by this project.
- Package SHA256 manifest: verified on the phone before online installation.
- WinDbg session: not captured.
- Device instance: `ROOT\CAMERA\0000`.
- Service: `Lumia950XLCamera`, kernel driver, running, exit codes 0.

## Errors and observations

Initial DISM attempt returned 161 because a volume-GUID path was rejected as a network path. The script was corrected to use a temporary `W:` mount, removed the mount afterward, and the retry succeeded with DISM exit 0.

The online script's final PnPUtil command used an unsupported `/deviceid` option and printed help. This did not affect installation or loading. A corrected query is:

```bat
pnputil.exe /enum-devices /instanceid "ROOT\CAMERA\0000" /deviceids /drivers /properties
```

The successful Stage 1 result proves only that the independently built ARM64 AVStream foundation installs, initializes, and runs on the physical Lumia. It does not establish sensor, ISP, streaming, or image-capture functionality.
