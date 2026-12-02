# Lumia 950 XL camera ACPI resource map

## Provenance and evidence boundary

**VERIFIED FIRMWARE OBSERVATION:** the downloaded Lumia 950 XL UEFI package contains a DSDT and SSDT with the camera device IDs used by the WOA INFs.

Source files (read-only):

- `MSM8994.UEFI.Lumia.950.XL/Ffs/7E374E25-8E01-4FEE-87F2-390C23C606CDFVMAIN/7E374E25-8E01-4FEE-87F2-390C23C606CDSEC8.raw`
  - Build metadata names `Lumia950XLPkg/AcpiTables/8994/builtin/DSDT.aml`.
  - SHA-256 of the original section file: `98AF5A48CF1ABD6486655702435D41A49413F696EC243AC3C8C54D225B70A51C`.
- `.../7E374E25-8E01-4FEE-87F2-390C23C606CDSEC12.raw`
  - Build metadata names `Lumia950XLPkg/AcpiTables/8994/builtin/SSDT.aml`.
  - SHA-256 of the original section file: `9EFD2D3869CD4382425C8E65ECC1BD2629DCC915EBD72E8ADA81F035B5050559`.

Each raw section has a four-byte EFI section header. Independent copies with that header removed are:

- `reverse-engineering/analysis/acpi/DSDT-table.aml`, SHA-256 `BE6CB0C5B66590FEDF53D265C2D72DD8AD3C8EA61E1997C4FC8CE4538D7260FB`.
- `reverse-engineering/analysis/acpi/SSDT-table.aml`, SHA-256 `DDF3E9FC53ED2C65F92C3EC8A04C2CB20DE3FA9A089A90C1563540C74C7C8DFA`.

The existing Microsoft ASL 5.0.0NT tool from the installed Windows SDK unassembled them with `/u /ResDecode`. Generated ASL is retained beside the AML copies. Resource values below come from that decoded firmware, not from guesswork. They are **device resources**, not register-offset documentation or permission to program hardware blindly.

## Camera devices and dependencies

| ACPI device / INF ID | Firmware resources | `_DEP` / parent evidence |
|---|---|---|
| `CAMP` / `ACPI\QCOM245E` — platform | Memory `0xFDA0C000`, length `0x3FFF`; memory `0xFDA00000`, length `0x47`; interrupt `0x52`; GIO0 GPIOs `0x5C`, `0x5B`, `0x66`, `0x6A`, `0x68`, `0x69`, `0x0C`, `0x08`, `0x15`; PM02 GPIO `0x508` | Depends on `PEP0` and `PMIC`. `INFO` returns `0x60000`; its consumer/layout is not inferred. |
| `CAMS` / `ACPI\QCOM2434` — rear/primary sensor | Memory `0xFDA08000`, length `0x3FF`; memory `0xFDA0AC00`, length `0x3FF`; interrupt `0x53` | Depends on `CAMP` and `PEP0`. |
| `CAMF` / `ACPI\QCOM2439` — front/secondary sensor | Memory `0xFDA08800`, length `0x3FF`; memory `0xFDA0B400`, length `0x3FF`; interrupt `0x55` | Depends on `CAMP`, `PEP0`, and `CAMS`. |
| `CAMT` / `ACPI\QCOM2436` — tertiary/iris path | Memory `0xFDA08C00`, length `0x3FF`; interrupt `0x56` | Depends on `CAMP`, `PEP0`, and `CAMF`. |
| `FLSH` / `ACPI\QCOM244B` — rear flash | Empty resource template | Depends on `CAMF`, `CAMS`, and `PEP0`. |
| `FLHT` / `ACPI\QCOM244C` — tertiary flash | PM02 interrupt GPIOs `0xE9F` and `0xE9E`; PM02 I/O GPIOs `0xE9F` and `0xE9E` | Depends on `CAMT`, `PEP0`, and `FLSH`. |
| `JPGE` / `ACPI\QCOM2467` — JPEG | Memory `0xFDA1C000`/`0x320`; `0xFDA60000`/`0xC34`; `0xFDA20000`/`0x320`; `0xFDAA0000`/`0x1A0`; interrupts `0x5B`, `0x5C`, `0x150` | Depends on `CAMP`, `MMU2`, and `PEP0`. |
| `VFE0` / `ACPI\QCOM2432` — ISP | Memory `0xFDA0A000`/`0xBFF`; `0xFDA40000`/`0x1FFF`; `0xFDA18000`/`0x3FFF`; `0xFDA04000`/`0x3FFF`; `0xFDA10000`/`0x3FFF`; `0xFE09C000`/`0x90`; `0xFDA14000`/`0x3FFF`; `0xFD878000`/`0x7FF`; interrupts `0x59`, `0x57`, `0x51`, `0x5A`, `0x15C` | Depends on `MMU1`, `PEP0`, and `CAMP`. |
| `AVS0` / `VIDEO\QCOM_AVStream_8994` — AVStream child | Empty resource template; `_ADR = 0x24321` | Child descriptor is returned by the graphics device's `CHDV` method. Depends on `MMU1` and `VFE0`. `CHDV` supplies device string `QCOM_AVStream_8994`, description `Qualcomm Camera AVStream Mini Driver`, and compatible IDs `VEN_QCOM&DEV__AVSTREAM` and `QCOM_AVSTREAM`. |
| `TZ70` / `ACPI\MSHW1011` — camera thermal zone | Thermal-zone data, not a camera MMIO mapping | `_DEP` on `PEP0`; `_TZD` lists CPU4–CPU7. |
| `CESP` / `ACPI\MSHW1010` — camera ESP | SSDT device has `_HID` and `_UID = 1`, no local `_CRS` | No hardware resource is inferred from the empty SSDT device body. |

