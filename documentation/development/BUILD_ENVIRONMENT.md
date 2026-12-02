# Build and Reverse-Engineering Environment

Verified on **2026-11-29** on the Windows x64 host. This is an inventory of existing installations; nothing was installed or upgraded. Paths below were checked directly. Compiler and utility smoke tests did not use or modify any reference binaries.

## Status summary

| Component | Status | Verified version | Verified path / evidence |
|---|---|---|---|
| Ghidra | **Verified** | 12.1.4 PUBLIC, build 20260921 | `C:\Users\USER\rea-engines\ghidra_12.1.4_PUBLIC` |
| REA (Reverse Engineer Anything) | **Verified** | 6.8.0 | `C:\Users\USER\rea`; `node C:\Users\USER\rea\scripts\rea.mjs --version` returned `6.8.0` |
| Visual Studio 2022 Build Tools | **Verified** | 17.14.37906.3 (display 17.14.45) | `C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools` |
| MSVC 14.44 x64-host/ARM64-target cross compiler | **Verified; compiled an ARM64 object** | Toolset 14.44.35207; `cl` 19.44.35230 | `C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\bin\Hostx64\arm64` |
| Windows SDK 10.0.26100 | **Verified** | SDK folder 10.0.26100.0; installed product 10.1.26100.9457 | `C:\Program Files (x86)\Windows Kits\10` |
| WDK 10.0.26100 | **Verified** | WDK folder 10.0.26100.0; installed product 10.1.26100.6584 | `C:\Program Files (x86)\Windows Kits\10` |
| KMDF ARM64 libraries | **Verified; library members are AA64** | KMDF 1.15, 1.17, 1.19, 1.21, 1.23, 1.25, 1.27, 1.31, 1.33, 1.35 | `C:\Program Files (x86)\Windows Kits\10\Lib\wdf\kmdf\arm64` |
| `WindowsDriver.arm64.targets` | **Verified** | WDK 10.0.26100.0 | `C:\Program Files (x86)\Windows Kits\10\build\10.0.26100.0\WindowsDriver.arm64.targets` |
| WinDbg (classic) | **Verified** | 10.0.26100.6584 | `C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\windbg.exe` |
| WinDbg (Store/modern) | **Verified** | 1.2611.4001.0 | Package `Microsoft.WinDbg_1.2611.4001.0_x64__8wekyb3d8bbwe`; alias `C:\Users\USER\AppData\Local\Microsoft\WindowsApps\WinDbgX.exe` |
| `cl`, `link`, `lib`, `dumpbin` | **Verified** | 14.44.35230.0 tools; `cl` reports 19.44.35230 for ARM64 | MSVC `bin\Hostx64\arm64` directory above |
| `signtool` | **Verified; help executed** | Product 10.0.26100.9457 (file version string `4.00 (WinBuild.160101.0800)`) | `C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\signtool.exe` |
| `stampinf` | **Verified; help executed** | 10.0.26100.6584 | `C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\stampinf.exe` |
| `Inf2Cat` | **Verified; help executed** | 1.0.0519.24 (`1.0.0519.24+3dc05997`) | `C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x86\Inf2Cat.exe` |
| `makecert` | **Verified; help executed** | 10.0.26100.9457 | `C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0\x64\MakeCert.exe` |

All specifically requested components were found. Relevant limitations are listed under **Blockers and caveats**.

## Reverse-engineering tools

### Ghidra

- Installation root: `C:\Users\USER\rea-engines\ghidra_12.1.4_PUBLIC`
- GUI launcher: `C:\Users\USER\rea-engines\ghidra_12.1.4_PUBLIC\ghidraRun.bat`
- Headless launcher: `C:\Users\USER\rea-engines\ghidra_12.1.4_PUBLIC\support\analyzeHeadless.bat`
- Version metadata: `C:\Users\USER\rea-engines\ghidra_12.1.4_PUBLIC\Ghidra\application.properties`
- Ghidra revision: `8b6bbb857accdfa20dc5b2f5dea471178c2e9fbc`
- Compatible bundled JDK: `C:\Users\USER\rea-engines\jdk21.0.13_0`
- JDK version: Amazon Corretto `21.0.13+11-LTS`; `java.exe` file version `21.0.13.0`

REA doctor validated the Ghidra installation, version, headless launcher, native decompiler, 64-bit JDK, and Windows native authority. Its Ghidra checks were all healthy.

PowerShell invocation:

```powershell
$env:GHIDRA_INSTALL_DIR = 'C:\Users\USER\rea-engines\ghidra_12.1.4_PUBLIC'
$env:JAVA_HOME = 'C:\Users\USER\rea-engines\jdk21.0.13_0'
& "$env:JAVA_HOME\bin\java.exe" -version
& "$env:GHIDRA_INSTALL_DIR\support\analyzeHeadless.bat"
```

### REA

- Source/runtime checkout: `C:\Users\USER\rea`
- CLI entry point: `C:\Users\USER\rea\scripts\rea.mjs`
- Compiled runtime: `C:\Users\USER\rea\dist`
- Package/version metadata: `C:\Users\USER\rea\package.json`
- Verified source revision: `47cedcc93aa639fb8445ab344308a6837d2b9d5a`
- Node.js used for verification: `C:\Program Files\nodejs\node.exe`, version `24.22.1`

