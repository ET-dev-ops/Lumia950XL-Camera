# Read-only status of the VFE0 DSDT override. Changes nothing.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Check-AcpiOverride.ps1
. (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'AcpiOverride-Common.ps1')

$ts, $opts = Test-TestSigning
Write-Status ("SystemStartOptions: '{0}'" -f $opts)
Write-Status ("TESTSIGNING (required by acpi.sys for overrides): {0}" -f $ts)

$live = Get-LiveDsdt
if ($null -eq $live) {
    Write-Status 'Live DSDT: not readable'
} else {
    $h = Get-Sha256Hex $live
    $which = 'UNKNOWN'
    if ($h -eq $Manifest.source_sha256) { $which = 'ORIGINAL firmware DSDT (3 VFE0 components)' }
    elseif ($h -eq $Manifest.patched_sha256) { $which = 'PATCHED DSDT (VFE0 component 3 present) - override ACTIVE' }
    Write-Status ("Live DSDT: {0} bytes, SHA-256 {1} = {2}" -f $live.Length, $h, $which)
}

$ov = Get-OverrideValues
if ($null -eq $ov) {
    Write-Status 'Override key: absent'
} else {
    $hdr = New-Object byte[] 0x24
    if ($null -ne $live) { [Array]::Copy($live, $hdr, 0x24) }
    [BitConverter]::GetBytes([uint32]0x24).CopyTo($hdr, 4)
    $tbl = Expand-OverrideRecords $hdr $ov.Values
    $h = Get-Sha256Hex $tbl
    Write-Status ("Override key: present, Action={0}, {1} values, expands to {2} bytes, SHA-256 {3} ({4})" -f `
        $ov.Action, $ov.Values.Count, $tbl.Length, $h, $(if ($h -eq $Manifest.patched_sha256) { 'matches build' } else { 'DOES NOT match build' }))
}
if (Test-Path $OverrideRoot) {
    Get-ChildItem -Path $OverrideRoot -Recurse | ForEach-Object { Write-Status ('  key: ' + $_.Name) }
}
