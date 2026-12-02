[CmdletBinding()]
param(
    [string]$DriverDate = '12/02/2026',   # Inf2Cat rejects dates after the current UTC date
    [string]$DriverVersion = '1.0.0.2'
)
# Build the test-signed, patched WOA AVS package (qccamavs8994: CPP temporal denoise always reported unsupported;
# INF: Reboot directive and camera profile subkey names that match OEMCameraProfiles).
# Output: drivers/camera/build/avs-patch/package (modified Qualcomm binary: test use only, never redistribute).

$ErrorActionPreference = 'Stop'
$projectDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$kitBin = 'C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0'
$stampinf = Join-Path $kitBin 'x64\stampinf.exe'
$inf2cat = Join-Path $kitBin 'x86\Inf2Cat.exe'
$signtool = Join-Path $kitBin 'x64\signtool.exe'
foreach ($tool in @($stampinf, $inf2cat, $signtool)) {
    if (-not (Test-Path -LiteralPath $tool)) { throw "Required tool not found: $tool" }
}
$signDir = Join-Path $projectDir 'build\signing'
$pfx = Join-Path $signDir 'Lumia950XLCamera-Test.pfx'
$cer = Join-Path $signDir 'Lumia950XLCamera-Test.cer'
$pwFile = Join-Path $signDir 'pfx-password.txt'
foreach ($f in @($pfx, $cer, $pwFile)) { if (-not (Test-Path -LiteralPath $f)) { throw "Signing input missing: $f" } }

& python -I (Join-Path $projectDir 'tools\gen_avs_patch.py')
if ($LASTEXITCODE -ne 0) { throw 'gen_avs_patch.py failed' }

$outDir = Join-Path $projectDir 'build\avs-patch'
$pkg = Join-Path $outDir 'package'
$inf = Join-Path $pkg 'qccamavs.wp638994.inf'
$sys = Join-Path $pkg 'arm64\qccamavs8994.sys'
$cat = Join-Path $pkg 'qccamavs8994.arm64.cat'
$unsignedSha = (Get-FileHash -Algorithm SHA256 -LiteralPath $sys).Hash
Copy-Item -LiteralPath $sys -Destination (Join-Path $outDir 'qccamavs8994.patched-unsigned.sys') -Force

& $stampinf -f $inf -d $DriverDate -v $DriverVersion
if ($LASTEXITCODE -ne 0) { throw "stampinf failed: $LASTEXITCODE" }
Copy-Item -LiteralPath $cer -Destination $pkg

& $inf2cat /driver:$pkg /os:10_GE_ARM64 /verbose
if ($LASTEXITCODE -ne 0) { throw "Inf2Cat failed: $LASTEXITCODE" }
if (-not (Test-Path -LiteralPath $cat)) { throw "Catalog not produced: $cat" }

$pw = (Get-Content -LiteralPath $pwFile -Raw).Trim()
& $signtool sign /v /fd SHA256 /f $pfx /p $pw $sys $cat
if ($LASTEXITCODE -ne 0) { throw "Test signing failed: $LASTEXITCODE" }
Remove-Variable pw

foreach ($signedFile in @($sys, $cat)) {
    $signature = Get-AuthenticodeSignature -LiteralPath $signedFile
    if ($null -eq $signature.SignerCertificate -or
        $signature.Status -in @('NotSigned', 'HashMismatch', 'Incompatible', 'NotSupportedFileFormat')) {
        throw "Signature validation failed for $signedFile : $($signature.Status)"
    }
    if ($signature.Status -notin @('Valid', 'UnknownError')) {
        throw "Unexpected signature status for $signedFile : $($signature.Status)"
    }
    Write-Host ("Signed: {0} by {1} ({2})" -f (Split-Path -Leaf $signedFile), $signature.SignerCertificate.Subject, $signature.Status)
}

foreach ($f in Get-ChildItem -LiteralPath (Join-Path $projectDir 'avs-patch') -File) {
    Copy-Item -LiteralPath $f.FullName -Destination $pkg -Force
}

$record = Get-Content -Raw -LiteralPath (Join-Path $outDir 'patch-record.json') | ConvertFrom-Json
$files = Get-ChildItem -LiteralPath $pkg -File -Recurse | Sort-Object FullName | ForEach-Object {
    [PSCustomObject]@{ Name = $_.FullName.Substring($pkg.Length + 1); Bytes = $_.Length;
        SHA256 = (Get-FileHash $_.FullName -Algorithm SHA256).Hash }
}
[PSCustomObject]@{
    original_sys_sha256 = $record.source_sys_sha256
    patched_unsigned_sys_sha256 = $unsignedSha
    patched_signed_sys_sha256 = (Get-FileHash -Algorithm SHA256 -LiteralPath $sys).Hash
    driver_ver = "$DriverDate, $DriverVersion"
    patch = $record.patch
    inf_change = $record.inf_change
    profile_keys_renamed = $record.profile_keys_renamed
    # Signed binaries of earlier packages with the same code patch (1.0.0.1, 2026-12-02), for Install-AvsPatch.ps1.
    previous_patched_signed_sys_sha256 = @('076511ABD97CE1BDC32B6DE2AABE2C8939D88D2B4E1644DBAEE097C45A2B6F3F')
    files = $files
} | ConvertTo-Json -Depth 4 | Set-Content -LiteralPath (Join-Path $pkg 'manifest.json') -Encoding UTF8

& python -I (Join-Path $projectDir 'tests\verify_avs_patch.py') $outDir
if ($LASTEXITCODE -ne 0) { throw 'AVS patch verification failed.' }
Write-Host "PASS: patched AVS package built in $pkg"
