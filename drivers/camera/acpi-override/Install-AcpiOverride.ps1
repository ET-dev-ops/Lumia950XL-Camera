# Install the VFE0 component-3 DSDT override into the registry. Elevated Windows PowerShell 5.1.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Install-AcpiOverride.ps1
# Takes effect at the next boot. Does NOT reboot. Undo: Uninstall-AcpiOverride.ps1, or offline (README.md).
. (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'AcpiOverride-Common.ps1')

$principal = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Run elevated (administrator).' }

# Preflight: every condition the build assumed.
$ts, $opts = Test-TestSigning
if (-not $ts) { throw "TESTSIGNING is not in SystemStartOptions ('$opts'); acpi.sys would ignore the override." }
$live = Get-LiveDsdt
if ($null -eq $live) { throw "Cannot read the live DSDT ($LiveDsdtKey)." }
$liveHash = Get-Sha256Hex $live
if ($liveHash -ne $Manifest.source_sha256) {
    throw "Live DSDT SHA-256 $liveHash is not the firmware table the override was built from ($($Manifest.source_sha256))."
}
if (Test-Path $OverrideRoot) { throw "An ACPI DSDT override key already exists ($OverrideRoot). Inspect it first." }

$reg = Join-Path $Here 'Lumia950XL-VFE0-DSDT-Override.reg'
Write-Status "Importing $reg"
& reg.exe import $reg
if ($LASTEXITCODE -ne 0) { throw "reg import failed ($LASTEXITCODE)" }

# Read back and verify byte-for-byte by replaying acpi.sys's record handling.
$ov = Get-OverrideValues
if ($null -eq $ov -or $ov.Action -ne 0 -or $ov.Values.Count -ne $Manifest.registry_values) {
    throw 'Override key incomplete after import.'
}
$hdr = New-Object byte[] 0x24
[Array]::Copy($live, $hdr, 0x24)
[BitConverter]::GetBytes([uint32]0x24).CopyTo($hdr, 4)
$tbl = Expand-OverrideRecords $hdr $ov.Values
$h = Get-Sha256Hex $tbl
if ($h -ne $Manifest.patched_sha256 -or $tbl.Length -ne $Manifest.patched_length) {
    throw "Registry content expands to $h ($($tbl.Length) bytes), expected $($Manifest.patched_sha256). Run Uninstall-AcpiOverride.ps1."
}
Write-Status "Installed and verified: $($ov.Values.Count) values expand to the patched DSDT ($h)."
Write-Status 'Reboot to apply. After boot, Check-AcpiOverride.ps1 should report the PATCHED live DSDT.'
