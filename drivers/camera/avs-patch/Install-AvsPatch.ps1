# Install the patched (test-signed) qccamavs8994 package over the WOA AVS driver. Elevated PowerShell.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Install-AvsPatch.ps1
# The package INF carries a Reboot directive, so the device switch takes effect at the next boot. Does NOT reboot.
# Does NOT touch EnableCppByPass (it only warns): remove that value separately if the CPP path is to be tested.
# Undo: Rollback-AvsPatch.ps1 (switches the device back to the original DriverStore package).
. (Join-Path (Split-Path -Parent $MyInvocation.MyCommand.Path) 'AvsPatch-Common.ps1')
Assert-Admin

$before = Get-AvsState
Write-Status ("Before: {0} ({1})" -f $before.Build, $before.ImagePath)
Write-Status ("Active driver: {0} version {1}; this package: {2}" -f $before.DriverInf, $before.DriverVersion, $PackageVersion)
$upgrade = $false
if ($before.Build -like 'PATCHED*') {
    if ($before.DriverVersion -eq $PackageVersion) { Write-Status 'This patched package is already active. Nothing to do.'; return }
    # An earlier patched package is active (e.g. 1.0.0.1 without the profile key fix). Keep the rollback record
    # written when the original WOA package was replaced: the current ImagePath is no longer the original.
    if (-not (Test-Path $RollbackFile)) {
        throw "An earlier patched package (driver $($before.DriverVersion)) is active, but $RollbackFile is missing. Copy rollback.json from the earlier package folder next to this script first."
    }
    $upgrade = $true
    Write-Status ("Upgrading patched package {0} -> {1}; keeping rollback record {2}" -f $before.DriverVersion, $PackageVersion, $RollbackFile)
}
elseif ($before.Build -notlike 'ORIGINAL*') { throw "Loaded AVS binary is not the analysed WOA build ($($before.Sha256)); not installing." }
if (-not $before.InstanceId) { throw "No $ServiceName device with hardware ID $HwId found." }
if (-not (Test-Path $Devcon)) { throw "devcon not found at $Devcon" }

# Test certificate must already be trusted (installed by the sensor package installer).
$cer = New-Object System.Security.Cryptography.X509Certificates.X509Certificate2 (Join-Path $Here 'Lumia950XLCamera-Test.cer')
foreach ($store in 'Root', 'TrustedPublisher') {
    if (-not (Get-ChildItem "Cert:\LocalMachine\$store" | Where-Object Thumbprint -eq $cer.Thumbprint)) {
        throw "Test certificate $($cer.Thumbprint) is not in LocalMachine\$store."
    }
}

# Rollback record: the original package INF next to the currently loaded binary (first install only).
if (-not $upgrade) {
    $origInf = Join-Path (Split-Path -Parent (Split-Path -Parent $before.ImagePath)) $InfName
    if (-not (Test-Path $origInf)) { throw "Original INF not found at $origInf" }
    @{ original_inf = $origInf; original_image = $before.ImagePath; original_sha256 = $before.Sha256;
       instance_id = $before.InstanceId; saved = (Get-Date).ToString('s') } | ConvertTo-Json | Set-Content -Path $RollbackFile -Encoding UTF8
    Write-Status "Rollback record written: $RollbackFile"
}
else {
    $rb = Get-Content -Raw $RollbackFile | ConvertFrom-Json
    if ($rb.original_sha256 -ne $Manifest.original_sys_sha256 -or -not (Test-Path $rb.original_inf)) {
        throw "Rollback record does not point to the original WOA package: $($rb.original_inf)"
    }
    Write-Status "Rollback record kept: original INF $($rb.original_inf)"
}

$inf = Join-Path $Here $InfName
Write-Status "pnputil /add-driver $inf"
& pnputil.exe /add-driver $inf
Write-Status "pnputil exit code $LASTEXITCODE (3010 = reboot required)"
Write-Status "devcon updateni $inf $HwId"
& $Devcon updateni $inf $HwId
Write-Status "devcon exit code $LASTEXITCODE (1 can mean reboot required)"
& $Devcon drivernodes "@$($before.InstanceId)" | Select-String -Pattern 'Inf file|Driver version|Driver date'
foreach ($b in Get-CppBypassValues) {
    if ($b.EnableCppByPass -ne 'not set') {
        Write-Status ("WARNING: {0}\EnableCppByPass = {1}. The CPP is bypassed while it is set; the patch only matters with it removed." -f $b.Key, $b.EnableCppByPass)
    }
}
Write-Status 'Reboot to load the patched AVS. Then run Check-AvsPatch.ps1 (expect PATCHED build).'
