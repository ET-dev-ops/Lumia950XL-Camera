# Camera Compatibility Assessment

## Current assessment

**BLOCKED for physical camera capture; READY FOR DEVICE TESTING only for the separate Stage 1 root-enumerated load-test package.**

The blocker is specific and evidenced: the WOA ARM64 core and sensor implementations are null placeholders, while the real ARM64 AVStream front end contains sensor-detection/registration and camera-core interface paths. The independent Stage 1 driver builds and packages successfully but intentionally has no capture filter and does not bind to camera hardware.

## Compatibility matrix

| Item | Static compatibility | Physical status | Required action |
|---|---|---|---|
| Original ARM32 camera SYS files | Not loadable as native ARM64 kernel drivers | Not tested | Reverse-engineer and reimplement; do not deploy as ARM64 |
| WOA ARM64 `qccamavs8994.sys` | Real AVStream/KS implementation; public front-end architecture matches Windows universal camera model | Unknown | Verify OS imports, private interfaces, sensor/core availability, and runtime logs |
| WOA ARM64 `qccamcore8994.sys` | Null placeholder | No core functionality expected from this binary | Replace or bypass with an independently implemented core contract |
| WOA ARM64 sensor SYS files | Identical null placeholders | No sensor detection expected from these binaries | Implement real ARM64 sensor drivers or change architecture |
| WOA ARM64 ISP/platform | Substantial real implementations | Unknown | Recover private contracts and verify PoFx/ACPI/CCI/SMMU dependencies |
| WOA calibration data | Most original DCC/DFC payloads preserved | Not validated | Map module IDs/revisions to files and verify consumers |
| Camera authentication | ARM64 component labelled Null | Unknown | Determine whether basic capture requires it |
| Independent Stage 1 driver | ARM64 WDM AVStream; API validation and packaging pass | Not deployed | Optional controlled root-device load test after approval |
| Independent physical camera driver | Not yet implemented | Not functional | Complete core/sensor contracts and real frame pipeline first |

## Selected architecture

The public capture front end must be a **WDM AVStream minidriver** for the documented Windows universal camera model. This is supported by Microsoft documentation and by the original/WOA `qccamavs8994.sys` implementation.

KMDF is appropriate for the original-style core, sensor, ISP, flash, and platform control drivers, as shown by their WDF loader dependencies and KMDF callback strings. KMDF alone does not implement the KS capture front end. UMDF is appropriate only for the separate authentication component; it is not selected for camera streaming.

The independent implementation therefore uses:

- `Lumia950XLCamera.sys`: WDM AVStream front-end foundation.
- Future KMDF core/sensor components if the compatibility-stack route is confirmed.
- Supported Windows SPB/PnP/PoFx interfaces where possible; private Qualcomm interfaces only after binary verification.

## Exact blockers and recommended implementation architecture

### Blockers

1. **Missing ARM64 sensor implementation (critical):** rear, front, and tertiary WOA SYS files are the same `LumiaNull` image. No sensor detection, DCC selection, bus transactions, NVM handling, or OIS implementation can be recovered from them.
2. **Missing ARM64 core implementation (critical):** the WOA core is the same null image. ARM64 AVS contains substantial core/VFE code, but its exact integration and the required external core contract are not yet fully reconstructed.
3. **Incomplete private ABI (critical for compatibility reuse):** `0x002326AB` is verified across AVS/platform/ISP, and additional constants are known, but interface GUIDs, output/function-table layouts, versions, callback semantics, and structure packing are not complete.
4. **Missing safe sensor programming model (critical):** firmware now supplies memory/interrupt/GPIO resources, but sensor I2C addresses, semantic GPIO roles, regulators, clocks, delays, DCC selection, and register sequences are not verified.
5. **OS/API compatibility unknown:** legacy KS profile, graphics allocation, PoFx, SMMU, ACPI, and sensor/ADSP dependencies require target-build verification. PE imports alone are insufficient.
6. **No physical runtime evidence:** the WOA changelog reports cameras and Windows Hello iris unavailable, but this session did not collect device logs or reproduce a failure.

### Recommended route

Use a **compatibility-first, independently implemented hybrid stack**:

- Keep the public Windows interface as a WDM AVStream minidriver.
- Develop new ARM64 KMDF core and sensor components with explicit, versioned internal interfaces derived from both callers and providers.
- Evaluate the real ARM64 AVS/ISP/platform/JPEG components as unmodified compatibility references or controlled test components only after their imports and private contracts are validated.
- Keep DCC/DFC/NVM/OIS data as separate, hash-verified inputs with per-module selection; never embed guessed initialization tables.
- Use the decoded ACPI resources as expected values and validate them against live `_CRS` data before any mapping or bus transaction.
- If the private ABI cannot be recovered reliably, fall back to a fully independent AVStream + KMDF hardware stack; that route remains blocked on MSM8994 ISP/CCI/SMMU/power documentation and safe physical testing.

The current Stage 1 synthetic-root driver remains only a build/lifecycle foundation and is not part of a physical camera binding.

## Feasibility

### Near-term feasible

- Controlled Stage 1 ARM64 driver-load testing on a synthetic root device.
- Recovery of AVS initialization, interface GUIDs, API version checks, and function-table contracts.
- Independent KMDF core/sensor lifecycle and read-only resource-discovery components.
- DCC format analysis and per-module selection logic.
- Reuse evaluation for real ARM64 AVS/ISP/platform components without modifying them.

### Not yet feasible to claim

- Sensor detection or image streaming.
- Safe register-level power sequencing.
- OIS, flash, JPEG, or authentication operation.
- Physical-camera installation package.
- Camera functionality based on the existing WOA null core/sensors.

## Physical-device evidence needed

Before replacing any existing component, collect read-only information from the test device:

1. Windows build and deployment variant.
2. Device Manager device IDs, status/problem codes, and installed driver versions for every ID in the dependency map.
3. PnP resource lists for `ACPI\QCOM2432`, `2434`, `2436`, `2439`, `245E`, `2467`, and the AVS parent, compared against the decoded firmware values in `reverse-engineering/reports/CAMERA_ACPI_RESOURCE_MAP.md`.
4. Existing setupapi/devcon logs and kernel debug output during camera activation.
5. Whether `KsInitializeDeviceProfile`, sensor interface notifications, and graphics/PoFx dependencies resolve on the installed Windows build.
6. The first failing AVS/core/sensor call, with symbols where available.

This evidence will distinguish driver absence from firmware, framework, and hardware-initialization failures.

## Development gates

1. **Stage 1 (complete build milestone):** AVStream entry, device lifecycle, resource logging, ARM64 SYS/PDB, INF/CAT, test signature. No capture claim.
2. **Stage 2:** Live physical IDs/resources reconciled with the decoded DSDT and core/sensor interface contracts recovered; separate non-capture diagnostic components.
3. **Stage 3:** Verified platform/CCI sensor detection with timeouts and rollback; no streaming claim.
4. **Stage 4:** Real AVStream filter/pins, format negotiation, ISP buffer/frame path, thermal handling.
5. **Stage 5:** Physical preview and still-image verification, then OIS/flash/JPEG/calibration features.

Every hardware claim requires corresponding physical-device evidence.
