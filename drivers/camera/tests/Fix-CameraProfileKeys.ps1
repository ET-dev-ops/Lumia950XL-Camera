# Camera profile key names vs OEMCameraProfiles (Windows PowerShell 5.1, on the phone, elevated).
#
# Why: Windows' INF profile parser (MFSensorGroup.dll ProfileParserInf) opens every entry of the
# interface value "OEMCameraProfiles" (e.g. "KSCAMERAPROFILE_HighQualityPhoto,0") as a subkey of the
# camera interface's Device Parameters key with RegOpenKeyExW. The Qualcomm INF creates those subkeys
# with padded names ("KSCAMERAPROFILE_HighQualityPhoto      , 0"), so the open fails with
# ERROR_FILE_NOT_FOUND, the sensor-group build fails, and no frame-source group is published.
#
# Default: dry run, prints what would be copied. -Apply copies each padded subkey tree to the exact
# name listed in OEMCameraProfiles (originals are kept). -Undo deletes an exact-name key only when a
# padded original with the same normalised name still exists beside it (i.e. a copy made by -Apply).
#   powershell -NoProfile -ExecutionPolicy Bypass -File Fix-CameraProfileKeys.ps1 [-Apply | -Undo]
param([switch]$Apply, [switch]$Undo)
$ErrorActionPreference = 'Stop'
$base = 'HKLM:\SYSTEM\CurrentControlSet\Control\DeviceClasses\{e5323777-f976-4f5b-9b55-b94699c46e44}'
$iface = Get-ChildItem -LiteralPath $base | Where-Object { $_.PSChildName -like '*QCOM_AVStream_8994*' } | Select-Object -First 1
if (-not $iface) { throw 'camera interface key not found' }
function Get-Norm([string]$s) { ($s -replace '\s', '').ToUpperInvariant() }
$mode = if ($Undo) { 'UNDO' } elseif ($Apply) { 'APPLY' } else { 'DRY RUN' }
"mode: $mode"
foreach ($ref in Get-ChildItem -LiteralPath $iface.PSPath) {
    $dp = Join-Path $ref.PSPath 'Device Parameters'
    if (-not (Test-Path -LiteralPath $dp)) { continue }
    $props = Get-ItemProperty -LiteralPath $dp
    "ref $($ref.PSChildName) ($($props.FriendlyName))"
    $subs = @(Get-ChildItem -LiteralPath $dp)
    if ($Undo) {
        foreach ($s in $subs) {
            $twin = @($subs | Where-Object { $_.PSChildName -cne $s.PSChildName -and $_.PSChildName -match '\s' -and (Get-Norm $_.PSChildName) -eq (Get-Norm $s.PSChildName) })
            if ($s.PSChildName -notmatch '\s' -and $twin.Count -eq 1) { "  delete copy [$($s.PSChildName)] (original [$($twin[0].PSChildName)] kept)"; Remove-Item -LiteralPath $s.PSPath -Recurse }
        }
        continue
    }
    if (-not $props.OEMCameraProfiles) { '  no OEMCameraProfiles'; continue }
    foreach ($name in ($props.OEMCameraProfiles -split ';' | Where-Object { $_ })) {
        $exact = $subs | Where-Object { $_.PSChildName -ceq $name }
        if ($exact) { "  ok      [$name] exists"; continue }
        $src = @($subs | Where-Object { (Get-Norm $_.PSChildName) -eq (Get-Norm $name) })
        if ($src.Count -ne 1) { "  MISSING [$name] (no unique padded match: $($src.Count))"; continue }
        $pins = @(Get-ChildItem -LiteralPath $src[0].PSPath | ForEach-Object { $_.PSChildName }) -join ','
        "  copy    [$($src[0].PSChildName)] -> [$name]  pins: $pins"
        if ($Apply) { Copy-Item -LiteralPath $src[0].PSPath -Destination (Join-Path $dp $name) -Recurse }
    }
}
