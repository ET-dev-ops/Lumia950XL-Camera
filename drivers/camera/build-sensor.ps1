[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug',
    [switch]$TestSign,
    [string]$PfxPath,
    [string]$PfxPassword
)

$ErrorActionPreference = 'Stop'
$projectDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$msbuild = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe'
$dumpbin = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\bin\Hostx64\arm64\dumpbin.exe'
$libtool = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\bin\Hostx64\arm64\lib.exe'
$kitBin = 'C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0'
$stampinf = Join-Path $kitBin 'x64\stampinf.exe'
$inf2cat = Join-Path $kitBin 'x86\Inf2Cat.exe'
$signtool = Join-Path $kitBin 'x64\signtool.exe'

foreach ($tool in @($msbuild, $dumpbin, $libtool, $stampinf, $inf2cat, $signtool)) {
    if (-not (Test-Path -LiteralPath $tool)) { throw "Required tool not found: $tool" }
}

$runtimeObj = Join-Path $projectDir 'build\runtime\secpushpop.obj'
if (-not (Test-Path -LiteralPath $runtimeObj)) {
    $runtimeDir = Split-Path -Parent $runtimeObj
    New-Item -ItemType Directory -Path $runtimeDir -Force | Out-Null
    $libcmt = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\lib\arm64\libcmt.lib'
    $member = 'D:\a\_work\1\s\Intermediate\crt\vcstartup\build\mt\libcmt_mt_kernel32.vcxproj\objr\arm64\secpushpop.obj'
    & $libtool "/extract:$member" "/out:$runtimeObj" $libcmt
    if ($LASTEXITCODE -ne 0) { throw 'Failed to extract the ARM64 MSVC security runtime object.' }
}

# v0.3.0: generate the sensor register tables from the read-only reference copy of the
# original module file. The generated header holds proprietary module data; it lives
# under build\ and must not be redistributed.
$dccSource = 'C:\Users\USER\Desktop\woa\MainOS-drivers\0AEACA05.dcc'
$dccHeader = Join-Path $projectDir 'build\generated\lumia_dcc_tables.h'
$streamMode = 4
& python (Join-Path $projectDir 'tools\gen_dcc_tables.py') $dccSource $dccHeader $streamMode
if ($LASTEXITCODE -ne 0) { throw 'DCC table generation failed.' }

# v0.5.4b: modes.c must match the reference model (reverse-engineering/dcc/dcc_mode_descriptors.py)
# on every line of the PC parity script before a driver is built (V054B_MODE_SWITCH_PLAN.md 4.3).
& python -I (Join-Path $projectDir 'tests\pc\modes_parity.py') --dcc $dccSource
if ($LASTEXITCODE -ne 0) { throw 'modes.c parity test failed.' }

# v0.4.12: byte-exact chromatix tuning tables from the read-only reference copy of the original
# W10M rear sensor driver (hash-verified by the generator). Proprietary; stays under build\.
$chromatixSource = 'C:\Users\USER\Desktop\woa\MainOS-drivers\qccamrearsensor_primarySMIApp8994.sys'
$chromatixHeader = Join-Path $projectDir 'build\generated\lumia_chromatix_tables.h'
& python -I (Join-Path $projectDir 'tools\gen_chromatix_tables.py') $chromatixSource $chromatixHeader
if ($LASTEXITCODE -ne 0) { throw 'Chromatix table generation failed.' }

$logDir = Join-Path $projectDir 'build\logs'
New-Item -ItemType Directory -Path $logDir -Force | Out-Null
$buildLog = Join-Path $logDir "msbuild-sensor-$Configuration-arm64.log"
& $msbuild (Join-Path $projectDir 'Lumia950XLSensor.vcxproj') `
    /m /t:Rebuild /p:Configuration=$Configuration /p:Platform=ARM64 `
    /v:minimal /nologo /fl1 "/flp1:logfile=$buildLog;verbosity=normal"
if ($LASTEXITCODE -ne 0) { throw "Sensor build failed. See $buildLog" }

$sys = Join-Path $projectDir "build\sensor\$Configuration\Lumia950XLSensor.sys"
$pdb = Join-Path $projectDir "build\sensor\$Configuration\Lumia950XLSensor.pdb"
$headers = & $dumpbin /headers $sys | Out-String
if ($LASTEXITCODE -ne 0 -or $headers -notmatch 'AA64 machine \(ARM64\)' -or
    $headers -notmatch 'subsystem \(Native\)') {
    throw 'Sensor SYS is not a verified ARM64 Native PE image.'
}

