# Lumia 950 XL camera for Windows 11 ARM64

This project is building working rear and front cameras for the Lumia 950 XL (Qualcomm MSM8994) on Windows 11 ARM64. The aim is to match the Windows 10 Mobile camera stack one-to-one, with drivers that behave like the W10M ones. The design is reverse-engineered from the W10M drivers.

Evidence labels used throughout the docs:

| Label | Meaning |
|---|---|
| `[V]` | Verified in a shipped binary or in our source |
| `[HW]` | Seen on the phone |
| `[H]` | Hypothesis, not yet confirmed |

## Status (December 2026)

**Working on hardware `[HW]`** (sensor driver v0.5.3, phone build 22000):
- The rear camera streams.
- Windows Camera 2021.105.10.0 shows a live preview.
- The image is upright, the colours are correct, and the flash stays off.
- First photo (sensor driver v0.5.4a1, December 2026): a 1920×1080 JPEG through Windows.Media.Capture in about 1.1 s. Exposure is fixed, so the image is dark.

**Limits:**
- One fixed sensor mode: 2672×1504 binned, at about 18.6 fps.
- No photo-resolution switching. Photos larger than 2672×1504 (for example 4160×3120) fail, because the ISP would have to upscale.
- No autofocus, OIS or flash control.
- The front cameras are not done.

**Next steps:**
- Read the sensor's own limits.
- Switch sensor modes per request the way W10M does (full-resolution photos), following [`reverse-engineering/reports/SENSOR_MODE_SELECTION.md`](reverse-engineering/reports/SENSOR_MODE_SELECTION.md).

**Requirements on the phone:**
- Test signing.
- An ACPI DSDT override (VFE0 power component).
- Two small patches to the Qualcomm ARM64 AVS/ISP drivers.

This repository contains the scripts and specifications for those changes, not the patched files.

[`DEVELOPMENT_TRACKER.md`](DEVELOPMENT_TRACKER.md) and [`CAMERA_ROADMAP.md`](CAMERA_ROADMAP.md) hold the full history.

## Layout

| Path | Contents |
|---|---|
| `drivers/camera/` | Sensor/CSI kernel driver source (`source/sensor`), the Stage 1 AVStream driver, INFs, and build scripts |
| `drivers/camera/tests/` | Phone-side install and test scripts (MediaCapture client, trace helpers) |
| `drivers/camera/{acpi-override,avs-patch,isp-patch}/` | Scripts and notes that build the DSDT override and the AVS/ISP patches from your own copies of the files |
| `reverse-engineering/reports/` | Written findings: sensor streaming, CSI registers, VFE power, CPP, orientation, mode selection, and more |
| `reverse-engineering/{tools,dcc,analysis}/`, `ghidra/scripts/` | Our analysis scripts (Python, Ghidra Java) |
| `inventory/`, `camera/`, `documentation/` | Driver inventories, hardware maps and the build-environment notes |
| `AGENTS.md` | Working rules for this project |

Building: see [`drivers/camera/README.md`](drivers/camera/README.md) and [`documentation/development/BUILD_ENVIRONMENT.md`](documentation/development/BUILD_ENVIRONMENT.md). The sensor driver builds with `drivers/camera/build-sensor.ps1`. Test signing uses a certificate you create yourself with `drivers/camera/create-test-certificate.py`.

## Not included, on purpose

These files stay out of the repository:
- **Signing material:** test-signing keys and passwords.
- **Binaries:** every driver or system binary. That covers our builds, Qualcomm and Microsoft files, and the patched AVS/ISP drivers.
- **Proprietary-derived data:** the DCC camera tuning files and the tables derived from them, plus the Ghidra project and decompiled code.
- **Phone data:** partitions, crash dumps, traces and logs.

The tools here expect you to supply those files from your own phone image (for example via WOA Deployer).

## Related

- [WOA-Project/Lumia-Drivers](https://github.com/WOA-Project/Lumia-Drivers): the Lumia driver collection.
