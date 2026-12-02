# Read-only: scan the ACPI DSDT/SSDTs that Windows saved under HKLM\HARDWARE\ACPI for _PLD objects and camera
# device names, and print the display's configured size/rotation. Output only; nothing is changed.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Acpi-Pld-Scan.ps1 [-Names CAMS,CAMF,CAMT,AVS0]
param([string[]]$Names = @('CAMS', 'CAMF', 'CAMT', 'AVS0', 'CAMP', 'VFE0'))
$Names = @($Names | ForEach-Object { $_ -split ',' } | Where-Object { $_ })
$ascii = [Text.Encoding]::ASCII
function Find-All([byte[]]$hay, [string]$needle) {
    $n = $ascii.GetBytes($needle); $hits = @()
    for ($i = 0; $i -le $hay.Length - $n.Length; $i++) {
        $ok = $true; for ($j = 0; $j -lt $n.Length; $j++) { if ($hay[$i + $j] -ne $n[$j]) { $ok = $false; break } }
        if ($ok) { $hits += $i }
    }
    return $hits
}
function Hex([byte[]]$b, [int]$off, [int]$len) {
    $end = [math]::Min($b.Length, $off + $len)
    (($off..($end - 1)) | ForEach-Object { $b[$_].ToString('X2') }) -join ' '
}
foreach ($root in 'HKLM:\HARDWARE\ACPI\DSDT', 'HKLM:\HARDWARE\ACPI\SSDT') {
    if (-not (Test-Path $root)) { "$root (absent)"; continue }
    Get-ChildItem $root -Recurse | ForEach-Object {
        $key = $_
        foreach ($vn in $key.GetValueNames()) {
            $b = $key.GetValue($vn)
            if ($b -isnot [byte[]]) { continue }
            "== $($key.Name)\$vn  ($($b.Length) bytes)"
            foreach ($nm in $Names) {
                $hits = Find-All $b $nm
                if ($hits) { "  name $nm at: $(($hits | ForEach-Object { '0x{0:X}' -f $_ }) -join ', ')" }
            }
            foreach ($h in (Find-All $b '_PLD')) {
                # Show the nearest preceding Device() name (DeviceOp = 5B 82) for context
                $dev = ''
                for ($k = $h; $k -gt [math]::Max(0, $h - 4096); $k--) { if ($b[$k] -eq 0x5B -and $b[$k + 1] -eq 0x82) { $dev = $ascii.GetString($b, $k + 2, 8) -replace '[^\x20-\x7E]', '.'; break } }
                "  _PLD at 0x{0:X} (after Device op bytes '{1}')" -f $h, $dev
                "    $(Hex $b $h 48)"
            }
        }
    }
}
'== Display configuration (GraphicsDrivers\Configuration)'
$cfg = 'HKLM:\SYSTEM\CurrentControlSet\Control\GraphicsDrivers\Configuration'
if (Test-Path $cfg) {
    Get-ChildItem $cfg -Recurse | ForEach-Object {
        $p = Get-ItemProperty $_.PSPath
        if ($null -ne $p.'PrimSurfSize.cx' -or $null -ne $p.'Rotation') {
            "  $($_.Name -replace '^.*Configuration\\', '')  PrimSurf=$($p.'PrimSurfSize.cx')x$($p.'PrimSurfSize.cy')  ActiveSize=$($p.'ActiveSize.cx')x$($p.'ActiveSize.cy')  Rotation=$($p.Rotation)  Scaling=$($p.Scaling)"
        }
    }
}
