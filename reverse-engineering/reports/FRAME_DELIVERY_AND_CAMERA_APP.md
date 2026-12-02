# Frame delivery and the Windows Camera app (2026-12-02)

Labels: `[V]` decompiled / SDK header; `[HW]` phone evidence; `[H]` hypothesis.

Setup for both parts:
- sensor driver v0.5.2;
- patched AVS (`oem209.inf`, CPP temporal denoise off, `CPP_TNR_FIX_OPTIONS.md` §10);
- `EnableCppByPass` removed.

## 1. Frame delivery: where ~18.6 fps becomes ~3.5 fps

**Result:** the driver delivers about 18 fps to Media Foundation. The frames are lost above the driver, in user mode.

### MP4 sample timing `[HW]`

The sample tables were read with a box parser (`stts`, `stsz`, `stss`).

`testing/logs/camtrace-2026-12-02-avspatch/avspatch-rec2.mp4`:
- 36 samples in 10.29 s.
- The first 5 deltas are 54 ms, the sensor interval (53,691 µs).
- After that every delta is a whole multiple of it: 268 / 322 / 376 / 429 ms, i.e. 5–8 sensor frames.
- 31 of the 36 samples are sync frames.

`testing/logs/camtrace-2026-12-02-cppbypass/cppbypass-rec2.mp4`:
- 54 samples in 10.50 s.
- Pairs of 54 ms, then a gap of 6–8 frames.

What this shows:
- Samples keep their real sensor timestamps, and frames in between are dropped.
- An initial burst followed by a steady consumer-paced rate is the pattern of a short queue in front of a slow stage.

### AVS side `[V]` + `[HW]`

**The fps counter.** `CPin::NotifyFrameCompleted` (`FUN_140017d90`) counts calls from `CPin::SendOutFrame` (`FUN_140017c30`). `SendOutFrame` hands a frame to KS (`KsStreamPointerDelete`), then calls the counter. About every 10 s the counter logs `Pin [%s] fps: %d`.
- Patched-AVS recording 2: **"Pin [WPB_VIDEO] fps: 18."** (`decoded-live30b.txt`).
- CPP-bypass recording 2: "fps: 17." (`decoded-live29b.txt`).

**No buffer starvation.** At stop, `CPin::CleanupPinReferences` returned **8** empty ("zero-length") KS frames still queued at the pin, in both runs.

**No VFE drop.**
- Frame-drop pattern `0x3fffffff`, period 29, for a requested 33,333 µs interval. The sensor runs at 53,691 µs, so every frame is kept.
- The CPP processed 189 / 195 frames per recording.

**Other details:**
- The pin surface is SYSTEM memory.
- NV12 2560×1440, 5,529,600 bytes per frame.
- AVS allocates 5 + 5 + 3 internal buffers for `WPB_VIDEO`.

### User-mode side `[H]`

Between AVS and the MP4 sit Frame Server (running during capture), the MediaCapture record sink, scaling from 2560×1440 to 1280×720 (the test uses `MediaEncodingProfile.CreateMp4(HD720p)`), H.264 encoding and the MP4 sink.

- One of these stages takes ~320–380 ms per frame.
- The phone reports a Qualcomm Adreno 430 GPU driver (11.18.1067.0). It is not known whether scaling or encoding runs on the GPU or on the CPU.
- The phone has 8 cores at up to 1958 MHz (Snapdragon 810).

### Next tests (need approval)

- Record with a smaller camera format: a 1280×720 NV12 VideoRecord format, if offered, so nothing is scaled. Check whether the MP4 rate rises.
- Run `typeperf` for CPU load during a recording.
- An MP4 profile at the camera's own size, for comparison.

## 2. Windows Camera app (2026.2608.1.0): still no preview

Trace: `testing/logs/camtrace-2026-12-02-cameraapp/` (`camtrace-live31app.etl`, `decoded-live31app.txt`). The app was opened by the user, and the trace covers 25 s.

**Result `[HW]`:**
- 9 filter instances, roughly one every 1.5–2.9 s.
- **0 pin state changes** (no ACQUIRE).
- No crash.
- Same as the 2026-12-01 result; the CPP fix doesn't change it.

**Per instance `[HW]`, property IDs checked in the SDK `ksmedia.h` `[V]`:**
1. SET Extended HISTOGRAM (31), PROFILE (34), PHOTOCONFIRMATION (23), FLASHMODE (9) and OPTIMIZATIONHINT (10): all succeed.
2. ~100 GETs.
3. GET Extended **FOCUSMODE (13) returns `STATUS_NOT_SUPPORTED`**. AVS logs `bAutoFocusSupport 0`.

