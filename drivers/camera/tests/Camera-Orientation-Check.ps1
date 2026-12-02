# Read-only: what Windows reports about the cameras' mounting (panel, rotation) and the phone's orientation sensors.
# Apps such as Windows Camera rotate the preview from DeviceInformation.EnclosureLocation (panel and
# RotationAngleInDegreesClockwise, which Windows takes from the ACPI _PLD buffer exposed as
# DEVPKEY_Device_PhysicalDeviceLocation) together with the device's current orientation.
#   powershell -NoProfile -ExecutionPolicy Bypass -File Camera-Orientation-Check.ps1
$ErrorActionPreference = 'Continue'
Add-Type -AssemblyName System.Runtime.WindowsRuntime
$AsTaskOperation = [System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
    $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1' } | Select-Object -First 1
function Wait-Operation($Operation, [Type]$ResultType) {
    $task = $AsTaskOperation.MakeGenericMethod($ResultType).Invoke($null, @($Operation))
    if (-not $task.Wait(30000)) { throw 'timed out' }
    return $task.Result
}
$null = [Windows.Devices.Enumeration.DeviceInformation, Windows.Devices.Enumeration, ContentType = WindowsRuntime]
$null = [Windows.Devices.Sensors.SimpleOrientationSensor, Windows.Devices.Sensors, ContentType = WindowsRuntime]
$null = [Windows.Devices.Sensors.Accelerometer, Windows.Devices.Sensors, ContentType = WindowsRuntime]

$PLD_KEY = '{540B947E-8B40-45BC-A8A2-6A0B894CBDA2} 9'   # DEVPKEY_Device_PhysicalDeviceLocation

# Decode an ACPI _PLD buffer (bit positions per the ACPI specification's _PLD layout).
function Format-Pld([byte[]]$b) {
    if (-not $b -or $b.Length -lt 16) { return '(none)' }
    $bits = { param($pos, $len) $v = 0; for ($i = 0; $i -lt $len; $i++) { $p = $pos + $i; if ($b[[int][math]::Floor($p / 8)] -band (1 -shl ($p % 8))) { $v = $v -bor (1 -shl $i) } }; $v }
    $panel = @('Top', 'Bottom', 'Left', 'Right', 'Front', 'Back', 'Unknown', '7')[(& $bits 67 3)]
    'rev={0} panel={1} rotation={2} ({3} deg cw) userVisible={4} dock={5} lid={6} vpos={7} hpos={8} shape={9}  raw={10}' -f `
        (& $bits 0 7), $panel, (& $bits 115 4), ((& $bits 115 4) * 45), (& $bits 64 1), (& $bits 65 1), (& $bits 66 1), (& $bits 70 2), (& $bits 72 2), (& $bits 74 4), (($b | ForEach-Object { $_.ToString('X2') }) -join ' ')
}

'== Video capture device interfaces (WinRT DeviceInformation)'
$aqs = [Windows.Devices.Enumeration.DeviceInformation]::GetAqsFilterFromDeviceClass([Windows.Devices.Enumeration.DeviceClass]::VideoCapture)
$props = New-Object 'System.Collections.Generic.List[string]'; $props.Add($PLD_KEY)
$devs = Wait-Operation ([Windows.Devices.Enumeration.DeviceInformation]::FindAllAsync($aqs, $props)) ([Windows.Devices.Enumeration.DeviceInformationCollection])
foreach ($d in $devs) {
    "* $($d.Name)  enabled=$($d.IsEnabled)"
    "  id: $($d.Id)"
    $e = $d.EnclosureLocation
    if ($e) { "  EnclosureLocation: panel=$($e.Panel) rotation=$($e.RotationAngleInDegreesClockwise) deg cw  inDock=$($e.InDock) inLid=$($e.InLid)" } else { '  EnclosureLocation: (null)' }
    "  interface PLD: $(Format-Pld $d.Properties[$PLD_KEY])"
}

'== Device instances: AVStream camera, its parent, camera-related ACPI devices'
$avs = Get-PnpDevice -PresentOnly | Where-Object { $_.InstanceId -like 'DISPLAY\QCOM_AVSTREAM*' }
$ids = @($avs.InstanceId)
foreach ($a in $avs) { $ids += (Get-PnpDeviceProperty -InstanceId $a.InstanceId -KeyName 'DEVPKEY_Device_Parent').Data }
$ids += (Get-PnpDevice -PresentOnly | Where-Object { $_.InstanceId -like 'ACPI\*' -and ($_.FriendlyName -match 'cam|sensor|flash|actuator|isp|cci' -or $_.Service -match 'Lumia950XL|qccam|qcisp|qccci') }).InstanceId
foreach ($id in ($ids | Where-Object { $_ } | Select-Object -Unique)) {
    $dev = Get-PnpDevice -InstanceId $id
    $pld = (Get-PnpDeviceProperty -InstanceId $id -ErrorAction SilentlyContinue | Where-Object { $_.KeyName -eq 'DEVPKEY_Device_PhysicalDeviceLocation' -or $_.KeyName -like '*540b947e*9' }).Data
    $acpi = (Get-PnpDeviceProperty -InstanceId $id -KeyName 'DEVPKEY_Device_BiosDeviceName' -ErrorAction SilentlyContinue).Data
    "* $id  [$($dev.Status)] $($dev.FriendlyName)  service=$($dev.Service)  acpi=$acpi"
    "  PLD: $(Format-Pld $pld)"
}

'== Orientation sensors'
Get-PnpDevice -Class Sensor -ErrorAction SilentlyContinue | ForEach-Object { "  sensor device: [$($_.Status)] $($_.FriendlyName)  $($_.InstanceId)" }
try {
    $so = [Windows.Devices.Sensors.SimpleOrientationSensor]::GetDefault()
    if ($so) { "  SimpleOrientationSensor: $($so.GetCurrentOrientation())" } else { '  SimpleOrientationSensor: none (GetDefault returned null)' }
} catch { "  SimpleOrientationSensor: error $($_.Exception.Message)" }
try {
    $acc = [Windows.Devices.Sensors.Accelerometer]::GetDefault()
    if ($acc) { $r = $acc.GetCurrentReading(); if ($r) { '  Accelerometer: x={0:N2} y={1:N2} z={2:N2} g' -f $r.AccelerationX, $r.AccelerationY, $r.AccelerationZ } else { '  Accelerometer: present, no reading' } }
    else { '  Accelerometer: none (GetDefault returned null)' }
} catch { "  Accelerometer: error $($_.Exception.Message)" }