# ApiValidator/aitstatic exits 193 on this KMDF output. Use a strict import
# allowlist so that no unexpected direct dependency escapes review.
$imports = & $dumpbin /imports $sys | Out-String
$allowed = @{
    'ntoskrnl.exe' = @('DbgPrintEx', 'RtlCopyUnicodeString', 'RtlInitUnicodeString', 'IoGetDeviceInterfaces', 'ExFreePoolWithTag', 'ExAllocatePoolWithTag', 'KeDelayExecutionThread', 'MmMapIoSpace', 'MmUnmapIoSpace', 'ZwFlushKey')
    'hal.dll' = @('KeGetCurrentIrql', 'KeQueryPerformanceCounter')   # v0.4.2: AVS probe call timestamps
    'wdfldr.sys' = @('WdfVersionUnbind', 'WdfLdrQueryInterface', 'WdfVersionBind', 'WdfVersionBindClass', 'WdfVersionUnbindClass')
}
$currentModule = ''
$seen = @{}
foreach ($line in ($imports -split "`r?`n")) {
    if ($line -match '^\s*Summary\s*$') {
        $currentModule = ''
        continue
    }
    if ($line -match '^\s+([A-Za-z0-9_.-]+\.(?:exe|dll|sys))\s*$') {
        $currentModule = $Matches[1].ToLowerInvariant()
        if (-not $allowed.ContainsKey($currentModule)) {
            throw "Unexpected imported module: $currentModule"
        }
        $seen[$currentModule] = @()
        continue
    }
    if ($currentModule -and $line -match '^\s+[0-9A-Fa-f]+\s+([A-Za-z_][A-Za-z0-9_]*)\s*$') {
        $function = $Matches[1]
        if ($allowed[$currentModule] -notcontains $function) {
            throw "Unexpected import: $currentModule!$function"
        }
        $seen[$currentModule] += $function
    }
}
foreach ($module in $allowed.Keys) {
    if (-not $seen.ContainsKey($module)) {
        # Release optimization can remove PAGED_CODE's KeGetCurrentIrql import.
        if ($module -eq 'hal.dll') { continue }
        throw "Expected import module missing: $module"
    }
    foreach ($function in $allowed[$module]) {
        if ($seen[$module] -notcontains $function) {
            # Small RTL routines may be inlined by the compiler.
            if ($function -eq 'RtlInitUnicodeString') { continue }
            throw "Expected import missing: $module!$function"
        }
    }
}
Write-Host 'Strict direct-import allowlist passed (WDK ApiValidator tool error 193 is tracked separately).'

