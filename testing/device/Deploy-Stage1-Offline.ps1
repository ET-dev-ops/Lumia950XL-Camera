[CmdletBinding()]
param()

$ErrorActionPreference = 'Stop'
$workspace = 'C:\Users\USER\Desktop\Lumia950XL-Kimi-Development'
$volume = '\\?\Volume{e0e8808b-2956-4666-9714-26dc43eb10a1}\'
$package = Join-Path $workspace 'testing\device\phone-package'
$target = Join-Path $volume 'Data\Lumia950XLCamera-Stage1'
$logDir = Join-Path $workspace 'testing\logs'
$log = Join-Path $logDir 'stage1-offline-deployment.log'
$resultPath = Join-Path $workspace 'testing\results\stage1-offline-deployment.json'
New-Item -ItemType Directory -Path $logDir -Force | Out-Null

function Write-Log([string]$Message) {
    $line = "[$(Get-Date -Format o)] $Message"
    Write-Host $line
    Add-Content -LiteralPath $log -Value $line -Encoding UTF8
}

Set-Content -LiteralPath $log -Value "Stage 1 offline deployment" -Encoding UTF8

if (-not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    throw 'This script must run elevated for offline DISM driver staging.'
}
if (-not (Test-Path -LiteralPath (Join-Path $volume 'Windows\System32\ntoskrnl.exe'))) {
    throw 'The expected Lumia Windows volume was not found. Refusing to select another volume.'
}
if (-not (Test-Path -LiteralPath (Join-Path $package 'Lumia950XLCamera.inf'))) {
    throw "Package not found: $package"
}

Write-Log "Verified target Lumia Windows volume: $volume"
Write-Log 'No BCD, Secure Boot, bootloader, partition, or existing-driver changes are enabled by this script.'

New-Item -ItemType Directory -Path $target -Force | Out-Null
Copy-Item -Path (Join-Path $package '*') -Destination $target -Recurse -Force
Write-Log "Copied the Stage 1 package to $target"

# DISM rejects a volume-GUID path as a network path. Use a temporary local
# letter and remove it immediately after servicing.
if (Test-Path 'W:\') {
    throw 'W: is already in use; refusing to replace an existing access path.'
}
& mountvol.exe 'W:' $volume | Out-String | ForEach-Object { Add-Content -LiteralPath $log -Value $_ -Encoding UTF8 }
if ($LASTEXITCODE -ne 0 -or -not (Test-Path 'W:\Windows\System32\ntoskrnl.exe')) {
    throw 'Failed to mount the verified Lumia Windows volume at W:.'
}
Write-Log 'Temporarily mounted the Lumia Windows volume as W: for DISM.'

$dismExit = -1
try {
    $dismArgs = @(
        '/Image:W:\',
        '/Add-Driver',
        '/Driver:W:\Data\Lumia950XLCamera-Stage1\Lumia950XLCamera.inf'
    )
    Write-Log "Running DISM $($dismArgs -join ' ')"
    $dismOutput = & dism.exe @dismArgs 2>&1 | Out-String
    Add-Content -LiteralPath $log -Value $dismOutput -Encoding UTF8
    Write-Host $dismOutput
    $dismExit = $LASTEXITCODE
    Write-Log "DISM exit code: $dismExit"
}
finally {
    & mountvol.exe 'W:' /D | Out-String | ForEach-Object { Add-Content -LiteralPath $log -Value $_ -Encoding UTF8 }
    Write-Log 'Removed the temporary W: access path.'
}

$record = [ordered]@{
    Timestamp = (Get-Date -Format o)
    TargetVolume = $volume
    TargetPath = $target
    Package = $package
    DismExitCode = $dismExit
    BootConfigurationChanged = $false
    PhysicalCameraBinding = $false
    OnlineInstallRequired = $true
    Log = $log
}
$record | ConvertTo-Json | Set-Content -LiteralPath $resultPath -Encoding UTF8

if ($dismExit -ne 0) {
    throw "Offline DISM staging failed with exit code $dismExit. See $log"
}

Write-Log 'Offline staging succeeded. Boot Windows and run Finish-Stage1-Install.cmd elevated to create the synthetic test device.'
Write-Log 'No physical camera functionality is implemented or claimed.'
