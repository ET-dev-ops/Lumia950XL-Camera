<#
.SYNOPSIS
  PC-side: extract JPEG frames from a recorded MP4 (e.g. MediaCapture-Test.ps1 -SavePath) with Windows
  Media Foundation (Windows.Media.Editing), and print the clip's duration, size, codec and frame rate.
  No ffmpeg needed. Example:
  .\Extract-Mp4Frames.ps1 -Mp4 .\rec.mp4 -OutPrefix C:\path\rec-frame -Seconds 0.5,3,6,9
#>
param([string]$Mp4, [string]$OutPrefix, [double[]]$Seconds = @(0.5, 3, 6, 9))
# Extract JPEG frames from an MP4 with Windows Media Foundation (Windows.Media.Editing); report clip properties.
$ErrorActionPreference = 'Stop'
Add-Type -AssemblyName System.Runtime.WindowsRuntime
$asTaskOp = [System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
    $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1' } | Select-Object -First 1
function Wait-Op($op, [Type]$t) { $task = $asTaskOp.MakeGenericMethod($t).Invoke($null, @($op)); $null = $task.Wait(60000); $task.Result }
$null = [Windows.Storage.StorageFile, Windows.Storage, ContentType = WindowsRuntime]
$null = [Windows.Media.Editing.MediaClip, Windows.Media.Editing, ContentType = WindowsRuntime]
$null = [Windows.Media.Editing.MediaComposition, Windows.Media.Editing, ContentType = WindowsRuntime]
$null = [Windows.Storage.Streams.DataReader, Windows.Storage.Streams, ContentType = WindowsRuntime]
$file = Wait-Op ([Windows.Storage.StorageFile]::GetFileFromPathAsync((Resolve-Path $Mp4).Path)) ([Windows.Storage.StorageFile])
$clip = Wait-Op ([Windows.Media.Editing.MediaClip]::CreateFromFileAsync($file)) ([Windows.Media.Editing.MediaClip])
$enc = $clip.GetVideoEncodingProperties()
"duration {0}  video {1}x{2} {3} bitrate {4} fps {5}/{6}" -f $clip.OriginalDuration, $enc.Width, $enc.Height, $enc.Subtype, $enc.Bitrate, $enc.FrameRate.Numerator, $enc.FrameRate.Denominator
$comp = New-Object Windows.Media.Editing.MediaComposition
[System.Collections.Generic.ICollection[Windows.Media.Editing.MediaClip]].GetMethod('Add').Invoke($comp.Clips, @($clip))
foreach ($s in $Seconds) {
    if ($s -ge $clip.OriginalDuration.TotalSeconds) { continue }
    $img = Wait-Op ($comp.GetThumbnailAsync([TimeSpan]::FromSeconds($s), [int]$enc.Width, [int]$enc.Height,
        [Windows.Media.Editing.VideoFramePrecision]::NearestFrame)) ([Windows.Graphics.Imaging.ImageStream])
    $dr = New-Object Windows.Storage.Streams.DataReader($img.GetInputStreamAt(0))
    $n = Wait-Op ($dr.LoadAsync([uint32]$img.Size)) ([uint32])
    $bytes = New-Object byte[] $n
    $dr.ReadBytes($bytes)
    $out = '{0}-{1:00.0}s.jpg' -f $OutPrefix, $s
    [IO.File]::WriteAllBytes($out, $bytes)
    "frame at {0}s -> {1} ({2} bytes)" -f $s, $out, $n
}
