# Install the patched (test-signed) qccamisp8994 package over the WOA ISP driver. Elevated PowerShell.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Install-IspPatch.ps1
# Needs a reboot afterwards (the INF has a Reboot directive). Does NOT reboot.
# Undo: Rollback-IspPatch.ps1 (switches the device back to the original DriverStore package).
. (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'IspPatch-Common.ps1')
Assert-Admin

$before = Get-IspState
Write-Status ("Before: {0} ({1})" -f $before.Build, $before.ImagePath)
if ($before.Build -like 'PATCHED*') { Write-Status 'Patched build already active. Nothing to do.'; return }
if ($before.Build -notlike 'ORIGINAL*') { throw "Loaded ISP binary is not the analysed WOA build ($($before.Sha256)); not installing." }
if (-not (Test-Path $Devcon)) { throw "devcon not found at $Devcon" }

# Test certificate must already be trusted (installed by the sensor package installer).
$cer = New-Object System.Security.Cryptography.X509Certificates.X509Certificate2 (Join-Path $Here 'Lumia950XLCamera-Test.cer')
foreach ($store in 'Root', 'TrustedPublisher') {
    if (-not (Get-ChildItem "Cert:\LocalMachine\$store" | Where-Object Thumbprint -eq $cer.Thumbprint)) {
        throw "Test certificate $($cer.Thumbprint) is not in LocalMachine\$store."
    }
}

# Rollback record: the original package INF next to the currently loaded binary.
$origInf = Join-Path (Split-Path -Parent (Split-Path -Parent $before.ImagePath)) 'qccamisp8994.inf'
if (-not (Test-Path $origInf)) { throw "Original INF not found at $origInf" }
@{ original_inf = $origInf; original_image = $before.ImagePath; original_sha256 = $before.Sha256;
   saved = (Get-Date).ToString('s') } | ConvertTo-Json | Set-Content -Path $RollbackFile -Encoding UTF8
Write-Status "Rollback record written: $RollbackFile"

$inf = Join-Path $Here 'qccamisp8994.inf'
Write-Status "pnputil /add-driver $inf"
& pnputil.exe /add-driver $inf
Write-Status "pnputil exit code $LASTEXITCODE (3010 = reboot required)"
Write-Status "devcon updateni $inf $HwId"
& $Devcon updateni $inf $HwId
Write-Status "devcon exit code $LASTEXITCODE"
& $Devcon drivernodes "@$($before.InstanceId)" | Select-String -Pattern 'Inf file|Driver version|Driver date'
Write-Status 'Reboot to load the patched ISP. Then run Check-IspPatch.ps1 (expect PATCHED build).'
