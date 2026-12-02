# Rear camera: upside-down image, swapped colours, flash always on (2026-12-02)

Labels: `[V]` verified in a shipped binary or the source, `[HW]` seen on the phone, `[H]` hypothesis.

## 1. What the phone showed `[HW]`

Windows Camera 2021.105.10.0 (ARM32) was installed on build 22000, with Store auto-update blocked (user approved; `FRAME_DELIVERY_AND_CAMERA_APP.md` §4). The user reported the following with sensor driver v0.5.2 and AVS package 1.0.0.2 plus the TNR patch:

- The app shows a live preview: this was the first time a Camera app streamed from this driver.
- The image is upside down (turned 180°).
- The flash LED is lit for as long as the camera is open.
- The colours are wrong. In frames saved by our own MediaCapture client, red and blue are swapped: the Windows Start icon is orange and the File Explorer icon is cyan (`testing/logs/camtrace-2026-12-02-avspatch/avspatch-rec2-frame-06.0s.jpg`).

Read-only checks (`testing/logs/cameraapp-legacy/`): the back camera's `EnclosureLocation` reports panel Back, rotation 0°. No camera device has an ACPI `_PLD`. So Windows applies no rotation of its own, and the sensor has to deliver the image the right way up.

## 2. How W10M sets the image orientation `[V]`

Source: `qccamrearsensor_primarySMIApp8994.arm.sys` (W10M rear sensor). Decompiles are in `reverse-engineering/reports/ghidra/targeted/qccamrearsensor_primarySMIApp8994.arm.sys/` (the `orientation/` folder holds FUN_00407554).

1. **FUN_00408528** reads `HKLM\SOFTWARE\OEM\MMO\Camera\RFC\Rotation\FlipMirror`. If it is 1, it sets the rotation flag ctx+0x2E728 = 3. W10M's `camcalibration.inf` installs `FlipMirror = 1` for the rear camera.
2. **FUN_0040abd8** XORs a model-specific value only for modules 0x3BB and 0x7A3 revision 1. Our module is 0xEACA, so this does not apply.
3. The client orientation ctx+0x3C comes from sensor command 0x52. PrepareHardware sends 0.
4. **FUN_00407554** (SetSensorModeOffLine) computes `o = ctx+0x3C ^ ctx+0x2E728`, swaps its two bits, and puts the result in the config request at +0x10.
5. **FUN_0040c5b0** (reached through a function table at 0x437d7c) stores it in the mode entry at +0x3C.
6. **FUN_00411064** (update_configs) writes SMIA++ register **0x0101 (image_orientation) = value & 3**.

Result for this phone: **0x0101 = 3**, which is horizontal mirror plus vertical flip, i.e. a 180° turn. Our driver never wrote 0x0101, and the DCC register tables do not contain it either. The sensor therefore ran at its reset value 0, and the image came out upside down.

## 3. Why the colours were swapped `[V]`

- **W10M Bayer format (FUN_00406b20):** `format = map[pixel_order ^ reg0101]`, with `map = {3, 4, 2, 1}`.
- **Pixel order:** SMIA++ 0x0006 on this sensor reads 1 (RGGB) with 0x0101 = 0 (Detection `PixelOrder = 0x1` in every boot dump `[HW]`).
- **AVS mapping:** the ARM64 AVS turns cmd 0x14 format 1..4 into VFE pattern 3..0. So 1 = GBRG, 2 = BGGR, 3 = GRBG, 4 = RGGB.

| Build | 0x0101 | Format sent | What the sensor delivers | Result |
|---|---|---|---|---|
| v0.5.2 | 0 | `pixel_order + 1` = 2 (BGGR) | RGGB | red and blue swapped `[HW]` |
| v0.5.3 | 3 | `map[1 ^ 3]` = 2 (BGGR) | BGGR (a 180° readout turns RGGB into BGGR) | expected correct `[H]` until tested |
| v0.5.3 with `FlipMirror = 0` | 0 | `map[1]` = 4 (RGGB) | RGGB | expected correct but upside down |

The format value stays 2. The flip changes the order the sensor delivers so that it matches that value.

## 4. Why the flash stayed on `[V]` + `[HW]`

