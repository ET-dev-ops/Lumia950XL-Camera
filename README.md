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
- W10M sensor-mode switching (sensor driver v0.5.4b, December 2026): preview runs the sensor at 30 fps in the W10M mode for its aspect ratio. Full-resolution photos work: 4192×2358 and 1920×1080 from the 5344×3008 mode, and 4160×3120 from the 4992×3744 mode.

**Limits:**
- Only the RAW10 sensor modes are used so far (an interim step, not W10M). The DPCM modes that W10M uses for faster preview, 1080p60 and the 4K path need CSI DPCM support first.
- Exposure and gain are fixed: there is no auto-exposure yet, so images are dark.
- No autofocus, OIS or flash control.
- The front cameras are not done.

**Next steps:**
- Auto-exposure and gain (the W10M sensor writes exposure and gain from the camera stack's commands; we handle none yet).
- The DPCM sensor modes and video modes (1080p60, 4K), following [`reverse-engineering/reports/SENSOR_MODE_SELECTION.md`](reverse-engineering/reports/SENSOR_MODE_SELECTION.md) and [`V054B_MODE_SWITCH_PLAN.md`](reverse-engineering/reports/V054B_MODE_SWITCH_PLAN.md) Phase 2.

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