The `rea` command is **not on `PATH`**; invoke the existing checkout directly:

```powershell
$env:GHIDRA_INSTALL_DIR = 'C:\Users\USER\rea-engines\ghidra_12.1.4_PUBLIC'
$env:JAVA_HOME = 'C:\Users\USER\rea-engines\jdk21.0.13_0'
node C:\Users\USER\rea\scripts\rea.mjs --version
node C:\Users\USER\rea\scripts\rea.mjs doctor --json
node C:\Users\USER\rea\scripts\rea.mjs providers --json
```

`doctor --json` exits nonzero because unrelated optional providers/registrations are absent or stale. This does **not** indicate a Ghidra failure: every Ghidra-specific check passed.

## Native build tools

### Visual Studio and MSBuild

- Build Tools root: `C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools`
- `vswhere`: `C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe`
- Developer launcher: `C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\Common7\Tools\LaunchDevCmd.bat`
- x64-host/ARM64-target environment: `C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsamd64_arm64.bat`
- MSBuild: `C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe`
- MSBuild version: `17.14.60.43110`

Version query:

```powershell
& 'C:\Program Files (x86)\Microsoft Visual Studio\Installer\vswhere.exe' -all -products * -format json
& 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe' -version -nologo
```

### MSVC ARM64 cross tools

Directory:

```text
C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\bin\Hostx64\arm64
```

Executables in that directory:

- `cl.exe` — Microsoft C/C++ Optimizing Compiler `19.44.35230 for ARM64`
- `link.exe` — Incremental Linker `14.44.35230.0`
- `lib.exe` — Library Manager `14.44.35230.0`
- `dumpbin.exe` — COFF/PE Dumper `14.44.35230.0`

ARM64 MSVC libraries are at:

```text
C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\lib\arm64
```

A real compile smoke test produced `reverse-engineering\analysis\build_environment_probe.obj` from `build_environment_probe.c`. `dumpbin /headers` reported:

```text
AA64 machine (ARM64)
```

Repeat the smoke test from a Command Prompt:

```bat
call "C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Auxiliary\Build\vcvarsamd64_arm64.bat"
cl.exe /nologo /c "C:\Users\USER\Desktop\Lumia950XL-Kimi-Development\reverse-engineering\analysis\build_environment_probe.c" /Fo"C:\Users\USER\Desktop\Lumia950XL-Kimi-Development\reverse-engineering\analysis\build_environment_probe.obj"
dumpbin.exe /headers "C:\Users\USER\Desktop\Lumia950XL-Kimi-Development\reverse-engineering\analysis\build_environment_probe.obj"
```

One-shot PowerShell build form (the initialized environment lasts for this command):

```powershell
$vs = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools'
cmd.exe /d /s /c "`"$vs\VC\Auxiliary\Build\vcvarsamd64_arm64.bat`" >nul && cl.exe /nologo /c path\to\source.c /Fopath\to\source.obj"
```

## Windows SDK and WDK

### SDK/WDK roots and ARM64 inputs

```text
Kit root:             C:\Program Files (x86)\Windows Kits\10
SDK/WDK version:      10.0.26100.0
SDK tools:            C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0
WDK build files:      C:\Program Files (x86)\Windows Kits\10\build\10.0.26100.0
User-mode headers:    C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0\um
Kernel-mode headers:  C:\Program Files (x86)\Windows Kits\10\Include\10.0.26100.0\km
KMDF headers:         C:\Program Files (x86)\Windows Kits\10\Include\wdf\kmdf
User-mode ARM64 libs: C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0\um\arm64
Kernel ARM64 libs:    C:\Program Files (x86)\Windows Kits\10\Lib\10.0.26100.0\km\arm64
KMDF ARM64 libs:      C:\Program Files (x86)\Windows Kits\10\Lib\wdf\kmdf\arm64
```

Verified representative files:

- `Include\10.0.26100.0\um\Windows.h`
- `Include\10.0.26100.0\km\ntddk.h`
- `Include\wdf\kmdf\1.35\wdf.h`
- `Lib\10.0.26100.0\um\arm64\kernel32.lib`
- `Lib\10.0.26100.0\km\arm64\ntoskrnl.lib`
- `Lib\wdf\kmdf\arm64\1.35\wdfdriverentry.lib`
- `Lib\wdf\kmdf\arm64\1.35\wdfldr.lib`
- `build\10.0.26100.0\WindowsDriver.arm64.targets`

`dumpbin /headers` reported `AA64 machine (ARM64)` for members of both KMDF 1.35 libraries and `ntoskrnl.lib`.

For a KMDF project, select the KMDF version deliberately rather than hard-coding 1.35 for every target. For example, KMDF 1.15 inputs are under `Include\wdf\kmdf\1.15` and `Lib\wdf\kmdf\arm64\1.15`; KMDF 1.35 inputs use the corresponding `1.35` directories.

### Driver project build command

For a WDK `.vcxproj` with working WDK/Visual Studio toolset integration, the normal command is:

```powershell
$vs = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools'
$project = 'C:\Users\USER\Desktop\Lumia950XL-Kimi-Development\drivers\camera\Lumia950XLCamera.vcxproj'
cmd.exe /d /s /c "`"$vs\VC\Auxiliary\Build\vcvarsamd64_arm64.bat`" >nul && `"$vs\MSBuild\Current\Bin\MSBuild.exe`" `"$project`" /m /t:Build /p:Configuration=Release /p:Platform=ARM64 /p:WindowsTargetPlatformVersion=10.0.26100.0"
```

The independent camera project now builds successfully using explicit WDK props/targets with the v143 compiler; see the verified project result below. The standalone ARM64 compiler smoke test also ran successfully.

## Utility commands

Use explicit paths in scripts. In particular, `Inf2Cat.exe` and `MakeCert.exe` were not added to `PATH` by `vcvarsamd64_arm64.bat`.

```powershell
$kitBin = 'C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0'