$packageName = "Lumia950XLSensor-Stage2-$Configuration-ARM64"
$packageDir = Join-Path $projectDir "packages\$packageName"
if (Test-Path -LiteralPath $packageDir) { Remove-Item -LiteralPath $packageDir -Recurse -Force }
New-Item -ItemType Directory -Path $packageDir -Force | Out-Null
Copy-Item -LiteralPath $sys -Destination $packageDir
Copy-Item -LiteralPath $pdb -Destination $packageDir
Copy-Item -LiteralPath (Join-Path $projectDir 'inf\Lumia950XLSensor.inf') -Destination $packageDir
Copy-Item -LiteralPath (Join-Path $projectDir 'tests\Install-Stage2-Sensor.cmd') -Destination $packageDir
Copy-Item -LiteralPath (Join-Path $projectDir 'tests\Dump-AvsProbe.cmd') -Destination $packageDir
foreach ($script in 'Enable-CamTrace.cmd', 'Collect-CamTrace.cmd', 'Disable-CamTrace.cmd') {
    Copy-Item -LiteralPath (Join-Path $projectDir "tests\$script") -Destination $packageDir
}
New-Item -ItemType Directory -Path (Join-Path $packageDir 'tools') -Force | Out-Null
Copy-Item -LiteralPath 'C:\Program Files (x86)\Windows Kits\10\Tools\10.0.26100.0\arm64\devcon.exe' `
    -Destination (Join-Path $packageDir 'tools\devcon.exe')

$packageInf = Join-Path $packageDir 'Lumia950XLSensor.inf'
& $stampinf -f $packageInf -a arm64 -d '12/03/2026' -v '0.5.4.2'
if ($LASTEXITCODE -ne 0) { throw "stampinf failed: $LASTEXITCODE" }

if ($TestSign) {
    if (-not $PfxPath -or -not (Test-Path -LiteralPath $PfxPath)) {
        throw 'TestSign requires an existing PFX file.'
    }
    $publicCertificate = [System.IO.Path]::ChangeExtension($PfxPath, '.cer')
    if (-not (Test-Path -LiteralPath $publicCertificate)) { throw 'Public test certificate not found.' }
    Copy-Item -LiteralPath $publicCertificate -Destination $packageDir
}

& $inf2cat /driver:$packageDir /os:10_GE_ARM64 /verbose
if ($LASTEXITCODE -ne 0) { throw "Inf2Cat failed: $LASTEXITCODE" }

if ($TestSign) {
    $signArgs = @('sign', '/v', '/fd', 'SHA256', '/f', $PfxPath)
    if ($PSBoundParameters.ContainsKey('PfxPassword')) { $signArgs += @('/p', $PfxPassword) }
    $signArgs += @(
        (Join-Path $packageDir 'Lumia950XLSensor.sys'),
        (Join-Path $packageDir 'Lumia950XLSensor.cat'))
    & $signtool @signArgs
    if ($LASTEXITCODE -ne 0) { throw "Test signing failed: $LASTEXITCODE" }

    foreach ($signedFile in @(
        (Join-Path $packageDir 'Lumia950XLSensor.sys'),
        (Join-Path $packageDir 'Lumia950XLSensor.cat'))) {
        $signature = Get-AuthenticodeSignature -LiteralPath $signedFile
        if ($null -eq $signature.SignerCertificate -or
            $signature.Status -in @('NotSigned', 'HashMismatch', 'Incompatible', 'NotSupportedFileFormat')) {
            throw "Signature validation failed for $signedFile : $($signature.Status)"
        }
        if ($signature.Status -notin @('Valid', 'UnknownError')) {
            throw "Unexpected signature status for $signedFile : $($signature.Status)"
        }
    }
}

$manifest = Get-ChildItem -LiteralPath $packageDir -File | Sort-Object Name | ForEach-Object {
    [PSCustomObject]@{ Name = $_.Name; Bytes = $_.Length; SHA256 = (Get-FileHash $_.FullName -Algorithm SHA256).Hash }
}
$manifest | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $packageDir 'manifest.json') -Encoding UTF8

& python (Join-Path $projectDir 'tests\verify_sensor_package.py') $packageDir
if ($LASTEXITCODE -ne 0) { throw 'Static sensor-package verification failed.' }

Write-Host "Stage 2 sensor package completed: $packageDir"
Write-Host 'v0.5.4b Phase 1: W10M sensor-mode switch - the cmd 0x3C SET runs FindSensorMode + the frame-rate configuration (modes.c, FUN_004049a4/FUN_0040ae9c/FUN_00407544/FUN_0040c5b0/FUN_004128cc/FUN_00407bc8/FUN_00403a10) on the DCC 1-17 table (interim RAW10 only, NOT W10M); stream start writes the selected DCC block + 0x0342/0x0340, CSI settle per mode, cmd 0x11/0x15/0x16/0x0E per mode; no usable request = v0.5.4a1 fixed mode 4 - V054B_MODE_SWITCH_PLAN.md 4, SENSOR_MODE_SELECTION.md 11.9'
Write-Host 'v0.5.4a1: sensor cmd 0x16 outside an AVS session (boot detection) answers +0x2C/+0x30 = max still size 5344x3008 (crop size of the configured state), rest zero - the ARM64 AVS clamps the still pin to it (FUN_1401eb340; zeros gave a 0x0 still pin and the snapshot CAMIF divide-by-zero); ARM64 adaptation, NOT W10M (W10M AVS FUN_004b22bc has no clamp); in-session v0.4.20 gate unchanged - SENSOR_MODE_SELECTION.md 11.6'
Write-Host 'v0.5.4a: READ-ONLY SMIA++ static information at boot detection - W10M read_static_information register set (FUN_0040f1a8/FUN_0040f93c: clock limits 0x1120-0x1177, frame/line limits 0x1140-0x114B, binned 0x1700-0x1709, address/output limits 0x1180-0x118F, 0x1B04, 0x1A00) + data-format descriptors 0x00C0-0x00FF published under Detection; no streaming change - SENSOR_MODE_SELECTION.md'
Write-Host 'v0.5.3: image orientation per W10M - SMIA++ 0x0101 = 3 (mirror+flip) at session start from Parameters\FlipMirror (absent = 1, W10M camcalibration.inf RFC value; FUN_00408528/FUN_00407554/FUN_00411064), cmd 0x14 Bayer format from the W10M FUN_00406b20 table (map[pixel_order ^ 0x0101]) - CAMERA_ORIENTATION.md'
Write-Host 'v0.5.3: flash LED off during camera sessions - session power-up skips platform GPIO indices 6/7 (W10M qccamflash8994/qccamflashtertiary8994 flash pins; Parameters\SessionGpioMask overrides, default 0x33F); boot detection sweep unchanged'
Write-Host 'v0.5.2: sensor cmd 0x0E (future sensor resolution) served FROM OPEN, no longer gated on the 0x3C SET (W10M FUN_004038a8 reads the mode table its open fills; CAECBracketing::Config needs vt pix clk +0x20 / line length +0x0C at AEC init) - AEC_SENSOR_CONFIG_CHECK.md'
Write-Host 'v0.5.1: sensor cmd 0x12 answered with the W10M open-state block (0x24 B {1,0,0.0f x3,0...}; CAECProperty::SetSensorInformationForPreview LINE 353 -> AEC op_mode) + cmd 0x15 +0x0C/+0x10 = W10M vt/op pixel clocks 460687500/460800000 (AEC PClk) - CPP_TEMPORAL_BF_AEC_SENSORINFO.md section 2'
Write-Host 'v0.5.0: AVS cmd 0x02/0x03 real streaming - CSID0/CSIPHY0 programmed per W10M (CSI_RECEIVER_REGISTER_SPEC.md: CSID 0x43203/0x1000F/CID0 DT 0x2B, CSIPHY settle 21, lanes 0x3F), sensor IDLE+mode+unpause, session power held open..close'
Write-Host 'v0.4.23: cmd 0x0E future sensor resolution (W10M current-mode record: out 2672x1504, scale 2.0, frame/line length, vt pix clk, interval; gated on 0x3C SET) - zoom/FOV crop; v0.4.22: cmd 0x1A answered with W10M open-state zeros (0x18 B; ConfigureChannelGain); v0.4.21: cmd 0x16 tail corrected for the ARM64 layout (scale 2.0f at +0x34/+0x38 = rolloff, sensor crop ratio 0 at +0x3C/+0x40); v0.4.20: cmd 0x15/0x16 answer W10M open-state zeros until the session first cmd 0x3C SET (ARM64 ConfigResolution), reset at cmd 0x00 open (v0.4.19 served them from boot: still pin 4160x3120, Camera app hang); v0.4.19 canned sensor cmd 0x16 +0x20..+0x40 (output 2672x1504, crop 5344x3008 = VFE output clamp, scale 2.0/2.0; fixes the CAMIF divide-by-zero) + cmd 0x15 frame interval (configured stream); v0.4.18 canned sensor cmd 0x10 {3 MIPI, CSID 0} (ConfigureOperation) + cmd 0x17 W10M CAMIF sync {1,1,2,2} + cmd 0x16 W10M CAMIF window from the sensor SMIA++ frame-format descriptors (NEW READ-ONLY CCI read of 0x0040/0x0041/descriptors at detection, port of W10M FUN_004107d8) + pixel csiDT 3; v0.4.17 canned sensor cmd 0x11 per-channel CSI table (one PIXEL record: CSID 0, CID 0, data rate = DCC mode link bit rate / bpp = VFE PIX interface frequency, mode width/height) + v0.4.16 canned sensor cmd 0x3C preview request (GET 0x28 zero bytes, SET accepted+recorded) + user-approved WRITE powers the FD domain (fd_gdsc un-collapse + fd_ahb/axi/core/uar CLK_ENABLE) once at the first AVS sensor open, before AVS enables MMU6 (FD SMMU), left on until reboot; + READ-ONLY FD-domain (fd_gdsc + 4 FD CBCRs + FD RCG, powers MMU6) at boot and on every AVS call + one-shot READ-ONLY MMU1 (camera SMMU) probe at boot behind the VFE-domain gate + VFE-domain state on every AVS call + crash-proof (flushed) telemetry; AVS contract probe + W10M CHROMATIX TABLES for cmds 0x09/0x06/0x08/0x4D (byte-exact, hash-verified, canned) + W10M CSI CLOCK-MUX at sensor open/close (platform 0x23201B + 0x232027 {0,0} / 0x23202B {0} + 0x23201F; the platform driver writes the mux) + READ-ONLY CAMSS-top mux sampling (one-shot armed, canned replies; v0.4.10 write test retired; flush race fixed) + ISP clock activation (IOCTL 0x232007) + READ-ONLY camera clock (29 CBCR/GDSC) + ISPIF status/reset-cmd sampling from AVS sensor open through the reset wait + v0.3.0 stream test: writes rear-sensor registers from 0AEACA05.dcc behind an identity gate; no capture, no hardware result claimed.'
Write-Host 'The package embeds proprietary module data: do not redistribute.'
