<#
.SYNOPSIS
  Lumia 950 XL camera bring-up client: drive the rear camera through Windows.Media.Capture
  without the Store Camera app (which changed version on 2026-12-01 and no longer starts preview).

.DESCRIPTION
  - Video-only MediaCapture on the back camera, exclusive control, CPU memory, NO camera profile.
  - Lists the preview/record stream formats and the frame sources the camera exposes.
  - Starts a MediaFrameReader on the colour preview source (preferred format WidthxHeight) and polls
    TryAcquireLatestFrame for -Seconds (no WinRT event handlers needed in Windows PowerShell 5.1).
    Frames are counted once each (by SystemRelativeTime); the log gives the frame rate from the frame
    timestamps and the largest gap. -SaveFrame writes frame number -SaveFrameIndex as a JPEG.
  - Without frame sources (no frame-source group) it records MP4 into memory instead.
  - Reports the camera privacy consent values; it changes no setting.
  - Every step is logged with its HRESULT to -Log.
  The back camera has a frame-source group since AVS package 1.0.0.2 (2026-12-02, profile key fix).
  - -Photo (v0.5.4b Phase 0.4): while the reader runs, take ONE photo with CapturePhotoToStreamAsync after
    -PhotoAfterSec seconds, at the largest advertised Photo stream size, or at -PhotoWidth x -PhotoHeight
    (v0.5.4a1; it must be an advertised Photo format, all of which are logged). Saves it to -PhotoPath and logs
    its decoded size. Logs the sensor driver's AVS request record (Detection key: cmd 0x3C SET request,
    cmd 0x0E request, per-command counts) before init, during preview, after the photo, at the end and after
    dispose. Read-only on the registry; it changes no setting.
  - -Width/-Height (aliases -PreviewWidth/-PreviewHeight; default 2560x1440) pick the reader (preview) format,
    and the VideoRecord size in the MP4 fallback. If either is given explicitly, a size the reader source
    does not offer fails the run (the offered sizes are logged) instead of keeping another format.
    For photos, use a preview with the photo's aspect ratio: the ARM64 AVS limits a still to the crop of the
    mode that is streaming (cmd 0x16 +0x2C/+0x30, SENSOR_MODE_SELECTION.md 11.8). The log notes a mismatch.

.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File C:\Data\Lumia950XLSensor-Stage2\MediaCapture-Test.ps1
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File C:\Data\Lumia950XLSensor-Stage2\MediaCapture-Test.ps1 -Seconds 12 -Photo
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File C:\Data\Lumia950XLSensor-Stage2\MediaCapture-Test.ps1 -Seconds 12 -Photo -PhotoWidth 1920 -PhotoHeight 1080
.EXAMPLE
  powershell -NoProfile -ExecutionPolicy Bypass -File C:\Data\Lumia950XLSensor-Stage2\MediaCapture-Test.ps1 -Seconds 12 -PreviewWidth 1440 -PreviewHeight 1080 -Photo -PhotoWidth 4160 -PhotoHeight 3120
#>
param(
    [int]$Seconds = 10,
    [Alias('PreviewWidth')][int]$Width = 2560,    # reader (preview) format; explicit = must be offered
    [Alias('PreviewHeight')][int]$Height = 1440,
    [int]$TimeoutSec = 60,
    [string]$Log = (Join-Path $PSScriptRoot 'mediacapture-test.log'),
    [string]$SavePath = '',  # optional: also write the recorded MP4 here (record fallback only)
    [string]$SaveFrame = '', # optional: write one reader frame here as JPEG (frame reader path only)
    [int]$SaveFrameIndex = 30,
    [switch]$Photo,          # take one photo during the reader run (v0.5.4b Phase 0.4)
    [string]$PhotoPath = (Join-Path $PSScriptRoot 'photo-test.jpg'),
    [int]$PhotoAfterSec = 4,
    [int]$PhotoWidth = 0,    # v0.5.4a1: photo size to request; 0 = the largest advertised Photo format
    [int]$PhotoHeight = 0,
    [string]$DetectionKey = 'HKLM:\SYSTEM\CurrentControlSet\Enum\ACPI\QCOM2434\15\Device Parameters\Detection'
)