### The W10M flash drivers own platform GPIO indices 6 and 7 `[V]`

The platform's GPIO-write command 0x232017 takes `{ULONG index; UCHAR level}`. The index points into the platform's GPIO array, which is in `_CRS` order: 0 = 0x5C, 1 = 0x5B, 2 = 0x66, 3 = 0x6A, 4 = 0x68, 5 = 0x69, **6 = 0x0C**, **7 = 0x08**, 8 = 0x15 (`PLATFORM_PRIVATE_INTERFACE_ABI.md`, `CAMERA_ACPI_RESOURCE_MAP.md`).

- **`qccamflash8994.sys` (W10M, ARM32):**
  - FUN_0040e6e8(id, state) maps flash GPIO id 0 to pin 0xC and ids 1 and 2 to pin 0xB. It maps state 0 to level 1 and state 1 to level 0.
  - FUN_0042fed8(pin, level) turns pin 0xB into **index 6** and pin 0xC into **index 7**, then sends 0x232017.
  - "Enabling torch" calls FUN_0040e6e8(1, 0), so **index 6 = 1 turns the torch on**.
  - The driver also has "Enable/Disable Dimmer GPIO" log strings, so the second line is probably the dimmer. Which line is which is not recovered.
- **`qccamflashtertiary8994.sys` (W10M, ARM32, sha256 58cf8c49…c1c5):**
  - FUN_0040dae8 has the same id → pin and state → level map.
  - FUN_0042f2d8 has the same pin → index switch (0xB/0x13 → 6, 0xC → 7). Its 0x232017 literal at 0x42f340 is the only one in the image.
  - Decompiles: `reverse-engineering/reports/ghidra/targeted/qccamflashtertiary8994.arm.sys/`.
- **The W10M rear sensor driver never sends 0x232017 or 0x232053.** It drives no GPIO at all.
- **The ARM64 `qccamflash8994.sys` that runs on the phone** (57 KB, service `qcFlash`) has none of these GPIO strings (strings check only). On WOA, nothing but our driver touches these lines.

### Our driver held them high `[V]` + `[HW]`

- **Boot detection** drives GPIOs 0..9 high one after another, probes, and then sets all of them low again (since v0.4.3). This gives a short flash blink at boot.
- **The AVS session power-up (v0.5.0..v0.5.2)** drives GPIOs `0..ResetGpioIndex` high from AVS open to close. On this phone `ResetGpioIndex` = 9 (the sensor answered on CCI master 1, after the sweep), so indices 6 and 7 were high for the whole session. That is the "flash always on". v0.4.2's hold-power test had already shown the same effect `[HW]`.

## 5. v0.5.3 changes (built 2026-12-02, not yet tested on the phone)

**Orientation:**
- `LumiaSensorReadOrientationConfig` (`stream.c`) reads `Parameters\FlipMirror` once per D0 entry. If the value is absent it uses 1, the W10M RFC value. It computes 0x0101 the way FUN_00408528 and FUN_00407554 do; the client orientation is 0.
- `LumiaSensorSessionStreamStart` writes 0x0101 once, after the mode block and before stream-on (0x0100 = 1). The sensor is in standby at that point, so no grouped-parameter hold (0x0104) is needed. It then reads 0x0101 back.
- AVS cmd 0x14 (`LumiaAvsOutputFormat`) now returns `LumiaSensorBayerFormat()`, i.e. the W10M table.

**Flash:**
- `LumiaSensorSessionPowerUp` (`sensor.c`) skips every index whose bit is clear in `SessionGpioMask`.
- The default is `LUMIA_SENSOR_SESSION_GPIO_MASK_DEFAULT` = 0x33F, which is all ten indices except 6 and 7.
- `Parameters\SessionGpioMask` overrides it. 0x3FF restores the v0.5.2 behaviour.
- Boot detection is unchanged (it is the path verified on hardware), so the short blink at boot stays.

**New Detection values:** `FlipMirror`, `FlipMirrorReadStatus`, `ImageOrientation`, `SessionOrientationReadback`, `BayerFormat`, `SessionGpioMask`, `SessionGpioMaskReadStatus`.

