# Shared helpers for the patched-ISP scripts (Windows PowerShell 5.1, on the phone).
$ErrorActionPreference = 'Stop'
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path
$Manifest = Get-Content -Raw -Path (Join-Path $Here 'manifest.json') | ConvertFrom-Json
$Devcon = 'C:\Data\Lumia950XLSensor-Stage2\tools\devcon.exe'
$HwId = 'ACPI\QCOM2432'
$ServiceKey = 'HKLM:\SYSTEM\CurrentControlSet\Services\qcISP'
$RollbackFile = Join-Path $Here 'rollback.json'

function Write-Status([string]$Text) { Write-Host ('[isp-patch] ' + $Text) }

function Get-IspImagePath {
    $p = (Get-ItemProperty -Path $ServiceKey).ImagePath
    if ($p -match '^\\SystemRoot\\') { $p = $p -replace '^\\SystemRoot', $env:SystemRoot }
    elseif ($p -notmatch '^[A-Za-z]:\\') { $p = Join-Path $env:SystemRoot $p }
    return $p
}

function Get-FileSha256([string]$Path) { return (Get-FileHash -Algorithm SHA256 -LiteralPath $Path).Hash }

function Get-IspState {
    $img = Get-IspImagePath
    $hash = Get-FileSha256 $img
    $which = 'UNKNOWN build'
    if ($hash -eq $Manifest.original_sys_sha256) { $which = 'ORIGINAL WOA build (debug dump faults on ARM64)' }
    elseif ($hash -eq $Manifest.patched_signed_sys_sha256) { $which = 'PATCHED build (dump -> ret)' }
    $dev = Get-PnpDevice -InstanceId 'ACPI\QCOM2432\*' -ErrorAction SilentlyContinue | Select-Object -First 1
    return [PSCustomObject]@{ ImagePath = $img; Sha256 = $hash; Build = $which;
        Status = $(if ($dev) { $dev.Status } else { 'absent' }); InstanceId = $(if ($dev) { $dev.InstanceId } else { '' }) }
}

function Assert-Admin {
    $pr = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
    if (-not $pr.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Run elevated (administrator).' }
}
