# Camera reverse-engineering provenance and coverage

## Tools located and used without installation

- Ghidra `12.1.4`: `C:\Users\USER\rea-engines\ghidra_12.1.4_PUBLIC`.
- Bundled JDK `21.0.13`: `C:\Users\USER\rea-engines\jdk21.0.13_0`.
- REA `6.8.0`: `C:\Users\USER\rea\scripts\rea.mjs`, Node `24.22.1`.
- Microsoft `dumpbin` from the installed Visual Studio 2022 Build Tools.
- Microsoft ASL `5.0.0NT` from the installed Windows SDK `10.0.26100.0`.
- Python standard-library scripts under `reverse-engineering/analysis/`.

REA doctor reported the Ghidra provider and its Windows native authority checks healthy. Its unrelated agent-registration/skill checks were not changed. No setup, package acquisition, or tool installation was performed.

## Reference authority

Read-only references:

- `C:\Users\USER\Desktop\woa\MainOS-drivers`.
- `C:\Users\USER\Desktop\Lumia\WOA.Deployer\Downloaded`.

No reference binary, INF, catalog, calibration file, or firmware image was modified. Ghidra inputs are independent copies under `reverse-engineering/analysis/ghidra-input/`; `manifest.json` records original and copy SHA-256 values.

## Package coverage

The WOA camera package directory contains 95 files:

- 24 SYS files and 7 DLLs (31 PE images, including three CRT instances).
- 14 INFs.
- 28 catalogs.
- 21 DCC files and one DFC file.

All 31 PE images were parsed for architecture, entry point, sections, imports, exports, certificate-table presence, PDB path, SHA-256, and strings. REA completed 62 import/export inspections plus one doctor invocation; all 62 non-doctor commands exited successfully. Results are in `reverse-engineering/rea/`.

The independent Ghidra project `reverse-engineering/ghidra/Lumia950XL-Camera.gpr` contains 28 camera-specific programs (the three CRT instances were excluded from deep analysis). Default auto-analysis completed for all 28. The export script wrote function inventories, defined strings, string xrefs, and selected lifecycle pseudocode for every program. Targeted functions also have assembly listings under `reverse-engineering/reports/ghidra/targeted/`.

No original PDB was available. Ghidra logged that PDB processing could not locate the referenced files. Generated names and types therefore remain incomplete, and pseudocode is not original source.

## Cross-checks

- REA independently decompiled ARM64 null-core WdfDriverCreate wrapper `0x140001050`; its Evidence record is `reverse-engineering/rea/qccamcore8994.arm64.WdfDriverCreate.decompile.json` and matches the independent project's generated pseudocode.
- PE identities and import/export tables were independently parsed by the local Python inventory and REA.
- The four ARM64 null SYS files have identical SHA-256 `252FDF025383D8165D229DB26219892F438315EC3C45103EA5D2EF2E3301B2BA` and identical Ghidra program structure.
- ARM64 rear and tertiary flash files are also byte-identical to each other, SHA-256 `CF8845F49A5797EA35A3E72D872BC6F69EB08287DF846ADB983978AF7088E4BF`.
- The ten Qualcomm ARM32 SYS files shared between MainOS and WOA are byte-identical. All 22 WOA DCC/DFC payloads are byte-identical to MainOS counterparts. MainOS thermal files differ in certificate/signing data (and the resulting PE checksum), while MainOS `CameraAuthentication.dll` differs in its PE checksum and imported CRT name (`MSVCR120.dll` in MainOS versus `LUVCR120.dll` in the WOA package); none of these three is reported as byte-identical.
- The DSDT/SSDT section copies were hash-checked before and after removing only their four-byte EFI section headers. Decoded ASL is retained for independent review.
- Supporting non-camera-package components are separately inventoried in `CAMERA_EXTERNAL_DEPENDENCIES.md` and `camera_external_dependencies.json`; they are not counted as camera implementations.

## Important limitations

- Static analysis does not establish driver load success, sensor detection, streaming, or image capture.
- PE certificate-table presence and catalog existence are not signature validation.
- Imports do not prove that the target Windows build exports or supports every API.
- Strings do not prove that a feature is reachable; absence of strings alone does not prove code absence. Null-component conclusions also use file identity, size, imports, PDB provenance, entry/callback analysis, and INF `(Null)` labels.
- Function inventory counts are Ghidra observations, not claims about the original source's exact function count.
- No physical device, original phone OS, camera hardware, or live ACPI namespace was accessed.
