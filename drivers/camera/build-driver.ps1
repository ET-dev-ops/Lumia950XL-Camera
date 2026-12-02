[CmdletBinding()]
param(
    [ValidateSet('Debug', 'Release')]
    [string]$Configuration = 'Debug',

    [switch]$TestSign,
    [string]$PfxPath,
    [string]$PfxPassword
)

$ErrorActionPreference = 'Stop'
$projectDir = Split-Path -Parent $MyInvocation.MyCommand.Path
$workspace = Split-Path -Parent (Split-Path -Parent $projectDir)
$msbuild = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\MSBuild\Current\Bin\MSBuild.exe'
$dumpbin = 'C:\Program Files (x86)\Microsoft Visual Studio\2022\BuildTools\VC\Tools\MSVC\14.44.35207\bin\Hostx64\arm64\dumpbin.exe'
$kitBin = 'C:\Program Files (x86)\Windows Kits\10\bin\10.0.26100.0'
$stampinf = Join-Path $kitBin 'x64\stampinf.exe'
$inf2cat = Join-Path $kitBin 'x86\Inf2Cat.exe'
$signtool = Join-Path $kitBin 'x64\signtool.exe'

foreach ($tool in @($msbuild, $dumpbin, $stampinf, $inf2cat, $signtool)) {
    if (-not (Test-Path -LiteralPath $tool)) {
        throw "Required tool not found: $tool"
    }
}

$logDir = Join-Path $projectDir 'build\logs'
New-Item -ItemType Directory -Path $logDir -Force | Out-Null
$buildLog = Join-Path $logDir "msbuild-$Configuration-arm64.log"

& $msbuild (Join-Path $projectDir 'Lumia950XLCamera.vcxproj') `
    /m /t:Rebuild /p:Configuration=$Configuration /p:Platform=ARM64 `
    /v:minimal /nologo "/fl1" "/flp1:logfile=$buildLog;verbosity=normal"
if ($LASTEXITCODE -ne 0) {
    throw "ARM64 build failed with exit code $LASTEXITCODE. See $buildLog"
}

$sys = Join-Path $projectDir "build\$Configuration\Lumia950XLCamera.sys"
$pdb = Join-Path $projectDir "build\$Configuration\Lumia950XLCamera.pdb"
$headers = & $dumpbin /headers $sys | Out-String
if ($LASTEXITCODE -ne 0 -or $headers -notmatch 'AA64 machine \(ARM64\)') {
    throw 'The linked driver was not verified as an ARM64 (AA64) PE image.'
}
if ($headers -notmatch 'subsystem \(Native\)') {
    throw 'The linked driver does not have the Native subsystem.'
}

$packageName = "Lumia950XLCamera-Stage1-$Configuration-ARM64"
$packageDir = Join-Path $projectDir "packages\$packageName"
if (Test-Path -LiteralPath $packageDir) {
    Remove-Item -LiteralPath $packageDir -Recurse -Force
}
New-Item -ItemType Directory -Path $packageDir -Force | Out-Null

Copy-Item -LiteralPath $sys -Destination $packageDir
Copy-Item -LiteralPath $pdb -Destination $packageDir
Copy-Item -LiteralPath (Join-Path $projectDir 'inf\Lumia950XLCamera.inf') -Destination $packageDir
Copy-Item -LiteralPath (Join-Path $projectDir 'README.md') -Destination $packageDir
Copy-Item -LiteralPath (Join-Path $workspace 'testing\device\STAGE1_TESTING.md') -Destination (Join-Path $packageDir 'TESTING.md')

$packageInf = Join-Path $packageDir 'Lumia950XLCamera.inf'
& $stampinf -f $packageInf -a arm64 -d '11/28/2026' -v '0.1.0.0'
if ($LASTEXITCODE -ne 0) {
    throw "stampinf failed with exit code $LASTEXITCODE"
}

if ($TestSign) {
    if (-not $PfxPath -or -not (Test-Path -LiteralPath $PfxPath)) {
        throw 'TestSign requires an existing PFX file specified by PfxPath.'
    }
    $publicCertificate = [System.IO.Path]::ChangeExtension($PfxPath, '.cer')
    if (-not (Test-Path -LiteralPath $publicCertificate)) {
        throw "Public certificate not found beside PFX: $publicCertificate"
    }
    Copy-Item -LiteralPath $publicCertificate -Destination $packageDir
}

& $inf2cat /driver:$packageDir /os:10_GE_ARM64 /verbose
if ($LASTEXITCODE -ne 0) {
    throw "Inf2Cat failed with exit code $LASTEXITCODE"
}

if ($TestSign) {
    $signArgs = @('sign', '/v', '/fd', 'SHA256', '/f', $PfxPath)
    if ($PSBoundParameters.ContainsKey('PfxPassword')) {
        $signArgs += @('/p', $PfxPassword)
    }
    $signArgs += @(
        (Join-Path $packageDir 'Lumia950XLCamera.sys'),
        (Join-Path $packageDir 'Lumia950XLCamera.cat'))

    & $signtool @signArgs
    if ($LASTEXITCODE -ne 0) {
        throw "Test signing failed with exit code $LASTEXITCODE"
    }

    $signedFiles = @(
        (Join-Path $packageDir 'Lumia950XLCamera.sys'),
        (Join-Path $packageDir 'Lumia950XLCamera.cat'))
    foreach ($signedFile in $signedFiles) {
        $signature = Get-AuthenticodeSignature -LiteralPath $signedFile
        if ($null -eq $signature.SignerCertificate -or
            $signature.Status -in @('NotSigned', 'HashMismatch', 'Incompatible', 'NotSupportedFileFormat')) {
            throw "Embedded signature validation failed for $signedFile : $($signature.Status)"
        }
        if ($signature.Status -notin @('Valid', 'UnknownError')) {
            throw "Unexpected signature status for $signedFile : $($signature.Status)"
        }
        if ($signature.Status -eq 'UnknownError') {
            Write-Host "Signature is present and intact; the workspace test root is intentionally untrusted on this host: $signedFile"
        }
    }
}

$manifest = Get-ChildItem -LiteralPath $packageDir -File |
    Sort-Object Name |
    ForEach-Object {
        $hash = Get-FileHash -LiteralPath $_.FullName -Algorithm SHA256
        [PSCustomObject]@{
            Name = $_.Name
            Bytes = $_.Length
            SHA256 = $hash.Hash
        }
    }
$manifest | ConvertTo-Json | Set-Content -LiteralPath (Join-Path $packageDir 'manifest.json') -Encoding UTF8

& python (Join-Path $projectDir 'tests\verify_package.py') $packageDir
if ($LASTEXITCODE -ne 0) {
    throw "Static package verification failed with exit code $LASTEXITCODE"
}

Write-Host "Build and unsigned/test-signed package completed: $packageDir"
Write-Host 'Stage 1 exposes no camera capture filter and has not been tested on hardware.'
