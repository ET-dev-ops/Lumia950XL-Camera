[CmdletBinding()]
param()

# Copy-only staging of the Stage 2 sensor package onto the Lumia's MainOS volume.
# The offline DISM /Add-Driver step was removed: x64 DISM cannot determine this
# ARM64/Mobile image's OS version (HRESULT 0x80070057 -> Error 87) and the driver
# is installed on-device by Install-Stage2-Sensor.cmd (pnputil) anyway.
# No BCD, bootloader, partition, signature, or offline-image changes are made.

$ErrorActionPreference = 'Stop'
$workspace = 'C:\Users\USER\Desktop\Lumia950XL-Kimi-Development'
$volume = '\\?\Volume{e0e8808b-2956-4666-9714-26dc43eb10a1}\'
$package = Join-Path $workspace 'drivers\camera\packages\Lumia950XLSensor-Stage2-Release-ARM64'
$target = Join-Path $volume 'Data\Lumia950XLSensor-Stage2'
$log = Join-Path $workspace 'testing\logs\stage2-sensor-offline-deployment.log'
$resultPath = Join-Path $workspace 'testing\results\stage2-sensor-offline-deployment.json'

function Write-Log([string]$Message) {
    $line = "[$(Get-Date -Format o)] $Message"
    Write-Host $line
    Add-Content -LiteralPath $log -Value $line -Encoding UTF8
}

Set-Content -LiteralPath $log -Value 'Stage 2 sensor offline staging (copy-only)' -Encoding UTF8

# Elevation is used so the copy to the device system volume is reliable.
if (-not ([Security.Principal.WindowsPrincipal][Security.Principal.WindowsIdentity]::GetCurrent()).IsInRole([Security.Principal.WindowsBuiltInRole]::Administrator)) {
    throw 'Elevated administrator access is required to write to the device volume.'
}
# Verify this really is the Lumia Windows volume before writing to it.
if (-not (Test-Path -LiteralPath (Join-Path $volume 'Windows\System32\ntoskrnl.exe'))) {
    throw 'Expected Lumia Windows volume not found; refusing to use another volume.'
}
if (-not (Test-Path -LiteralPath (Join-Path $package 'Lumia950XLSensor.inf'))) {
    throw "Sensor package not found: $package"
}

Write-Log "Verified Lumia Windows volume $volume"
Write-Log 'Copy-only staging. No BCD, bootloader, partition, signature, or offline-image changes are made.'
New-Item -ItemType Directory -Path $target -Force | Out-Null
Copy-Item -Path (Join-Path $package '*') -Destination $target -Recurse -Force
Write-Log "Copied Stage 2 package to $target"

[ordered]@{
    Timestamp = (Get-Date -Format o)
    TargetVolume = $volume
    TargetPath = $target
    BootConfigurationChanged = $false
    OnlineInstallRequired = $true
    Log = $log
} | ConvertTo-Json | Set-Content -LiteralPath $resultPath -Encoding UTF8

Write-Log 'Stage 2 copy-only staging succeeded. Boot Windows and run Install-Stage2-Sensor.cmd elevated.'