## Supporting platform devices

| Device | ID and role | Verified resources/relationship |
|---|---|---|
| `PEP0` | `QCOM2425` / `PNP0D80`; power engine | Repeated camera `_DEP` target. Its presence in firmware does not prove that the installed Windows PEP driver supports every camera power operation. |
| `PMIC` | `QCOM2455`; PMIC client | Depends on `SPMI`; camera platform depends on it. |
| `SPMI` | `QCOM2404`; SPMI bus | Memory `0xFC4C0000`, length `0x100000`; PMIC dependency. |
| `GIO0` | `QCOM2405`; SoC GPIO | Memory `0xFD510000`, length `0x2000`; supplies the listed CAMP GPIO resources. |
| `PM02` | `QCOM2458`, UID 2; PMIC GPIO | Depends on `PMIC`; supplies CAMP/FLHT PMIC GPIO resources. |
| `MMU1` | `QCOM2400`, UID 1; SMMU instance | Memory `0xFDA44000`, length `0xB000`; interrupts `0x5E`, `0x60`, `0x61`, `0x62`; VFE0/AVS0 dependency. |
| `MMU2` | `QCOM2400`, UID 2; SMMU instance | Memory `0xFDA64000`, length `0xC000`; interrupts `0x63`, `0x65`, `0x66`, `0x67`, `0x68`; JPGE dependency. |
| `ABD_` | `QCOM2431`; ACPI bridge/device service | Referenced by camera `_PS0`/`_PS3` methods before writing device state through `PEP0.FLD0`. Exact runtime protocol is not inferred. |

The corresponding WOA platform INFs bind `qci2c8994.sys` to `QCOM240E`, `qcgpio.sys` to `QCOM2405`, `qcsmmu8994.sys` to `QCOM2400`, `qcpmic8994.sys` to `QCOM2455`, `qcpmicgpio8994.sys` to `QCOM2458`, `qcspmi8994.sys` to `QCOM2404`, `qcabd8994.sys` to `QCOM2431`, and `QCpep8994.sys` to `QCOM2425`. These are installation correlations; no claim is made that every binary is compatible with the target Windows build.

## Correlation with decompiled PrepareHardware routines

- ARM64 platform PrepareHardware (`0x14003B374`) contains mapping paths for memory resources at indices 0, 1, and 2 and parses GPIO vendor resources. The DSDT supplies two memory resources, then an interrupt and ten GPIO resources, so only the first two mapping paths are exercised by this static resource shape. The decompiler's resource-loop indices and the firmware resource order must be preserved in any compatibility analysis; no hard-coded replacement mapping is recommended.
- ARM64 ISP PrepareHardware (`0x140074ABC`) maps memory resources by index. VFE0's firmware resource list supplies eight memory regions followed by five interrupts. This correlation is useful for validating a live `_CRS`, but no register offset within any region is known from this evidence.
- ARM64 JPEG PrepareHardware (`0x140022474`) maps memory at resource indices 0, 1, 3, and 5 and registers interrupts at indices 2, 4, and 6. JPGE's decoded `_CRS` has exactly that alternating memory/interrupt layout. This is a strong static caller/firmware correlation.
- Original ARM32 rear-sensor PrepareHardware (`0x0083D220`) maps two memory resources. CAMS's `_CRS` supplies two memory regions followed by an interrupt, matching that static shape.

## Exact remaining hardware blockers

1. A live device must confirm that the installed firmware exposes the same `_CRS` objects and resource order; a downloaded UEFI image is not a live-device readback.
2. The resource bases above do not identify sensor I2C addresses, sensor register addresses, regulator IDs, clock IDs, reset polarity, delays, or CSI lane settings.
3. No VFE/ISPIF/CPP/JPEG register offsets or command layouts are inferred from region bases.
4. The DCC/DFC payloads remain the source of module-specific configuration; their formats and per-module selection must be analyzed before hardware transactions.
5. The ARM64 null sensor/core images cannot consume these resources as a real camera stack. A new implementation must supply the missing sensor/core behavior even though the firmware resources are now identified.
