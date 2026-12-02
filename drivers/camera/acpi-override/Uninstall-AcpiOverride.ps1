# Remove the VFE0 DSDT override (only our key; empty parents are removed). Elevated Windows PowerShell 5.1.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Uninstall-AcpiOverride.ps1
# Takes effect at the next boot. Does NOT reboot.
. (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'AcpiOverride-Common.ps1')

$principal = New-Object Security.Principal.WindowsPrincipal([Security.Principal.WindowsIdentity]::GetCurrent())
if (-not $principal.IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) { throw 'Run elevated (administrator).' }

if (Test-Path $OverrideKey) {
    Remove-Item -Path $OverrideKey -Recurse -Force
    Write-Status "Removed $OverrideKey"
} else {
    Write-Status 'Override key not present.'
}
foreach ($k in @('HKLM:\SYSTEM\CurrentControlSet\Services\ACPI\Parameters\DSDT\QCOMM_\MSM8994_',
                 'HKLM:\SYSTEM\CurrentControlSet\Services\ACPI\Parameters\DSDT\QCOMM_',
                 $OverrideRoot)) {
    if ((Test-Path $k) -and -not (Get-ChildItem -Path $k) -and -not ((Get-Item -Path $k).Property)) {
        Remove-Item -Path $k -Force
        Write-Status "Removed empty $k"
    }
}
Write-Status 'Reboot to return to the firmware DSDT.'
