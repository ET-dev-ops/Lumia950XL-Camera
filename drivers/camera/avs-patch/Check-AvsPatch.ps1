# Read-only: which qccamavs8994.sys the QCCamAvs service loads, the AVS device state, and EnableCppByPass.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Check-AvsPatch.ps1
. (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'AvsPatch-Common.ps1')
$s = Get-AvsState
Write-Status ("QCCamAvs ImagePath: {0}" -f $s.ImagePath)
Write-Status ("SHA-256: {0} = {1}" -f $s.Sha256, $s.Build)
Write-Status ("Device {0}: {1}" -f $s.InstanceId, $s.Status)
Write-Status ("Active driver: {0} version {1} (this package: {2})" -f $s.DriverInf, $s.DriverVersion, $PackageVersion)
foreach ($b in Get-CppBypassValues) { Write-Status ("{0}\EnableCppByPass: {1}" -f $b.Key, $b.EnableCppByPass) }
if (Test-Path $RollbackFile) { Write-Status ("Rollback record: " + (Get-Content -Raw $RollbackFile).Trim()) }