**Build:** Release `.sys` SHA-256 `E92E4F5CF3AB1506170859D93932C975832761287C0695E81097D4EFCA25B6EF` (215,136 B). Debug `5FD18B1CDC9241120ED3FA32A02FB59CA06F55FD109993A0447B810B6116BCC1` (249,440 B). DriverVer 12/02/2026, 0.5.3.0. Test-signed; MSBuild 0 errors; package verifier PASS for both.

The first rebuild with the flash fix was run without `-TestSign`. pnputil rejected it on the phone ("No signature was present in the subject"), the drivers were not replaced, and v0.5.2 kept running. The signed rebuild above is the one installed (`oem211.inf`).

## 6. Test plan (needs approval: install, arm, reboot)

Pass criteria on an armed boot with the Camera 2021 app:

1. The preview is upright.
2. The colours are right: the Start icon is blue and the Explorer icon yellow.
3. The flash stays off while the camera is open. It may still blink briefly at boot.
4. Detection values: `ImageOrientation = 3`, `SessionOrientationReadback = 3`, `BayerFormat = 2`, `SessionGpioMask = 0x33F`, `SessionGpioCount = 8`, `SessionPowerStage = 5`.

Open risks `[H]`:
- **Black or no image:** if the sensor needs index 6 or 7, it will give no image. Nothing in W10M suggests it does, but the sensor has only ever been tested with all ten indices high. Fallback: set `SessionGpioMask = 0x3FF` and arm-reboot.
- **Mirrored image:** if the app mirrors the back camera, or the result is only flipped on one axis, `FlipMirror` and the Bayer table give the next step. Do not guess another 0x0101 value without that evidence.

## 7. v0.5.3 installed and tested (2026-12-02, user approved) `[HW]`

**Install:** the signed Release package went in as `oem211.inf`. The System32 `.sys` hash matches `E92E4F5C…B6EF`, and all three sensor nodes report OK. After that came an armed reboot (boot 06:37 phone time): no event 41/1001/6008 and no new minidump. The v0.5.2 files are kept in `C:\Data\Lumia950XLSensor-Stage2\backup-v052\`. Logs: `testing/logs/camtrace-2026-12-02-v053/`.

**Detection at boot:** `ModelId = 0xEACA`, `PixelOrder = 1`, `FlipMirror = 1` and `SessionGpioMask = 0x33F` (both registry values absent, status 0xC0000034, so the defaults apply), `ImageOrientation = 3`, `BayerFormat = 2`.

**After a MediaFrameReader session** (`MediaCapture-Test.ps1`, preview pin, NV12 2560x1440):
- `SessionPowerStage = 5`: identity OK with **only 8 GPIOs** (`SessionGpioCount = 8`). So **the sensor does not need indices 6 and 7** `[HW]`.
- `SessionOrientationReadback = 3`: the 0x0101 write landed.
- `SessionStartStage = 6`, `SessionModeSelectOn = 1`, no failure.

**Frames:**
- Run 1 (`v053-frame.jpg`) is completely black (mean luma 0.00). The phone was lying face down (user).
- Run 2 (`v053-frame150.jpg`) shows a real desk scene.
- Run 3 (`v053-frame-3.jpg`, frame 100) shows the PC monitor, rotated 90° because the phone was held upright.

**Results:**
- **Colours fixed** `[HW]`: in run 3 the taskbar's first icon (Start) is blue and the Explorer folder is yellow (v0.5.2: orange / cyan). The web page's red section headings are red.
- **Not mirrored** `[HW]`: Start is the leftmost taskbar icon after undoing the 90° turn, and the page layout keeps its handedness.
- Delivery was 7.8–12 fps over 10–15 s runs. The reader runs at 18.6 fps (53.7 ms median gap) after a slow first frame.

**Camera app (Windows Camera 2021.105.10.0), same boot, user observation:** **the preview is upright and the flash stays off** while the camera is open `[HW]`.

**All three faults from section 1 are fixed** on hardware.

**What still differs from W10M:** the session still drives 8 platform GPIOs (indices 0–5, 8, 9) that the W10M rear sensor never touches. The next 1:1 step is `SessionGpioMask = 0` on an armed boot (registry only, no rebuild; needs approval). If the sensor still reaches `SessionPowerStage = 5`, make 0 the default.
