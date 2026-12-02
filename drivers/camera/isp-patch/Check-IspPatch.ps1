# Read-only: which qccamisp8994.sys the qcISP service loads, and the ISP device state.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Check-IspPatch.ps1
. (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'IspPatch-Common.ps1')
$s = Get-IspState
Write-Status ("qcISP ImagePath: {0}" -f $s.ImagePath)
Write-Status ("SHA-256: {0} = {1}" -f $s.Sha256, $s.Build)
Write-Status ("Device {0}: {1}" -f $s.InstanceId, $s.Status)
if (Test-Path $RollbackFile) { Write-Status ("Rollback record: " + (Get-Content -Raw $RollbackFile).Trim()) }
