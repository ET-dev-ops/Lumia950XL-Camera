[CmdletBinding()]
param(
    [int]$TimeoutMinutes = 10
)

$ErrorActionPreference = 'Stop'
$workspace = 'C:\Users\USER\Desktop\Lumia950XL-Kimi-Development'
$volume = '\\?\Volume{e0e8808b-2956-4666-9714-26dc43eb10a1}\'
$deploy = Join-Path $workspace 'testing\device\Deploy-Stage2-Sensor-Offline.ps1'
$deadline = (Get-Date).AddMinutes($TimeoutMinutes)

Write-Host 'Waiting for the Lumia Windows volume. Connect the phone in mass-storage mode.'
while (-not (Test-Path -LiteralPath (Join-Path $volume 'Windows\System32\ntoskrnl.exe'))) {
    if ((Get-Date) -ge $deadline) {
        throw 'Timed out waiting for the Lumia Windows volume; nothing was deployed.'
    }
    Start-Sleep -Seconds 2
}

Write-Host 'Lumia Windows volume detected. Starting Stage 2 deployment.'
& $deploy
exit $LASTEXITCODE
