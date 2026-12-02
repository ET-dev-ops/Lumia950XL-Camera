# Shared helpers for the Lumia 950 XL VFE0 DSDT override scripts (Windows PowerShell 5.1).
# Dot-source from Install-/Uninstall-/Check-AcpiOverride.ps1. Reads manifest.json in the same folder.

$ErrorActionPreference = 'Stop'
$Here = Split-Path -Parent $MyInvocation.MyCommand.Path
$Manifest = Get-Content -Raw -Path (Join-Path $Here 'manifest.json') | ConvertFrom-Json

$OverrideRoot = 'HKLM:\SYSTEM\CurrentControlSet\Services\ACPI\Parameters\DSDT'
$OverrideKey  = 'HKLM:\SYSTEM\CurrentControlSet\Services\ACPI\Parameters\DSDT\QCOMM_\MSM8994_\00000003'
$LiveDsdtKey  = 'HKLM:\HARDWARE\ACPI\DSDT\QCOMM_\MSM8994_\00000003'

function Get-Sha256Hex([byte[]]$Bytes) {
    $sha = [System.Security.Cryptography.SHA256]::Create()
    try { return (($sha.ComputeHash($Bytes) | ForEach-Object { $_.ToString('X2') }) -join '') }
    finally { $sha.Dispose() }
}

function Get-LiveDsdt {
    $p = Get-ItemProperty -Path $LiveDsdtKey -ErrorAction SilentlyContinue
    if ($null -eq $p) { return $null }
    return [byte[]]$p.'00000000'
}

function Test-TestSigning {
    $opts = (Get-ItemProperty 'HKLM:\SYSTEM\CurrentControlSet\Control').SystemStartOptions
    # acpi.sys FUN_1c00b88c8: TESTSIGNING as a whole word in SystemStartOptions.
    return [bool]($opts -match '(^|\s)TESTSIGNING(\s|$)'), $opts
}

function Get-OverrideValues {
    if (-not (Test-Path $OverrideKey)) { return $null }
    $p = Get-ItemProperty -Path $OverrideKey
    $vals = @()
    for ($i = 0; ; $i++) {
        $name = '{0:x8}' -f $i
        $v = $p.$name
        if ($null -eq $v) { break }
        $vals += , ([byte[]]$v)
    }
    return @{ Action = $p.Action; Values = $vals }
}

function Expand-OverrideRecords([byte[]]$HeaderOnly, $Values) {
    # Model of acpi.sys 22000 FUN_1c00ab158 applied to the 0x24-byte header copy (see gen_acpi_override.py).
    $tbl = [byte[]]$HeaderOnly.Clone()
    $alloc = [BitConverter]::ToUInt32($tbl, 4)
    foreach ($v in $Values) {
        $off = 0
        while ($off -lt $v.Length) {
            $o = [BitConverter]::ToUInt32($v, $off)
            $ln = [BitConverter]::ToUInt32($v, $off + 4)
            $hdrLen = [BitConverter]::ToUInt32($tbl, 4)
            if ($ln -eq 0) {
                if ($o -ne $hdrLen) {
                    $new = New-Object byte[] $o
                    [Array]::Copy($tbl, $new, [Math]::Min($o, $hdrLen))
                    $tbl = $new; $alloc = $o
                }
            } else {
                $end = $o + $ln
                if ($alloc -lt $end) {
                    if ($hdrLen -gt $end) { throw "record layout would overrun acpi.sys grow path" }
                    $new = New-Object byte[] $end
                    [Array]::Copy($tbl, $new, $hdrLen)
                    $tbl = $new; $alloc = $end
                }
                [Array]::Copy($v, $off + 8, $tbl, $o, $ln)
            }
            $off += 8 + $ln
        }
    }
    return , $tbl
}

function Write-Status([string]$Text) { Write-Host ('[acpi-override] ' + $Text) }
