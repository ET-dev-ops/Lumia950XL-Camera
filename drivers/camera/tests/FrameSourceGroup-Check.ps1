# Read-only: frame-source-group enumeration for the phone camera (Windows PowerShell 5.1, on the phone).
#   powershell -NoProfile -ExecutionPolicy Bypass -File FrameSourceGroup-Check.ps1 [-InitCapture]
# -InitCapture also opens MediaCapture (video only, no preview or recording), lists FrameSources and closes it.
param([switch]$InitCapture)
Add-Type -AssemblyName System.Runtime.WindowsRuntime
$asTask = [System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object { $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1' } | Select-Object -First 1
$asTaskAction = [System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object { $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncAction' } | Select-Object -First 1
$null = [Windows.Media.Capture.Frames.MediaFrameSourceGroup, Windows.Media.Capture.Frames, ContentType = WindowsRuntime]
$null = [Windows.Devices.Enumeration.DeviceInformation, Windows.Devices.Enumeration, ContentType = WindowsRuntime]
$null = [Windows.Media.Capture.MediaCapture, Windows.Media.Capture, ContentType = WindowsRuntime]
$null = [Windows.Media.Capture.MediaCaptureInitializationSettings, Windows.Media.Capture, ContentType = WindowsRuntime]
function Wait-Op($op, [Type]$t) { $task = $asTask.MakeGenericMethod($t).Invoke($null, @($op)); if (-not $task.Wait(30000)) { throw 'timeout' }; return , $task.Result }
function Wait-Action($op) { $task = $asTaskAction.Invoke($null, @($op)); if (-not $task.Wait(30000)) { throw 'timeout' } }
function Write-T([string]$s) { Write-Host ('{0:HH:mm:ss.fff} {1}' -f (Get-Date), $s) }

$sel = [Windows.Media.Capture.Frames.MediaFrameSourceGroup]::GetDeviceSelector()
Write-T "selector: $sel"
Write-T 'MediaFrameSourceGroup.FindAllAsync ...'
$groups = Wait-Op ([Windows.Media.Capture.Frames.MediaFrameSourceGroup]::FindAllAsync()) ([System.Collections.Generic.IReadOnlyList[Windows.Media.Capture.Frames.MediaFrameSourceGroup]])
$n = 0; foreach ($g in $groups) { $n++; Write-T "  group: $($g.DisplayName) | $($g.Id)"; foreach ($i in $g.SourceInfos) { Write-T "    info: kind=$($i.SourceKind) stream=$($i.MediaStreamType) id=$($i.Id)" } }
Write-T "MediaFrameSourceGroup.FindAllAsync: $n group(s)"

$col = Wait-Op ([Windows.Devices.Enumeration.DeviceInformation]::FindAllAsync($sel)) ([Windows.Devices.Enumeration.DeviceInformationCollection])
$n = 0; foreach ($d in $col) { $n++; Write-T "  selector match: $($d.Name) enabled=$($d.IsEnabled) | $($d.Id)" }
Write-T "DeviceInformation.FindAllAsync(frame-source selector): $n match(es)"
foreach ($d in $col) {
    try {
        $g = Wait-Op ([Windows.Media.Capture.Frames.MediaFrameSourceGroup]::FromIdAsync($d.Id)) ([Windows.Media.Capture.Frames.MediaFrameSourceGroup])
        Write-T ("  FromIdAsync({0}): {1}" -f $d.Name, $(if ($g) { "group '$($g.DisplayName)', $(@($g.SourceInfos).Count) source(s)" } else { 'null' }))
    }
    catch {
        $e = $_.Exception
        while ($e.InnerException) { $e = $e.InnerException }
        Write-T ("  FromIdAsync({0}) threw 0x{1:X8} {2}: {3}" -f $d.Name, $e.HResult, $e.GetType().Name, $e.Message.Trim())
    }
}

if ($InitCapture) {
    $back = $col | Select-Object -First 1
    $s = New-Object Windows.Media.Capture.MediaCaptureInitializationSettings
    $s.VideoDeviceId = $back.Id
    $s.StreamingCaptureMode = [Windows.Media.Capture.StreamingCaptureMode]::Video
    $s.MemoryPreference = [Windows.Media.Capture.MediaCaptureMemoryPreference]::Cpu
    $mc = New-Object Windows.Media.Capture.MediaCapture
    Write-T 'MediaCapture.InitializeAsync ...'
    Wait-Action ($mc.InitializeAsync($s))
    $dictType = [System.Collections.Generic.IReadOnlyDictionary[string, Windows.Media.Capture.Frames.MediaFrameSource]]
    $vals = $dictType.GetProperty('Values').GetValue($mc.FrameSources)
    $n = 0; foreach ($v in $vals) { $n++; Write-T "  frame source: $($v.Info.Id) kind=$($v.Info.SourceKind) stream=$($v.Info.MediaStreamType)" }
    Write-T "MediaCapture.FrameSources: $n"
    $mc.Dispose()
    Write-T 'MediaCapture disposed'
}