**Comparison with the 2020 app** (`camtrace-2026-11-30/decoded-live16.txt`, which reached preview):
- **The first 105 property calls and results are identical.**
- The 2020 app also got `STATUS_NOT_SUPPORTED` for FOCUSMODE. It then continued with more GETs and moved `WPB_PREVIEW` to ACQUIRE / RUN.
- The 2026 app stops after GET CAMERACONTROL[0] (pan) and reopens the device.
- So the driver answers both apps the same. The failure point lies outside these calls.

**Frame-source groups `[HW]`:**
- `MediaFrameSourceGroup.FindAllAsync()` returns **0 groups**.
- Yet `DeviceInformation.FindAllAsync(MediaFrameSourceGroup.GetDeviceSelector())` matches the "QC Back Camera" interface (KSCATEGORY_VIDEO_CAMERA; the selector's `WinPhone8CameraFlags` test passes).
- `MediaCapture.FrameSources` is empty after `InitializeAsync` (`MediaCapture-Test.ps1` logs "no frame sources").
- So Windows finds the camera, but fails to build a frame-source group from it.
- Current Camera app versions are expected to rely on frame sources `[H]`. That would explain why the 2020 app worked (classic preview) and the 2026 app does not `[H]`.

**Next:** see §3. The group is missing because Windows never published this camera's sensor-group data.

## 3. Why Windows builds no frame-source group

Short answer: `MediaFrameSourceGroup` is built from a **sensor-group property set**, which Windows' FrameServerMonitor service writes onto the camera interface. For this camera that set does not exist. Every frame-source API therefore fails with `MF_E_NOT_AVAILABLE` (0xC00D36D6). The driver's normal device-source path is healthy.

### Phone evidence `[HW]`

- **`SensorGroupProbe`** (`drivers/camera/tests/sensorgroup-probe/`, read-only; output in `testing/logs/mftrace-2026-12-02/sensorgroup-probe-before.txt`):
  - `MFCreateSensorGroup(back camera link)` returns **0xC00D36D6 `MF_E_NOT_AVAILABLE`**. This is the same HRESULT that `MediaFrameSourceGroup.FromIdAsync` throws, and `Windows.Media.dll` imports `MFCreateSensorGroup`.
  - `MFCreateDeviceSource` succeeds. It gives 3 streams: `PINNAME_VIDEO_PREVIEW` (19 NV12 types), `PINNAME_IMAGE` (20) and `PINNAME_VIDEO_CAPTURE` (104). Each has `MF_DEVICESTREAM_ATTRIBUTE_FRAMESOURCE_TYPES` = 1 (Color).
- **No sensor-group data is published.**
  - The camera interface has none of the properties in the sensor-group set (fmtid `{38493990-A3E4-4174-9FB6-DD32138AA02A}`, pids 0–25).
  - `HKLM\SOFTWARE\Microsoft\Windows Media Foundation\FrameServer\SensorGroups` is empty. Phone clock: it was last written 2026-12-01 20:53, before the current boot at 22:16.
- **FrameServerMonitor service:**
  - Start type Manual, started by triggers. It runs as LocalSystem and is currently STOPPED.
  - Triggers: an RPC interface, three custom state events, and interface arrival for KSCATEGORY_VIDEO_CAMERA and KSCATEGORY_SENSOR_CAMERA.
  - No crash events (Application log IDs 1000–1002).
  - Windows 11 does not log service start/stop, so it is unknown when it last ran.
- **Only three binaries can touch this property set.** A byte scan of 5243 System32 files found the fmtid in `FrameServerClient.dll`, `FrameServerMonitor.dll` and `mfsensorgroup.dll` only. `FrameServer.dll` itself does not contain it.

### Static analysis `[V]`

Phone binaries 10.0.22000.1, copied read-only to `reverse-engineering/phone-system-binaries/22000-arm64/` (Microsoft binaries, do not redistribute).

- **`MFSensorGroup.dll` `MFCreateSensorGroup` (RVA 0x28950) only reads; it never builds a group.**
  - It returns 0xC00D3EA2 if the interface is disabled.
  - Otherwise it reads the published slots from the interface. The validator (`FUN_180020878`) needs:
    - slot 3: a 0x60-byte header;
    - slot 4: the symbolic link;
    - slot 6: the device blob;
    - slot 13: the ID;
    - `header[0x58]` equal to the slot-6 size.
  - If any of these is missing it returns `MF_E_NOT_AVAILABLE`. It retries for 5 s (or 30 s) only when `DEVPKEY_Device_LastArrivalDate` is present.
- **`FrameServerMonitor.dll` is the publisher for local cameras.** This corrects an earlier note: the `FUN_180027538` path serves only network and virtual cameras.
  - **Service start (`FUN_18000cb00`):**
    1. Creates the ID manager (`MFCreateSensorGroupIdManager`).
    2. Registers PnP notifications for KSCATEGORY_SENSOR_CAMERA, KSCATEGORY_VIDEO_CAMERA and `{588C8D20-C0E3-4FD3-B511-8F2F692156F8}`.
    3. Calls `MFInitializeSensorGroupStore`.
    4. Runs a full rescan (`FUN_18000ff90`), or an incremental one (`FUN_18000ec48`) when the ID manager reports earlier state.
  - **Rescan (`FUN_18000ff90` → `FUN_180011bf0`):**
    - Lists the present interfaces of KSCATEGORY_VIDEO_CAMERA, then KSCATEGORY_SENSOR_CAMERA.
    - Interfaces whose reference string is `{F5E9E279-06E1-4094-96C4-B43B37852EB2}` (virtual cameras) go elsewhere. All others, including `{5584F823…}` here, go to `FUN_180011fe8`.
  - **Per interface (`FUN_180011fe8` → `FUN_180012508`):**
    1. Builds the group through the sensor-group store.
    2. Compares the new header (slot 3, plus a 32-byte hash) with the one published on the interface.
    3. If they differ, or nothing is published, calls `MFCreateSensorGroupById` and publishes the set (via `CM_Set_Device_Interface_PropertyW`). It then writes a string ID to `{B3E34238-3393-4BD0-ADFC-39DC9E32BCF1},16`.
  - **Errors per interface are only logged to WPP**, and the loop continues. Nothing reaches the event log.
- **WPP:** the DLL registers 13 control GUIDs, `{000000xx-0DC9-401D-B9B8-05E4ECA4977E}` with xx = 00–09 and 10–12. The message GUID is `{ACEBEA0B-795A-35FA-89D8-6C1991B37ADD}`. There is no TMF, but the message numbers match the decompiled call sites:

  | Message | Meaning |
  |---|---|
  | 0x14 | ID manager failed |
  | 0x15–0x17 | notification registration failed |
  | 0x18 | store initialisation failed |
  | 0x1B | rescan failed |
  | 0xC4 | one interface failed (verbose) |
  | 0xC6 | building / comparing the group failed |
  | 0xC7 | `MFCreateSensorGroupById` failed |
  | 0xC8 | interface query failed |
  | 0xC9 | publish failed |
  | 0xCA / 0xCB | ID property failed |
  | 0xD5 | store could not create a builder for the link |

### Conclusion

- **Root cause `[V]+[HW]`:** no sensor-group property set is published, so:
  - `MFCreateSensorGroup` returns `MF_E_NOT_AVAILABLE`;
  - `MediaFrameSourceGroup.FindAllAsync` finds 0 groups and `FromIdAsync` fails;
  - `MediaCapture.FrameSources` is empty;
  - the 2026 Camera app keeps reopening the device `[H]`.
- **Why FrameServerMonitor has not published it — confirmed `[HW]+[V]`:** building the group fails on the camera's profile registry keys. Details below.

### Trace result: FrameServerMonitor started under a trace (2026-12-02) `[HW]`

The user approved the run. Steps: `logman` with `drivers/camera/tests/mftrace-providers-fsm.txt`, then `sc.exe start FrameServerMonitor`, then `logman stop`. Files are in `testing/logs/mftrace-2026-12-02/`: `mftrace-fsm1.etl`, the decoded `mftrace-fsm1-wpp.txt`, and `mftrace-fsm1.csv`.

- **The service ran its full rescan and reached the back camera, but publishing failed.** The start sequence itself ended with S_OK:

  ```
  11:12:07.257 [FSM 0x11] service start: begin
  11:12:07.277 [FSM 0xD4] compare: begin for link \\?\DISPLAY#QCOM_AVStream_8994#...\{5584F823-...}
  11:12:08.376 [MFSG-PP 0x60] RegOpenKeyExW(interface key, profile name) failed: profile=KSCAMERAPROFILE_HighQualityPhoto,0
  11:12:08.378 [FSM 0xC7] interface: MFCreateSensorGroupById failed hr=80070002
  11:12:08.378 [FSM 0xC4] class pass: interface failed (ignored) hr=80070002 s=...{5584F823-...}
  11:12:08.379 [FSM 0x1F] service start: done hr=00000000
  ```

- Between the 0x60 and 0xC7 lines, the `MFSensorGroup.dll` messages unwind exactly along the static call chain:
  - profile parser: 116 → 96 → 97 → 123;
  - sensor group: 286 → 297;
  - sensor-group file: 136 → 124.
- After the run, `SensorGroupProbe` still returns `MF_E_NOT_AVAILABLE` (`sensorgroup-probe-after-fsm.txt`). FrameServerMonitor stays running, which is its normal state.
- **Decoding.** Microsoft publishes no TMFs, so they were rebuilt from the decompiled call sites:
  - `reverse-engineering/tools/make_fsm_tmf.py` writes `frameservermonitor.tmf`: 87 FrameServerMonitor messages, GUID `{ACEBEA0B-795A-35FA-89D8-6C1991B37ADD}`.
  - `mfsensorgroup-profileparser.tmf` holds one message: GUID `0d38f1c2-df01-332c-f540-9d272e173274`, id 96. Its only argument is a wide string, taken from the call site at 0x180054ddc → `TraceMessage`.
  - `tmfdir/` holds both under their GUID names, for `tracefmt -p`.

### Why the profile key cannot be opened `[V]+[HW]`

- **Static `[V]`** (`MFSensorGroup.dll` 10.0.22000.1):
  - `MFCreateSensorGroupById` → … → `ProfileParserInf::GatherProfile` (`FUN_1800554e0`). This function reads the interface value `OEMCameraProfiles`, splits it at `;`, and calls `FUN_180054cf0` for each entry.
  - `FUN_180054cf0` copies the entry (at most 260 characters) and calls `RegOpenKeyExW(Device Parameters key, entry)`.
    - On failure it logs message 0x60 with the name and returns `HRESULT_FROM_WIN32(error)`. Here 0x80070002 = `ERROR_FILE_NOT_FOUND`.
    - One profile that cannot be opened aborts the whole group.
  - After a successful open it reads `Disabled`, then checks that the pins the profile type needs exist (for example preview + capture, or preview + image).
- **Phone registry `[HW]`** (back camera, `…\{5584F823…}\Device Parameters`):
  - `OEMCameraProfiles = KSCAMERAPROFILE_HighQualityPhoto,0;KSCAMERAPROFILE_HighQualityPhoto,1;KSCAMERAPROFILE_PhotoSequence,0;KSCAMERAPROFILE_PhotoSequence,1;KSCAMERAPROFILE_VideoRecording,0;KSCAMERAPROFILE_VideoRecording,1;{5958BB0B-4B0C-4D26-965F-73B482CC7302},0;{47E82A25-8210-457A-9E1A-84C3C7C19854},0`
  - The profile subkeys have padded names, for example `KSCAMERAPROFILE_HighQualityPhoto      , 0` and `{5958BB0B-…} , 0`. No subkey has exactly a listed name.
  - The front camera's keys are padded the same way, for example `KSCAMERAPROFILE_PhotoSequence   , 0`.
- **Source:** the Qualcomm INF writes the names this way. In our repackaged copy `drivers/camera/build/avs-patch/package/qccamavs.wp638994.inf`, section `[QCCamAvs.Reg.BackSensor]`:
  - line 117 sets `OEMCameraProfiles` without spaces;
  - line 120 onward create `"KSCAMERAPROFILE_HighQualityPhoto      , 0\PINNAME_IMAGE"` and so on;
  - the front section (line 240 onward) uses `"KSCAMERAPROFILE_HighQualityPhoto, 0\…"`.
- It is not known whether Windows 10 Mobile accepted these names, for example by trimming them `[H]`.

### Fix options (each needs approval)

**A. Quick test: registry copies (`drivers/camera/tests/Fix-CameraProfileKeys.ps1`).**
- **What it does:** copies each padded profile subkey tree to the exact name listed in `OEMCameraProfiles`. The originals stay. `-Undo` removes only exact-name keys that still have a padded twin.
- **Dry run on the phone** (read-only, 2026-12-02): 8 copies for the back camera and 6 for the front. All of them have the expected pins:
  - photo profiles: IMAGE + VIDEO_PREVIEW;
  - video profiles and the two custom high-frame-rate profiles: VIDEO_CAPTURE + VIDEO_PREVIEW.
- **Steps:**
  1. Run `Fix-CameraProfileKeys.ps1 -Apply`.
  2. Restart FrameServerMonitor under the same trace (`sc.exe stop`, then `sc.exe start`).
  3. Run `SensorGroupProbe.exe` and `FrameSourceGroup-Check.ps1`.
  4. Open the Camera app.
- The parser's later checks may still fail: `Disabled`, pin requirements, or the pins' `MediaCount` / `Media` strings. The same trace would show the next failing message.

**B. Permanent: fix the INF.** In our AVS package, write the profile subkeys under exactly the names in `OEMCameraProfiles`, with no spaces. Then rebuild, sign and reinstall (approval). This is needed for a clean install even if A works.

**C. Fallback, if the profile contents fail to parse:** remove `OEMCameraProfiles`. In the static reading, the parser then returns success with no INF profiles `[V]`; this is not tested. The app would lose profile-based mode selection.

The earlier last-resort idea (a LocalSystem helper calling MFSensorGroup's own builder) is no longer needed.

### Result of option A (applied 2026-12-02, user approved) `[HW]`

- `Fix-CameraProfileKeys.ps1 -Apply` created the 14 exact-name copies (8 back, 6 front). A second dry run reports every listed profile as `ok`.
- FrameServerMonitor was then restarted under the same trace (`mftrace-fsm2.etl`, decoded `mftrace-fsm2-wpp.txt`):
  - no 0xC7 publish failure and no profile-parser 0x60 message any more;
  - the profile parser now logs message 108 eight times (once per back-camera profile) and message 72 sixteen times (2 pins × 8 profiles). Their exact meaning is not decoded.
- **`SensorGroupProbe` (`sensorgroup-probe-after-keyfix.txt`):**
  - `MFCreateSensorGroup` returns S_OK: "QC Back Camera", 1 device, 3 output streams (PREVIEW / IMAGE / VIDEO_CAPTURE, all Color).
  - `IMFSensorGroup::CreateMediaSource` succeeds.
- **`FrameSourceGroup-Check.ps1` (`framesourcegroup-check-after-keyfix.txt`):**
  - `MediaFrameSourceGroup.FindAllAsync` returns **1 group**, "QC Back Camera", with 3 sources: Color/VideoPreview, Image/Photo and Color/VideoRecord.
  - `FromIdAsync` returns the group with 3 sources.
- **So the missing frame-source group is fixed** by exact profile key names. The front camera has no group; its interface does not appear in either rescan.
- Still open:
  - whether the published group survives a reboot (the registry copies do);
  - installing the permanent INF fix (option B). It is built as AVS package 1.0.0.2; see below.

### Option B built: AVS package 1.0.0.2 (2026-12-02)

- **Generator:** `drivers/camera/tools/gen_avs_patch.py` now removes the padding in the 14 profile key names (127 `HKR` lines). It then checks that each section's `OEMCameraProfiles` entries equal its profile subkey names exactly.
- **Evidence for the format `[V]`:** the INF's own reference comment documents the subkey format as `[Profile GUID],[Profile Index]\[PINNAME GUID]`, example `KSCAMERAPROFILE_HighQualityPhoto,0\PINNAME_IMAGE` (original INF, line 471).
- **Verifier:** `drivers/camera/tests/verify_avs_patch.py` accepts only DriverVer, the Reboot line and these renames, and repeats the key check. `build-avs-patch.ps1`: PASS.
- **Package contents:**
  - DriverVer `12/02/2026, 1.0.0.2`.
  - The signed `qccamavs8994.sys` is byte-identical to 1.0.0.1 (SHA-256 `076511AB…`). Only the INF and the catalog change.
  - The catalog lists the new INF's SHA-1 and SHA-256.
- **Installer:** `Install-AvsPatch.ps1` now upgrades over an earlier patched package and keeps the first `rollback.json`. On the phone that file points to the original WOA INF.
- **Install test plan (needs approval):**
  1. Run `Fix-CameraProfileKeys.ps1 -Undo`, so that the exact-name keys must come from the INF.
  2. Copy the package over `C:\Data\Lumia950XLSensor-Stage2\avs-patch` and run `Install-AvsPatch.ps1`.
  3. Reboot (the INF has a Reboot directive).
  4. Check:
     - `Check-AvsPatch.ps1` reports driver 1.0.0.2;
     - `Fix-CameraProfileKeys.ps1` (dry run) reports every profile `ok`;
     - `SensorGroupProbe` and `FrameSourceGroup-Check.ps1` find 1 group after the reboot.

### Option B installed (2026-12-02, user approved) `[HW]`

Logs: `testing/logs/mftrace-2026-12-02/avs-1.0.0.2-install.txt` and the `after-avs-1.0.0.2-reboot-*.txt` files.

- **Before the install:** `Fix-CameraProfileKeys.ps1 -Undo` removed the 14 registry copies. A dry run then listed every exact-name key as missing.
- **Install:**
  - All package hashes on the phone matched the manifest.
  - `Install-AvsPatch.ps1` took the upgrade path: "1.0.0.1 -> 1.0.0.2; keeping rollback record". The rollback record points to the original WOA INF.
  - The package was published as `oem210.inf`. devcon reported that a reboot was required.
  - Right after the install, before the reboot, all 14 exact-name keys existed. They were written by the INF.
- **After the reboot:**
  - `Check-AvsPatch.ps1`: PATCHED build, `oem210.inf` version 1.0.0.2, device OK.
  - Every listed profile key exists under its exact name.
  - Each exact-name key holds the same values as its padded twin (0 differences in 14 keys).
- **Frame-source group not testable on this boot:**
  - The reboot was not armed (`AvsProbeArmed` = 0), so the sensor probe did not run.
  - The camera interface was not enabled: the frame-source selector (which tests `System.Devices.InterfaceEnabled`) matched no device.
  - An earlier note here read the missing `DeviceClasses\…\#{ref}\Control` key as "not linked". That is not a valid sign: the key is also missing on the armed boot below, where the camera works.
  - So `MFCreateSensorGroup` returns 0xC00D3EA2, the "interface disabled" path seen in static analysis. `MFCreateDeviceSource` returns 0x80070003, and the frame-source selector matches no device.
  - This is the expected state of a probe-off boot `[H]`, not a key problem: the keys are present and correct.

### Armed boot with 1.0.0.2: the group is there (2026-12-02, user approved) `[HW]`

Logs: `testing/logs/mftrace-2026-12-02/*armed-boot*.txt`.

- **Boot:** `AvsProbeArmed` was set to 1, then a clean `shutdown /r`. The boot at 02:47:42 (phone clock) consumed the arm (value back to 0).
- **`SensorGroupProbe`:**
  - `MFCreateSensorGroup` returns S_OK: "QC Back Camera", 1 device, 3 output streams (PREVIEW / IMAGE / VIDEO_CAPTURE).
  - `MFCreateDeviceSource` returns 19 / 20 / 104 types, and `IMFSensorGroup::CreateMediaSource` succeeds.
- **`FrameSourceGroup-Check.ps1`:**
  - `FindAllAsync` returns **1 group** with 3 sources (Color/VideoPreview, Image/Photo, Color/VideoRecord).
  - The selector matches the camera (`enabled=True`).
  - `FromIdAsync` returns 3 sources.
- **What this proves:**
  - With only the INF-written profile keys (the registry copies were removed before the install), the camera has a frame-source group after a reboot.
  - Not verified: whether FrameServerMonitor rebuilt the group on this boot or the set published at 11:57 was kept. Either way, the keys it reads are identical in name and value to the ones it built that set from, so a rebuild gives the same input.
- **Status:** the frame-source group fix (option B, AVS package 1.0.0.2) is installed and verified on the phone. The Store Camera app still cannot run on build 22000 (§4).

### MediaFrameReader through the frame-source group (same armed boot, user approved) `[HW]`

Client: `drivers/camera/tests/MediaCapture-Test.ps1 -Seconds 10 -SaveFrame …`. It now counts each frame once (by `SystemRelativeTime`), reports timestamp statistics, and can save one frame as a JPEG. Files in `testing/logs/mftrace-2026-12-02/`:
- `framereader-test1.txt` (client log);
- `framereader-frame30.jpg`;
- `camtrace-framereader1.etl` with the decoded `decoded-framereader1.txt` (AVS/ISP providers).

- **Frame sources:** `MediaCapture.FrameSources` now lists 3 sources: Color/VideoPreview (19 formats), Image/Photo (20) and Color/VideoRecord (104). Before the fix the list was empty.
- **Reader:** on VideoPreview, NV12 2560×1440, `StartAsync` = Success after 4.4 s. The first frame arrived 2.2 s later: 2560×1440 Nv12, duration 33.3 ms.
- **Frames:** 71 frames in 10 s, each counted once. The median gap between frame timestamps is 53.7 ms (≈ 18.6 fps).
  - The client polls about every 40–70 ms, so it undercounts.
  - The 3.7 s maximum gap is the client converting and saving frame 30 to JPEG while it was not polling.
- **Image:** `framereader-frame30.jpg` (2560×1440, 667 KB) is a sharp view of the ceiling above the phone (tiles, an air vent, a light fitting, a laptop edge), with plausible colour and exposure.
- **Driver:**
  - `WPB_PREVIEW` goes STOP → ACQUIRE → PAUSE → RUN.
  - `CPin::NotifyFrameCompleted` logs "Pin [WPB_PREVIEW] fps: 18".
  - Clean stop: RUN → PAUSE → ACQUIRE → STOP.
  - **This is the first time the preview pin has streamed.** Earlier tests drove only the video pin, through recording.
- **So the frame-source path works end to end for apps that use MediaFrameReader.**

## 4. Windows Camera app 2026.2608.1.0 needs Windows 11 22H2 APIs

With the group in place the app no longer reopens the camera silently. It now shows **"Can't start your camera … 0xA00F429F\<WindowShowFailed\> (0x8007007F)"** (user's photo, 2026-12-02). Whether this dialog also appeared before the key fix is not recorded.

- **Driver side `[HW]`** (`testing/logs/camtrace-2026-12-02-cameraapp-keyfix/`, `camapp2.etl` with the AVS/ISP and MF providers, decoded `decoded-camapp2.txt`):
  - 9 filter instances and the same property calls as in §2;
  - no pin state change.
  - The decoded AVS/ISP log differs from `decoded-live31app.txt` only in object addresses. The driver is not reached any further.
- **Cause of 0x8007007F `[HW]+[V]`:**
  - `0x8007007F` is `ERROR_PROC_NOT_FOUND`.
  - `drivers/camera/tests/Check-AppImports.ps1` (read-only; output `app-imports.txt`) parses the import tables of the app package and its framework packages, then resolves every import on the phone. It finds one missing function: **`MepInterop.Winrt.dll` imports `MFSENSORGROUP.dll!MFCreateCameraControlMonitor` (normal import), and the phone's `MFSensorGroup.dll` 10.0.22000 does not export it** (`GetProcAddress` error 127).
  - The Windows SDK (10.0.26100 `mfidl.h`) declares `MFCreateCameraControlMonitor` only under `NTDDI_VERSION >= NTDDI_WIN10_NI`, i.e. Windows 11 22H2, build 22621 `[V]`.
  - So the loader cannot load `MepInterop.Winrt.dll` on this build. When the app activates it, the activation fails with `HRESULT_FROM_WIN32(ERROR_PROC_NOT_FOUND)` = 0x8007007F, the code in the dialog.
  - The other problems the script lists are access or format errors when loading .NET Native files from `WindowsApps` into the checking process (error 5 / 193). They are not missing functions.
- The app's manifest still declares `MinVersion="10.0.19041.0"`. Its OS check, if any, is not known `[H]`.
- **Conclusion:** this Camera app version cannot run on Windows 11 build 22000, whatever the driver does. The driver-side requirement it exposed (a frame-source group) is now met.
- **Options (user's choice):**
  - test frame sources with our own client (`MediaCapture-Test.ps1`, MediaFrameReader);
  - use an older Camera app version without `MepInterop.Winrt.dll`. The 2020.503.58.0 app reached preview on this phone;
  - move the phone to Windows 11 22H2 or later. This is a large change and the drivers would need re-validation.

### An older Camera app for build 22000 (2026-12-02, downloads user approved)

The user chose the older-app route, with the condition that it must not stop the driver from working on 22H2 and later.

- **Nothing older is stored locally `[HW]`:**
  - The phone's provisioned "2022.2608.1.0" entry is only a 60 KB manifest stub. Its packages are the same 2026.2608.1.0 build.
  - The 2020.503.58.0 app is gone; only a scale-200 resource split is left under `DeletedAllUserPackages`.
  - The PC is x64 and also has 2026.2608.1.0. The WOA folders contain no Camera package.
- **Microsoft's Store still serves older bundles `[V]`:**
  - The Store catalog (`displaycatalog.mp.microsoft.com`, product 9WZDNCRFJBBG) lists every published Camera bundle with its target versions.
  - `drivers/camera/tools/fe3_store_packages.py` asks the Store delivery service (FE3, the protocol the Store client uses) for each package's file, size and SHA-1. With approval it downloads from Microsoft's CDN and checks size and SHA-1.
  - Downloads are in `testing/apps/windows-camera/` (Microsoft's packages: local only, not redistributed). All three carry a valid `CN=Microsoft Corporation` signature (Microsoft Marketplace CA).
- **Import checks:**
  - `drivers/camera/tools/appx_imports.py` lists each package's imports from outside the package, without installing.
  - `drivers/camera/tests/Check-ImportList.ps1 -StaticDir` checks them on the phone against the export tables of `System32` (ARM64) or `SysArm32` (ARM32) and the matching framework packages.
  - Static mode is needed because the phone's SSH PowerShell runs as an x64 (emulated) process, and the ARM32 PowerShell cannot start (no ARM32 .NET).
  - Logs: `testing/logs/cameraapp-2505/`, results in `check-camera-candidates-on-22000.txt`.

| Bundle | Package checked | Store "tested up to" | Missing on 22000 `[HW]` |
|---|---|---|---|
| 2022.2505.2.0 | 2025.2505.2.0 ARM64 | 10.0.22000 | `MFSENSORGROUP!MFCreateCameraControlMonitor` (1 of 597), imported by `MepInterop.Winrt.dll` (normal import) |
| 2022.2501.1.0 | 2025.2501.1.0 ARM32 (its ARM64 build has the same import) | 10.0.22000 | the same function (1 of 589) |
| **2021.105.10.0** | **2021.105.10.0 ARM32** (the bundle has no ARM64 build) | 10.0.19041 | **none (0 of 493, 59 DLLs)**; no `MepInterop`, no `MFSENSORGROUP` imports |

- The two 2025 rows are the controls: the check finds exactly the missing function already known from §4.
- **The Store's "tested up to 10.0.22000" label is not reliable.** Every Camera build from 2025 on imports the 22H2-only function.
- **Candidate: Windows Camera 2021.105.10.0 (ARM32)**, January 2021, MinVersion 10.0.17763.
  - It needs .NET Native Framework/Runtime 2.2 and VCLibs 14.0 ≥ 14.0.26706. All are installed in their ARM32 builds.
  - ARM32 apps run on this phone (Calculator, Your Phone and others are ARM32), and the earlier 2020.503.58.0 app (also ARM32) reached preview.
- **Install script:** `drivers/camera/tests/Set-LegacyCameraApp.ps1`.
  - Dry run by default. It checks the bundle's SHA-256, the Microsoft signature and the ARM32 dependencies.
  - `-Apply` installs over the current app with `Add-AppxPackage -ForceUpdateFromAnyVersion`, after recording the previous state.
  - `-BlockStoreAutoUpdate` sets policy `HKLM\SOFTWARE\Policies\Microsoft\WindowsStore\AutoDownload` = 2. Otherwise the Store would put the 2026 build back. This affects all Store apps.
  - `-Rollback` undoes the policy value if the script set it, then asks the Store to update apps.
  - On build 22621 or later it does nothing: the current Store app has the API there.
  - The dry run on the phone passed: hash, signature and dependencies OK (`legacy-app-dryrun.txt`). Installed the same day (below).
- **22H2 and later `[V]`:**
  - The older app is per-phone app configuration. No driver or INF change is made for build 22000.
  - Lumia950XLSensor/Lumia950XLCamera target `Windows10` (KMDF 1.15 for the sensor driver).
  - The INFs use plain `NTARM64`/`NTarm64` decorations without a build number, and both catalogs are signed for `10_GE_ARM64`.
  - The AVS profile-key fix only renames keys to the format the INF documents.
  - On 22H2+ the current Store app should load, because `MFCreateCameraControlMonitor` exists there. Not tested: no 22H2 device.

### Installed: first Camera-app preview (2026-12-02, user approved) `[HW]`

- `Set-LegacyCameraApp.ps1 -Apply -BlockStoreAutoUpdate` (log `testing/logs/cameraapp-2505/legacy-app-apply.txt`):
  - It checked the hash, the Microsoft signature and the three ARM32 dependencies again: all OK.
  - It recorded the previous state in `C:\Data\Lumia950XLSensor-Stage2\legacy-camera-app-state.json`.
  - Result: 2026.2608.1.0 (arm64) was replaced by **2021.105.10.0 (arm)**, status Ok. Policy `AutoDownload` = 2: Store auto-updates are off for all apps.
- **The user opened the app and it shows a live preview from the rear camera.** This is the first Camera-app preview with this driver. Three faults:
  - the image is upside down;
  - the flash LED is on for as long as the camera is open;
  - red and blue are swapped (seen in frames saved by our MediaCapture client).
- Cause and fix: `CAMERA_ORIENTATION.md`. Sensor v0.5.3 writes SMIA++ 0x0101 = 3 as W10M does, takes the Bayer format from the W10M table, and leaves the flash GPIO indices 6 and 7 off during a session. Built, not installed yet.
- **Trace note:** the Camera-app trace that included the Media Foundation providers reached its 400 MB limit (`-max 400`; `camapp3.etl` = 419,430,400 B) and stopped itself. It was too big to pull from the phone. Next time use only the two AVS/ISP WPP providers in `camtrace-providers.txt`.
