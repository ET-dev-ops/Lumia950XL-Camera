# Project Rules for Development Agents

- Workspace root: `C:\Users\USER\Desktop\Lumia950XL-Kimi-Development`. Keep all outputs here.
- Never modify, create, delete, or rename anything in `C:\Users\USER\Desktop\Windows11Mobile-Drivers`.
- Original FFU/VHDX, `C:\Users\USER\Desktop\woa\MainOS-drivers`, and `C:\Users\USER\Desktop\Lumia\WOA.Deployer\Downloaded` are read-only references.
- Do not flash a bootloader, deploy a driver, change signature enforcement, or replace a system driver without explicit user approval.
- Do not invent hardware registers, IOCTLs, GPIOs, power sequences, or initialization data. Label verified evidence separately from hypotheses.
- Never mark a driver `FUNCTIONAL` from compilation alone. Physical-device evidence is required.

## Camera build

```powershell
.\drivers\camera\build-driver.ps1 -Configuration Debug
.\drivers\camera\build-driver.ps1 -Configuration Release
```

The script verifies AA64/Native output, runs ARM64 API validation, stamps a package-copy of the INF, and runs Inf2Cat for `10_GE_ARM64`. Test signing requires the workspace-local PFX/password under `drivers/camera/build/signing`; never distribute those private files.

## Reverse engineering

- Ghidra project: `reverse-engineering/ghidra/Lumia950XL-Camera.gpr`.
- Ghidra 12.1.4 requires the bundled JDK 21 at `C:\Users\USER\rea-engines\jdk21.0.13_0`.
- REA outputs: `reverse-engineering/rea/`.
- Camera reports: `camera/` and `reverse-engineering/reports/`.

Update `DEVELOPMENT_TRACKER.md` and relevant camera/testing documents when implementation, build, or test status changes.
