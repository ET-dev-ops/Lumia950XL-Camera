# Switch the AVS device back to the original WOA package recorded by Install-AvsPatch.ps1. Elevated.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Rollback-AvsPatch.ps1
# The original INF has no Reboot directive, so devcon may restart the camera device right away; if it cannot,
# it asks for a reboot. Reboot afterwards in any case. The patched package stays in the DriverStore (harmless);
# remove it with 'pnputil /delete-driver oemNN.inf' once the original is active again.
. (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'AvsPatch-Common.ps1')
Assert-Admin
if (-not (Test-Path $RollbackFile)) { throw "No rollback record ($RollbackFile)." }
$rb = Get-Content -Raw $RollbackFile | ConvertFrom-Json
if (-not (Test-Path $rb.original_inf)) { throw "Original INF missing: $($rb.original_inf)" }
Write-Status "devcon updateni $($rb.original_inf) $HwId"
& $Devcon updateni $rb.original_inf $HwId
Write-Status "devcon exit code $LASTEXITCODE. Reboot, then Check-AvsPatch.ps1 should report the ORIGINAL build."