& "$kitBin\x64\signtool.exe" /?
& "$kitBin\x64\stampinf.exe" /?
& "$kitBin\x86\Inf2Cat.exe" /?
& "$kitBin\x64\MakeCert.exe" /?
```

Typical packaging/signing forms (replace placeholders; these commands were not run against project drivers):

```powershell
& "$kitBin\x64\stampinf.exe" -f path\to\driver.inf -a arm64 -d 01/01/2026 -v 1.0.0.0
& "$kitBin\x86\Inf2Cat.exe" /driver:path\to\driver-package /os:10_GE_ARM64 /verbose
& "$kitBin\x64\signtool.exe" sign /fd SHA256 /f path\to\certificate.pfx /p 'PASSWORD' path\to\driver.sys
& "$kitBin\x64\signtool.exe" verify /kp /v path\to\driver.sys
```

`makecert` is present only as a legacy test-certificate utility; do not treat a self-signed test certificate as production driver signing.

## Verified independent ARM64 driver build

On 2026-11-29, `drivers/camera/build-driver.ps1` completed both Debug and Release ARM64 builds. The resulting SYS files report `AA64 machine (ARM64)`, PE32+, Native subsystem, and `GsDriverEntry`. The ARM64 Windows Driver API validator passed. `stampinf` and `Inf2Cat /os:10_GE_ARM64` completed with zero errors/warnings, and the SYS/CAT files were test-signed with the workspace-local certificate. Build logs are under `drivers/camera/build/logs/`; packages are under `drivers/camera/packages/`.

The initial MSB8020 toolset-integration error, missing INF metadata, API-validator path, Inf2Cat OS identifier, and postdated DriverVer were diagnosed and corrected in the independent project/script. No SDK/WDK/MSVC reinstallation was performed.

## WinDbg

Classic x64 debugger:

```powershell
& 'C:\Program Files (x86)\Windows Kits\10\Debuggers\x64\windbg.exe'
```

ARM64 and x86 classic debugger binaries also exist under `Debuggers\arm64` and `Debuggers\x86`. The modern Store installation can be launched with:

```powershell
WinDbgX.exe
```

The `WinDbgX.exe` entry in `WindowsApps` is a zero-length app execution alias, not the package binary itself; its presence was verified together with the installed Appx package version.

## Blockers and caveats

1. **WDK Visual Studio toolset integration was not found, and the independent project works around it without installation.** Under `MSBuild\Microsoft\VC\v170\Platforms`, every platform currently exposes only the `v143` toolset; there is no ARM64 `WindowsKernelModeDriver10.0` toolset directory. The WDK kit files themselves, including `WindowsDriver.arm64.targets`, are present. `drivers/camera/Lumia950XLCamera.vcxproj` explicitly imports the WDK 10.0.26100 props/targets while selecting v143, supplies ARM64 include/lib/API-validation paths, and builds successfully. No installation or system configuration change was needed.
2. **Build tools are not initialized in a normal shell.** `cl`, `link`, `lib`, `dumpbin`, `signtool`, `stampinf`, `Inf2Cat`, and `makecert` were not initially on `PATH`. Call `vcvarsamd64_arm64.bat` for MSVC and use explicit SDK paths for packaging tools.
3. **Default Java is incompatible with this Ghidra.** `java` on `PATH` is Amazon Corretto 17.0.21.1, while Ghidra 12.1.4 requires Java 21 or newer. Set `JAVA_HOME` to `C:\Users\USER\rea-engines\jdk21.0.13_0` as shown above.
4. **Ghidra and REA are not on `PATH`.** Use their absolute paths or set the environment variables shown above.
5. **`Inf2Cat.exe` architecture availability:** only the x86 copy was found in the 10.0.26100.0 tools directory. It runs on the x64 host and can generate ARM64 catalogs; no x64 or ARM64 `Inf2Cat.exe` was found there.
6. **REA doctor's overall result is nonzero for unrelated configuration.** Optional Hopper, IDA, JADX, and Kuna providers and several agent registrations are missing/stale. Ghidra itself passed all REA health checks. No setup or registration changes were made.
