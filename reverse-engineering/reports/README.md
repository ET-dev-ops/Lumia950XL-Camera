# Camera reverse-engineering report index

## Primary findings

- `CAMERA_RE_PROVENANCE.md` — tools, authority, coverage, cross-checks, and limitations.
- `CAMERA_ENTRY_AND_IOCTL_ANALYSIS.md` — verified entry points, AddDevice/PrepareHardware paths, dispatchers, and exact observed IOCTL constants.
- `CAMERA_ACPI_RESOURCE_MAP.md` — decoded DSDT/SSDT memory, interrupt, GPIO, parent/dependency, and AVS-child data.
- `CAMERA_EXTERNAL_DEPENDENCIES.md` — supporting platform/OS components and unresolved dependencies.

## Generated inventories

- `camera_binary_inventory.json` — complete package inventory, PE headers/imports/exports, selected strings, INF facts, calibration headers, and MainOS identity comparisons.
- `CAMERA_BINARY_INVENTORY.md` — compact binary table.
- `camera_external_dependencies.json` — machine-readable supporting-component inventory.
- `inf-decoded/` — UTF-8 copies of the original INFs for inspection; originals remain unchanged.
- `strings/` — offset-labelled ASCII and UTF-16LE strings for every camera-package PE image.

## Ghidra and REA

- `ghidra/` — per-program properties, function/string inventories, xrefs, and lifecycle decompilation.
- `ghidra/targeted/` — targeted pseudocode and assembly for core/sensor/platform/ISP/JPEG/flash/AVS/null-authentication functions.
- `../rea/` — REA doctor, PE import/export Evidence for all 31 package PE images, and an independent null-core decompilation Evidence record.

Human-facing architecture, comparison, hardware, and compatibility reports are in `camera/` at the workspace root. Static evidence does not establish physical camera functionality.