$ErrorActionPreference = 'Stop'
# An explicitly given preview size must be offered by the reader source (no silent fallback).
$script:ExplicitPreview = $PSBoundParameters.ContainsKey('Width') -or $PSBoundParameters.ContainsKey('Height')
$script:PreviewSize = $null   # the reader format in use, for the photo/preview aspect note
Set-Content -Path $Log -Value ('MediaCapture-Test started {0:yyyy-MM-dd HH:mm:ss}' -f (Get-Date))

function Write-Log([string]$Message) {
    $line = '{0:HH:mm:ss.fff} {1}' -f (Get-Date), $Message
    Write-Host $line   # host output, so functions that return a value are not polluted
    Add-Content -Path $Log -Value $line
}

function Get-ErrorText($ErrorObject) {
    $ex = $ErrorObject
    if ($ex -is [System.Management.Automation.ErrorRecord]) { $ex = $ex.Exception }
    while (($ex -is [System.AggregateException] -or $ex -is [System.Management.Automation.MethodInvocationException]) -and $ex.InnerException) {
        $ex = $ex.InnerException
    }
    return ('HRESULT 0x{0:X8} {1}: {2}' -f $ex.HResult, $ex.GetType().Name, $ex.Message.Trim())
}

# --- WinRT async helpers (Windows PowerShell 5.1) ---------------------------------------------
Add-Type -AssemblyName System.Runtime.WindowsRuntime
$script:AsTaskOperation = [System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
    $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and
    $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncOperation`1' } | Select-Object -First 1
$script:AsTaskAction = [System.WindowsRuntimeSystemExtensions].GetMethods() | Where-Object {
    $_.Name -eq 'AsTask' -and $_.GetParameters().Count -eq 1 -and
    $_.GetParameters()[0].ParameterType.Name -eq 'IAsyncAction' } | Select-Object -First 1

function Wait-Operation($Operation, [Type]$ResultType, [int]$Timeout = $TimeoutSec) {
    $task = $script:AsTaskOperation.MakeGenericMethod($ResultType).Invoke($null, @($Operation))
    if (-not $task.Wait($Timeout * 1000)) { throw "timed out after $Timeout s" }
    return $task.Result
}

function Wait-Action($Action, [int]$Timeout = $TimeoutSec) {
    $task = $script:AsTaskAction.Invoke($null, @($Action))
    if (-not $task.Wait($Timeout * 1000)) { throw "timed out after $Timeout s" }
}

$null = [Windows.Devices.Enumeration.DeviceInformation, Windows.Devices.Enumeration, ContentType = WindowsRuntime]
$null = [Windows.Media.Capture.MediaCapture, Windows.Media.Capture, ContentType = WindowsRuntime]
$null = [Windows.Media.Capture.MediaCaptureInitializationSettings, Windows.Media.Capture, ContentType = WindowsRuntime]
$null = [Windows.Media.Capture.Frames.MediaFrameReader, Windows.Media.Capture.Frames, ContentType = WindowsRuntime]
$null = [Windows.Media.Capture.Frames.MediaFrameSource, Windows.Media.Capture.Frames, ContentType = WindowsRuntime]
$null = [Windows.Media.Capture.Frames.MediaFrameSourceGroup, Windows.Media.Capture.Frames, ContentType = WindowsRuntime]

# Windows PowerShell 5.1 does not adapt WinRT IMapView objects (MediaCapture.FrameSources comes back as
# a bare __ComObject). Read the projected IReadOnlyDictionary through reflection instead.
function Get-FrameSources($Capture) {
    $dictType = [System.Collections.Generic.IReadOnlyDictionary[string, Windows.Media.Capture.Frames.MediaFrameSource]]
    $values = $dictType.GetProperty('Values').GetValue($Capture.FrameSources)
    $toArray = [System.Linq.Enumerable].GetMethod('ToArray').MakeGenericMethod([Windows.Media.Capture.Frames.MediaFrameSource])
    return , $toArray.Invoke($null, @(, $values))
}
$null = [Windows.Media.MediaProperties.VideoEncodingProperties, Windows.Media.MediaProperties, ContentType = WindowsRuntime]

$null = [Windows.Media.MediaProperties.MediaEncodingProfile, Windows.Media.MediaProperties, ContentType = WindowsRuntime]
$null = [Windows.Storage.Streams.InMemoryRandomAccessStream, Windows.Storage.Streams, ContentType = WindowsRuntime]
$null = [Windows.Storage.Streams.DataReader, Windows.Storage.Streams, ContentType = WindowsRuntime]
$null = [Windows.Graphics.Imaging.SoftwareBitmap, Windows.Graphics.Imaging, ContentType = WindowsRuntime]
$null = [Windows.Graphics.Imaging.BitmapEncoder, Windows.Graphics.Imaging, ContentType = WindowsRuntime]
$null = [Windows.Graphics.Imaging.BitmapDecoder, Windows.Graphics.Imaging, ContentType = WindowsRuntime]
$null = [Windows.Media.MediaProperties.ImageEncodingProperties, Windows.Media.MediaProperties, ContentType = WindowsRuntime]

# -Photo only: log the sensor driver's AVS request record (read-only registry read).
function Write-AvsSnapshot([string]$Label) {
    if (-not $Photo) { return }
    try {
        $k = Get-ItemProperty -Path $DetectionKey -ErrorAction Stop
        $hex = { param($b) if ($null -eq $b) { '<none>' } else { ($b | ForEach-Object { $_.ToString('X2') }) -join '' } }
        Write-Log ("avs[{0}] 3C set={1} get={2} req={3}" -f $Label, $k.Avs3CSetCount, $k.Avs3CGetCount, (& $hex $k.Avs3CRequest))
        Write-Log ("avs[{0}] 0E beforeSet={1} afterSet={2} req={3}" -f $Label, $k.AvsFutureResBeforeSet, $k.AvsFutureResAfterSet, (& $hex $k.AvsFutureResRequest))
        Write-Log ("avs[{0}] 16 detection={1} gated={2} window={3} | 3C configuredSets={4}" -f $Label, $k.AvsGeometryDetectionServed, $k.AvsGeometryGated, $k.AvsWindowServed, $k.AvsConfiguredSets)
        $b = $k.AvsCmdCounts
        if ($b) {
            $counts = for ($i = 0; $i + 4 -le $b.Length; $i += 4) {
                $v = [BitConverter]::ToUInt32($b, $i)
                if ($v) { '{0:X2}:{1}' -f ($i / 4), $v }
            }
            Write-Log ("avs[{0}] cmd counts {1}" -f $Label, ($counts -join ' '))
        }
    }
    catch { Write-Log ("avs[{0}] {1}" -f $Label, (Get-ErrorText $_)) }
}

# -Photo only: one CapturePhotoToStreamAsync at the largest advertised Photo stream size, or at
# -PhotoWidth x -PhotoHeight (v0.5.4a1).
function Invoke-PhotoCapture($Capture) {
    $photoType = [Windows.Media.Capture.MediaStreamType]::Photo
    $explicit = ($PhotoWidth -gt 0 -and $PhotoHeight -gt 0)
    try {
        $props = @($Capture.VideoDeviceController.GetAvailableMediaStreamProperties($photoType))
        Write-Log ("Photo formats ({0}): {1}" -f $props.Count, (($props | ForEach-Object { '{0} {1}x{2}' -f $_.Subtype, $_.Width, $_.Height }) -join ', '))
        if ($explicit) {
            $best = $props | Where-Object { $_.Width -eq $PhotoWidth -and $_.Height -eq $PhotoHeight } | Select-Object -First 1
        }
        else {
            $best = $props | Sort-Object { [int64]$_.Width * [int64]$_.Height } -Descending | Select-Object -First 1
        }
        if ($best -and $script:PreviewSize) {
            $pw = [double]$script:PreviewSize[0]; $ph = [double]$script:PreviewSize[1]
            if ($ph -gt 0 -and [Math]::Abs(([double]$best.Width / [double]$best.Height) - ($pw / $ph)) -gt 0.01) {
                Write-Log ("NOTE photo {0}x{1} and preview {2}x{3} differ in aspect ratio: the AVS limits a still to the streaming mode's crop (cmd 0x16 +0x2C/+0x30), so the request may be clamped (SENSOR_MODE_SELECTION.md 11.8)" -f
                    $best.Width, $best.Height, $script:PreviewSize[0], $script:PreviewSize[1])
            }
        }
        if ($best) {
            Write-Log ("SetMediaStreamPropertiesAsync Photo {0} {1}x{2}" -f $best.Subtype, $best.Width, $best.Height)
            Wait-Action ($Capture.VideoDeviceController.SetMediaStreamPropertiesAsync($photoType, $best))
        }
        elseif (-not $explicit) { Write-Log 'no Photo stream properties; using the default' }
    }
    catch {
        Write-Log ('photo stream properties ' + (Get-ErrorText $_))
        if ($explicit) { throw }     # an explicit size must not silently fall back to the default
    }
    # An explicit size that is not advertised fails the photo instead of taking it at another size.
    if ($explicit -and -not $best) { throw ("no advertised Photo format {0}x{1}" -f $PhotoWidth, $PhotoHeight) }
    $stream = New-Object Windows.Storage.Streams.InMemoryRandomAccessStream
    $encoding = [Windows.Media.MediaProperties.ImageEncodingProperties]::CreateJpeg()
    Write-Log 'CapturePhotoToStreamAsync ...'
    $t0 = Get-Date
    Wait-Action ($Capture.CapturePhotoToStreamAsync($encoding, $stream))
    $size = $stream.Size
    Write-Log ("CapturePhotoToStreamAsync OK in {0:N0} ms, {1} bytes" -f ((Get-Date) - $t0).TotalMilliseconds, $size)
    $label = 'PHOTO'
    try {
        $stream.Seek(0)
        $decoder = Wait-Operation ([Windows.Graphics.Imaging.BitmapDecoder]::CreateAsync($stream)) ([Windows.Graphics.Imaging.BitmapDecoder])
        Write-Log ("photo decoded {0}x{1}" -f $decoder.PixelWidth, $decoder.PixelHeight)
        $label = 'PHOTO-{0}x{1}' -f $decoder.PixelWidth, $decoder.PixelHeight
    }
    catch { Write-Log ('photo decode ' + (Get-ErrorText $_)) }
    if ($PhotoPath -and $size -gt 0) {
        try {
            $dr = New-Object Windows.Storage.Streams.DataReader($stream.GetInputStreamAt(0))
            $loaded = Wait-Operation ($dr.LoadAsync([uint32]$size)) ([uint32])
            $bytes = New-Object byte[] $loaded
            $dr.ReadBytes($bytes)
            [System.IO.File]::WriteAllBytes($PhotoPath, $bytes)
            $dr.Dispose()
            Write-Log ("saved photo {0} bytes to {1}" -f $loaded, $PhotoPath)
        }
        catch { Write-Log ('photo save ' + (Get-ErrorText $_)) }
    }
    $stream.Dispose()
    return $label
}

# Write a SoftwareBitmap (any format) as JPEG: convert to BGRA8 first, encode into memory, save the bytes.
function Save-BitmapJpeg($Bitmap, [string]$Path) {
    $bgra = [Windows.Graphics.Imaging.SoftwareBitmap]::Convert($Bitmap,
        [Windows.Graphics.Imaging.BitmapPixelFormat]::Bgra8, [Windows.Graphics.Imaging.BitmapAlphaMode]::Ignore)
    $mem = New-Object Windows.Storage.Streams.InMemoryRandomAccessStream
    $enc = Wait-Operation ([Windows.Graphics.Imaging.BitmapEncoder]::CreateAsync(
        [Windows.Graphics.Imaging.BitmapEncoder]::JpegEncoderId, $mem)) ([Windows.Graphics.Imaging.BitmapEncoder])
    $enc.SetSoftwareBitmap($bgra)
    Wait-Action ($enc.FlushAsync())
    $size = $mem.Size
    $dr = New-Object Windows.Storage.Streams.DataReader($mem.GetInputStreamAt(0))
    $loaded = Wait-Operation ($dr.LoadAsync([uint32]$size)) ([uint32])
    $bytes = New-Object byte[] $loaded
    $dr.ReadBytes($bytes)
    [System.IO.File]::WriteAllBytes($Path, $bytes)
    $dr.Dispose(); $mem.Dispose(); $bgra.Dispose()
    return $loaded
}

# Record the VideoRecord stream (WidthxHeight NV12 if offered) as video-only MP4 into memory for
# -Seconds. The recorded size shows whether any frame reached the encoder.
function Invoke-RecordTest($Capture) {
    $record = [Windows.Media.Capture.MediaStreamType]::VideoRecord
    $props = @($Capture.VideoDeviceController.GetAvailableMediaStreamProperties($record))
    $pick = $props | Where-Object { $_.Width -eq $Width -and $_.Height -eq $Height } | Select-Object -First 1
    if ($pick) {
        Write-Log ("SetMediaStreamPropertiesAsync VideoRecord {0} {1}x{2}" -f $pick.Subtype, $pick.Width, $pick.Height)
        Wait-Action ($Capture.VideoDeviceController.SetMediaStreamPropertiesAsync($record, $pick))
    }
    $encodingProfile = [Windows.Media.MediaProperties.MediaEncodingProfile]::CreateMp4([Windows.Media.MediaProperties.VideoEncodingQuality]::HD720p)
    $encodingProfile.Audio = $null
    $stream = New-Object Windows.Storage.Streams.InMemoryRandomAccessStream
    Write-Log 'StartRecordToStreamAsync ...'
    Wait-Action ($Capture.StartRecordToStreamAsync($encodingProfile, $stream))
    Write-Log 'StartRecordToStreamAsync OK - recording'
    Start-Sleep -Seconds $Seconds
    Write-Log 'StopRecordAsync ...'
    Wait-Action ($Capture.StopRecordAsync())
    Write-Log ("recorded {0} bytes in {1} s" -f $stream.Size, $Seconds)
    $size = $stream.Size
    if ($SavePath -and $size -gt 0) {
        try {
            $dr = New-Object Windows.Storage.Streams.DataReader($stream.GetInputStreamAt(0))
            $loaded = Wait-Operation ($dr.LoadAsync([uint32]$size)) ([uint32])
            $bytes = New-Object byte[] $loaded
            $dr.ReadBytes($bytes)
            [System.IO.File]::WriteAllBytes($SavePath, $bytes)
            $dr.Dispose()
            Write-Log ("saved {0} bytes to {1}" -f $loaded, $SavePath)
        }
        catch { Write-Log ('save failed ' + (Get-ErrorText $_)) }
    }
    $stream.Dispose()
    if ($size -gt 4096) { return 'RECORDED-DATA' }
    return 'RECORDED-NO-DATA'
}

# --- 0. privacy consent (report only) ----------------------------------------------------------
$consentBase = 'SOFTWARE\Microsoft\Windows\CurrentVersion\CapabilityAccessManager\ConsentStore\webcam'
foreach ($key in @("HKLM:\$consentBase", "HKCU:\$consentBase", "HKCU:\$consentBase\NonPackaged")) {
    $value = (Get-ItemProperty -Path $key -Name Value -ErrorAction SilentlyContinue).Value
    Write-Log ("consent {0} = {1}" -f $key, $(if ($null -eq $value) { '<not set>' } else { $value }))
}

$capture = $null
$reader = $null
$result = 'FAILED'
$photoResult = ''
Write-AvsSnapshot 'before-init'
try {
    # --- 1. find the back camera ---------------------------------------------------------------
    $devices = Wait-Operation ([Windows.Devices.Enumeration.DeviceInformation]::FindAllAsync(
        [Windows.Devices.Enumeration.DeviceClass]::VideoCapture)) ([Windows.Devices.Enumeration.DeviceInformationCollection])
    $device = $null
    foreach ($d in $devices) {
        $panel = if ($d.EnclosureLocation) { $d.EnclosureLocation.Panel } else { 'n/a' }
        Write-Log ("device '{0}' panel={1} enabled={2} id={3}" -f $d.Name, $panel, $d.IsEnabled, $d.Id)
        if (-not $device -and $d.EnclosureLocation -and $d.EnclosureLocation.Panel -eq [Windows.Devices.Enumeration.Panel]::Back) {
            $device = $d
        }
    }
    if (-not $device) { $device = $devices | Where-Object { $_.Name -match 'Back' } | Select-Object -First 1 }
    if (-not $device) { throw 'no back camera found' }
    Write-Log ("using '{0}'" -f $device.Name)

    # Frame-source groups (needed for MediaFrameReader). On this phone FindAllAsync returns none for the
    # AVS camera (2026-12-01), so the test falls back to recording into memory, which drives the same
    # AVStream pin path (acquire -> Configure Sensor/VFE -> StartVideo).
    # (MediaFrameSourceGroup.FindAllAsync() returned 0 groups here on 2026-12-01 - mc-debug run.)

    # --- 2. initialise: video only, exclusive, CPU memory, no profile ---------------------------
    $settings = New-Object Windows.Media.Capture.MediaCaptureInitializationSettings
    $settings.VideoDeviceId = $device.Id
    $settings.StreamingCaptureMode = [Windows.Media.Capture.StreamingCaptureMode]::Video
    $settings.SharingMode = [Windows.Media.Capture.MediaCaptureSharingMode]::ExclusiveControl
    $settings.MemoryPreference = [Windows.Media.Capture.MediaCaptureMemoryPreference]::Cpu
    $capture = New-Object Windows.Media.Capture.MediaCapture
    Write-Log 'InitializeAsync ...'
    Wait-Action ($capture.InitializeAsync($settings))
    Write-Log 'InitializeAsync OK'

    # --- 3. what the camera advertises ---------------------------------------------------------
    foreach ($kind in @('VideoPreview', 'VideoRecord', 'Photo')) {
        try {
            $props = $capture.VideoDeviceController.GetAvailableMediaStreamProperties([Windows.Media.Capture.MediaStreamType]::$kind)
            Write-Log ("{0}: {1} format(s)" -f $kind, @($props).Count)
            $max = if ($kind -eq 'VideoRecord') { 12 } else { 1000 }   # all preview formats; record has ~100
            foreach ($p in ($props | Select-Object -First $max)) {
                $fps = if ($p.FrameRate -and $p.FrameRate.Denominator) { '{0:N2}' -f ($p.FrameRate.Numerator / $p.FrameRate.Denominator) } else { '-' }
                Write-Log ("  {0} {1}x{2} fps={3}" -f $p.Subtype, $p.Width, $p.Height, $fps)
            }
        }
        catch { Write-Log ("{0}: {1}" -f $kind, (Get-ErrorText $_)) }
    }

    # --- 4. frame sources -----------------------------------------------------------------------
    $source = $null
    foreach ($s in (Get-FrameSources $capture)) {
        Write-Log ("source {0}: kind={1} stream={2} formats={3}" -f $s.Info.Id, $s.Info.SourceKind, $s.Info.MediaStreamType, @($s.SupportedFormats).Count)
        if ($s.Info.SourceKind -eq [Windows.Media.Capture.Frames.MediaFrameSourceKind]::Color) {
            if (-not $source -or $s.Info.MediaStreamType -eq [Windows.Media.Capture.MediaStreamType]::VideoPreview) { $source = $s }
        }
    }
    if (-not $source) {
        if ($Photo) {
            Write-Log 'no frame sources: photo only'
            try { $photoResult = Invoke-PhotoCapture $capture } catch { $photoResult = 'PHOTO-FAILED'; Write-Log ('ERROR photo ' + (Get-ErrorText $_)) }
            Write-AvsSnapshot 'after-photo'
            $result = 'NO-READER'
            return
        }
        Write-Log 'no frame sources: recording to memory instead'
        $result = Invoke-RecordTest $capture
        return
    }
    Write-Log ("reader source: stream={0}" -f $source.Info.MediaStreamType)
    $format = $source.SupportedFormats | Where-Object { $_.VideoFormat.Width -eq $Width -and $_.VideoFormat.Height -eq $Height } | Select-Object -First 1
    if ($format) {
        Write-Log ("SetFormatAsync {0} {1}x{2}" -f $format.Subtype, $format.VideoFormat.Width, $format.VideoFormat.Height)
        Wait-Action ($source.SetFormatAsync($format))
        $script:PreviewSize = @($format.VideoFormat.Width, $format.VideoFormat.Height)
    }
    else {
        $offered = ($source.SupportedFormats | ForEach-Object { '{0}x{1}' -f $_.VideoFormat.Width, $_.VideoFormat.Height } | Select-Object -Unique) -join ', '
        # An explicit preview size must not silently fall back to another format.
        if ($script:ExplicitPreview) { throw ("no reader format {0}x{1}; offered: {2}" -f $Width, $Height, $offered) }
        $current = $source.CurrentFormat
        Write-Log ("no {0}x{1} format; keeping {2} {3}x{4} (offered: {5})" -f $Width, $Height, $current.Subtype, $current.VideoFormat.Width, $current.VideoFormat.Height, $offered)
        $script:PreviewSize = @($current.VideoFormat.Width, $current.VideoFormat.Height)
    }

    # --- 5. start the reader and poll ----------------------------------------------------------
    $reader = Wait-Operation ($capture.CreateFrameReaderAsync($source)) ([Windows.Media.Capture.Frames.MediaFrameReader])
    Write-Log 'MediaFrameReader.StartAsync ...'
    $status = Wait-Operation ($reader.StartAsync()) ([Windows.Media.Capture.Frames.MediaFrameReaderStartStatus])
    Write-Log ("StartAsync status = {0}" -f $status)
    if ($status -ne [Windows.Media.Capture.Frames.MediaFrameReaderStartStatus]::Success) { throw "reader start status $status" }

    $frames = 0
    $times = New-Object System.Collections.Generic.List[double]   # SystemRelativeTime, ms
    $lastTicks = -1
    $polls = 0; $repeats = 0
    $readerStart = Get-Date
    $deadline = $readerStart.AddSeconds($Seconds)
    $photoDone = -not $Photo
    while ((Get-Date) -lt $deadline) {
        if (-not $photoDone -and ((Get-Date) - $readerStart).TotalSeconds -ge $PhotoAfterSec) {
            $photoDone = $true
            Write-Log ("frames before the photo: {0}" -f $frames)
            Write-AvsSnapshot 'preview'
            try { $photoResult = Invoke-PhotoCapture $capture }
            catch { $photoResult = 'PHOTO-FAILED'; Write-Log ('ERROR photo ' + (Get-ErrorText $_)) }
            Write-AvsSnapshot 'after-photo'
            $framesAtPhoto = $frames
        }
        $polls++
        $frame = $reader.TryAcquireLatestFrame()
        if ($frame) {
            $rel = $frame.SystemRelativeTime
            # IReference<TimeSpan> arrives as TimeSpan (PowerShell unwraps the nullable) or $null.
            $ticks = if ($null -ne $rel) { ([TimeSpan]$rel).Ticks } else { -2 }
            if ($ticks -ne $lastTicks -or $ticks -eq -2) {
                $lastTicks = $ticks
                $frames++
                if ($ticks -ge 0) { $times.Add($ticks / 10000.0) }
                $bmp = $frame.VideoMediaFrame.SoftwareBitmap
                if ($frames -eq 1) {
                    if ($bmp) { Write-Log ("first frame {0}x{1} {2} duration={3}" -f $bmp.PixelWidth, $bmp.PixelHeight, $bmp.BitmapPixelFormat, $frame.Duration) }
                    else { Write-Log 'first frame (no SoftwareBitmap)' }
                }
                if ($SaveFrame -and $frames -eq $SaveFrameIndex -and $bmp) {
                    try { $n = Save-BitmapJpeg $bmp $SaveFrame; Write-Log ("saved frame {0} as JPEG ({1} bytes) to {2}" -f $frames, $n, $SaveFrame) }
                    catch { Write-Log ('save frame failed ' + (Get-ErrorText $_)) }
                }
                if ($bmp) { $bmp.Dispose() }
            }
            else { $repeats++ }
            $frame.Dispose()
        }
        Start-Sleep -Milliseconds 5
    }
    Write-Log ("frames acquired in {0} s: {1} (polls {2}, same frame returned again {3})" -f $Seconds, $frames, $polls, $repeats)
    if ($Photo -and $null -ne $framesAtPhoto) { Write-Log ("frames after the photo: {0}" -f ($frames - $framesAtPhoto)) }
    Write-AvsSnapshot 'end'
    if ($times.Count -ge 2) {
        $span = $times[$times.Count - 1] - $times[0]
        $gaps = for ($i = 1; $i -lt $times.Count; $i++) { $times[$i] - $times[$i - 1] }
        $sorted = $gaps | Sort-Object
        Write-Log ("frame timestamps: {0} frames over {1:N0} ms = {2:N2} fps; gap min {3:N1} / median {4:N1} / max {5:N1} ms" -f
            $times.Count, $span, (($times.Count - 1) * 1000.0 / $span), $sorted[0], $sorted[[int]($sorted.Count / 2)], $sorted[-1])
    }
    $result = if ($frames -gt 0) { 'FRAMES' } else { 'STARTED-NO-FRAMES' }
}
catch {
    Write-Log ('ERROR ' + (Get-ErrorText $_))
}
finally {
    if ($reader) {
        try { Wait-Action ($reader.StopAsync()) 30; Write-Log 'reader stopped' } catch { Write-Log ('StopAsync ' + (Get-ErrorText $_)) }
        $reader.Dispose()
    }
    if ($capture) { $capture.Dispose(); Write-Log 'MediaCapture disposed' }
    Write-AvsSnapshot 'disposed'
    if ($photoResult) { $result = '{0} {1}' -f $result, $photoResult }
    Write-Log ("RESULT {0}" -f $result)
}
