# Shared helpers for the patched-AVS scripts (Windows PowerShell 5.1, on the phone).
$ErrorActionPreference = 'Stop'
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path
$Manifest = Get-Content -Raw -Path (Join-Path $Here 'manifest.json') | ConvertFrom-Json
$Devcon = 'C:\Data\Lumia950XLSensor-Stage2\tools\devcon.exe'
$HwId = 'VIDEO\QCOM_AVStream_8994'
# On this phone the device enumerates as DISPLAY\QCOM_AVSTREAM_8994\3&24FD9F5C&0&UID32768 (2026-12-02), with
# VIDEO\QCOM_AVStream_8994 among its hardware IDs. Select it by service and hardware ID, not by instance path.
$ServiceName = 'QCCamAvs'
$ServiceKey = 'HKLM:\SYSTEM\CurrentControlSet\Services\QCCamAvs'
$InfName = 'qccamavs.wp638994.inf'
$RollbackFile = Join-Path $Here 'rollback.json'
$PackageVersion = ($Manifest.driver_ver -split ',')[-1].Trim()
# Signed binaries of earlier patched packages (same code patch). Lets Install-AvsPatch.ps1 upgrade over them.
$PreviousPatchedSha256 = @($Manifest.previous_patched_signed_sys_sha256 | Where-Object { $_ })
$CppBypassKeys = @('HKLM:\SOFTWARE\Qualcomm\Camera', 'HKLM:\SYSTEM\CurrentControlSet\Control\Qualcomm\Camera')

function Write-Status([string]$Text) { Write-Host ('[avs-patch] ' + $Text) }

function Get-AvsImagePath {
    $p = (Get-ItemProperty -Path $ServiceKey).ImagePath
    if ($p -match '^\\SystemRoot\\') { $p = $p -replace '^\\SystemRoot', $env:SystemRoot }
    elseif ($p -notmatch '^[A-Za-z]:\\') { $p = Join-Path $env:SystemRoot $p }
    return $p
}

function Get-FileSha256([string]$Path) { return (Get-FileHash -Algorithm SHA256 -LiteralPath $Path).Hash }

function Get-AvsState {
    $img = Get-AvsImagePath
    $hash = Get-FileSha256 $img
    $which = 'UNKNOWN build'
    if ($hash -eq $Manifest.original_sys_sha256) { $which = 'ORIGINAL WOA build (CPP temporal denoise enabled when the CPP reports it)' }
    elseif ($hash -eq $Manifest.patched_signed_sys_sha256) { $which = 'PATCHED build (CPP temporal denoise always off)' }
    elseif ($PreviousPatchedSha256 -contains $hash) { $which = 'PATCHED build of an earlier package (CPP temporal denoise always off)' }
    $devs = @(Get-PnpDevice -ErrorAction SilentlyContinue | Where-Object { $_.Service -eq $ServiceName -and $_.HardwareID -contains $HwId })
    if ($devs.Count -gt 1) { throw "More than one $ServiceName device: $($devs.InstanceId -join ', ')" }
    $dev = $devs | Select-Object -First 1
    $drvVer = ''; $drvInf = ''
    if ($dev) {
        $drvVer = (Get-PnpDeviceProperty -InstanceId $dev.InstanceId -KeyName DEVPKEY_Device_DriverVersion -ErrorAction SilentlyContinue).Data
        $drvInf = (Get-PnpDeviceProperty -InstanceId $dev.InstanceId -KeyName DEVPKEY_Device_DriverInfPath -ErrorAction SilentlyContinue).Data
    }
    return [PSCustomObject]@{ ImagePath = $img; Sha256 = $hash; Build = $which;
        Status = $(if ($dev) { $dev.Status } else { 'absent' }); InstanceId = $(if ($dev) { $dev.InstanceId } else { '' });
        DriverVersion = $drvVer; DriverInf = $drvInf }
}

# EnableCppByPass = 1 bypasses the whole CPP, so the patch has no visible effect while it is set.
function Get-CppBypassValues {
    foreach ($k in $CppBypassKeys) {
        $v = $null
        if (Test-Path $k) { $v = (Get-ItemProperty -Path $k -ErrorAction SilentlyContinue).EnableCppByPass }
        [PSCustomObject]@{ Key = $k; EnableCppByPass = $(if ($null -eq $v) { 'not set' } else { $v }) }
    }
}

function Assert-Admin {
    $pr = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
    if (-not $pr.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Run elevated (administrator).' }
}
