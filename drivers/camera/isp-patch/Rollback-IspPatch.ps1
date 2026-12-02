# Switch the ISP device back to the original WOA package recorded by Install-IspPatch.ps1. Elevated.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Rollback-IspPatch.ps1
# Needs a reboot afterwards. Does NOT reboot. The patched package stays in the DriverStore (harmless);
# remove it with 'pnputil /delete-driver oemNN.inf' once the original is active again.
. (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'IspPatch-Common.ps1')
Assert-Admin
if (-not (Test-Path $RollbackFile)) { throw "No rollback record ($RollbackFile)." }
$rb = Get-Content -Raw $RollbackFile | ConvertFrom-Json
if (-not (Test-Path $rb.original_inf)) { throw "Original INF missing: $($rb.original_inf)" }
Write-Status "devcon updateni $($rb.original_inf) $HwId"
& $Devcon updateni $rb.original_inf $HwId
Write-Status "devcon exit code $LASTEXITCODE. Reboot, then Check-IspPatch.ps1 should report the ORIGINAL build."
