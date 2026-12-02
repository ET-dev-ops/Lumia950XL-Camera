# Rear sensor: CDCC register tables and stream-on sequence

Status: **RE complete for the sensor-side sequence (static evidence). Nothing in this report has been executed on hardware, and no sensor register has been written.**
Labels: `[V]` verified from the shipped binary/data or on the device; `[H]` hypothesis.

## Sources (read-only references)
- Module data: `C:\Users\USER\Desktop\woa\MainOS-drivers\0AEACA05.dcc` (1,721,992 bytes, dated 2016-06-16).
- Library: `qccamrearsensor_primarySMIApp8994.sys` (ARM32), sha256 `14230b5b876dc486e7424912c0d7b3ece6f59edf67b5e84f8c51c5f99e786a99`, decompiled with Ghidra 12.1.4 via REA.
- Extractor: [`reverse-engineering/dcc/dcc_extract.py`](../dcc/dcc_extract.py). Output: `reverse-engineering/dcc/0AEACA05.extract.json`.
- The .dcc data is proprietary module calibration/configuration. Keep it and the JSON in this workspace; do not redistribute.

## 1. Which file belongs to this phone `[V]`
CDCC files are named `<manufacturer><model><revision>.dcc`. The device answered with module manufacturer 0x0A, model 0xEACA and revision 0x05 (log 19), which selects **`0AEACA05.dcc`**. The file's own header name is `0AEACA05`. The library logs "camera module rev is %d, %d will be used to select CDCC file" and "camera ID string %s, Accessing CDCC file with "%s" name".

## 2. Container format `[V]` (FUN_00414ad0, cam_drv_SMIApp_extract_config_data_blocks)
- `u32be format` must be 0x1E or 0x1F (this file: 0x1F).
- `u32be total size` (equals the file size).
- `u8 block count` at offset 0x34 (35 blocks).
- Directory at 0x38:
  - format 0x1F: entries are `{u16be tag, u32be size}`.
  - format 0x1E: entries are `{u16be tag, u16be size}`.
- Block data is packed directly after the directory.
- A 4-byte trailer follows the blocks (`15b0bbd7`). `[H]` It is probably a checksum.

Tag → slot mapping (switch in FUN_00414ad0):

| Tag | Slot | Name |
|---|---|---|
| 0x00 | 0x00 | idle (applied at config) |
| 0x01–0x04 | 0x01–0x04 | still_vf / video_vf / video_rec / capture |
| 0x05 | 0x05 | override |
| 0x07–0x0A | 0x06–0x09 | vf_night / capture_night / prod_test / seq_shot |
| 0x0C | 0x0C | sw_config (binary) |
| 0x0F | 0x0A | standby |
| 0x10 | 0x0B | actuator1 MSR |
| 0x11 | 0x0D | DTI (binary) |
| 0x12 / 0x13 | 0x0E / 0x0F | standby entering / exiting |
| 0x14–0x19 | 0x10–0x15 | OIS off / on_vf / on_video / on_still / init / deinit |
| 0x1A–0x1F | 0x16–0x1B | conditional configs 1–6 |
| 0xFFnn (> 0xFEFF) | 0x1C+nn | sensor mode nn+1 |

Other tags (0x0E, 0x20, 0x21, 0x06, 0xFE9B/C/D) are not handled by this parser. They are consumed elsewhere: change log, NVM/LSC, and the large ISP tuning blobs.

## 3. Register-list encoding and interpreter `[V]`
Storage (FUN_0041378c):
- Lists are triples `{u16be reg, u8 value}`, ending at `00 00 00`. The terminator is not stored and not written.
- Slots 0x0C and 0x0D are binary blocks: a version byte (0) followed by a `u16` size.

Application (FUN_004138dc, cam_drv_SMIApp_apply_register_settings):
- Each `reg < 0xFFF9` entry is a data byte. Consecutive register addresses coalesce into one burst of up to 8 bytes; manufacturer 7 / model 0x2355 is limited to 1 byte.
- Register address size defaults to 16-bit. The device is the current sensor address (`DAT_00831eef`).
- Command entries:

  | Entry | Meaning |
  |---|---|
  | `0xFFF9 v` | register address size, 8 or 16 bits |
  | `0xFFFA v` | device address (0 = default) |
  | `0xFFFB` | HW module identifier (lens MSR only) |
  | `0xFFFC v` | apply nested block v (v == 6 or v > 10 rejected; v > 6 → v−1) |
  | `0xFFFD` / `0xFFFE` / `0xFFFF v` | delay of v µs / ms / s |

- Slots 0x10–0x15 target the **OIS device 0x7C** with 16-bit addressing. Register 0x0524 in those slots is a handshake (FUN_00416320) and is not sent as a plain write.
- A `0x0100` entry is still written; the interpreter only logs it as stream start/stop.

## 4. Contents of 0AEACA05.dcc `[V]`
| Slot | Entries | Notes |
|---|---|---|
| idle (tag 0x0000) | 393 | First entries: `0x0136/0x0137 = 0x09/0x99`, i.e. EXTCLK 9.6 MHz, which matches the 9.6 MHz MCLK measured on hardware. The rest are manufacturer-specific analog/PLL setup. |
| override (0x0005) | 7 | `0x0011, 0x1B04, 0x1B40–0x1B45` |
| OIS off/vf/video/still/init/deinit | 2/8/8/8/3/11 | Registers 0x0520–0x0525, 0x05F2, 0x0550, 0x0C00–0x0C03, 0xD000–0xD003 on device 0x7C |
| modes 1–18 (0xFF00–0xFF11) | 73 (mode 18: 74) | All set CSI-2 signalling (`0x0111=2`), 4 lanes (`0x0114=3`), PLL (`0x0300–0x030F`), frame geometry (`0x0340–0x034F`), binning/scaling (`0x0401–0x040F`, `0x0900–0x0902`) and a few manufacturer registers |

Mode table (from each list's own registers):

| Mode | Output | CSI format | Line length | Link rate |
|---|---|---|---|---|
| 1 | 5344×3744 | RAW10 (0x0A0A) | 6024 | 4761 Mbps |
| 2 | 5344×3008 | RAW10 | 6024 | 4761 |
| 3 | 4992×3744 | RAW10 | 6024 | 4761 |
| 4 / 6 | 2672×1504 | RAW10 | 6024 | 4608 |
| 5 / 7 | 2496×1872 | RAW10 | 6024 | 4608 |
| 8 | 5344×3008 | RAW10→8 DPCM (0x0A08) | 6024 | 4761 |
| 9 | 4992×3744 | 0x0A08 | 6024 | 4761 |
| 10 / 13 | 2672×1504 | 0x0A08 | 6024 | 4761 |
| 11 / 16 | 2672×1504 | 0x0A08 | 6024 | 3033 |
| 12 / 17 | 2496×1872 | 0x0A08 | 6024 | 3033 |
| 14 | 1284×724 | 0x0A08 | 6024 | 4761 |
| 15 | 1792×1008 | 0x0A08 | 6024 | 4761 |
| 18 | 5344×3008 | RAW14 (0x0E0E) | 9920 | 4761 |

## 5. Call sequence of the original driver `[V]`
1. **Config** (FUN_0040c5b0, cam_drv_SMIApp_config with MSR data):
   - Parse the DCC and store every slot.
   - **Apply slot 0 (IDLE)**, then read the SW config and apply lens settings.
   - `cam_drv_SMIApp_read_static_information` performs only reads, e.g. `0x1B04` capability bits (bit0 mechanical shutter, bit1 OIS).
2. **Start stream** (FUN_0040dc44, cam_drv_SMIApp_mode_control with start and mode N):
   1. **Apply slot 0x1C+N** (mode block).
   2. `cam_drv_SMIApp_update_configs`, wrapped by the caller in `0x0104` grouped hold 1→0: `0x0101` orientation, `0x0342` line length, `0x0340` frame length, `0x0202` coarse integration, `0x0204` analog gain, and `0x020E–0x0214` digital gain when that is enabled.
   3. Conditional configs (slots 0x16–0x1B), applied only when their thresholds are met.
   4. LUT bracketing (FUN_004154c0): with bracketing count 0 it writes nothing.
   5. **Unpause** (FUN_00411d2c): optional slot 0x0F (standby exiting) when present. For this module (mfr 0x0A, model 0xEACA) it then writes **`0x0100 = 0x01`** (mode_select streaming) and **`0x0138 = 0x01`**. On the first start with OIS active it also writes OIS `0x7C:0x0520`, waits 50 ms and writes `0x0C01 = 1` ("SENSOR READOUT STARTED").
3. **Stop** (FUN_00411a2c, cam_drv_SMIApp_pause):
   1. Optional slot 0x0E.
   2. `0x0138 = 0`.
   3. `0x0106 = 0` (or 1 for fast stop), then `0x0100 = 0`.
   4. Wait for the frame end, polling **frame_count register `0x0005`**.
   5. Read back `0x0100` and confirm it is 0.
4. **Off** (FUN_0040c2fc):
   - OIS deinit if OIS was used.
   - Write `0x0107` (SMIA++ CCI address control) back to the original address.
   - `[H]` The driver can move the sensor to another CCI address while running. Our session reached it at its power-on address 0x20.

**OIS is optional for streaming.** The driver itself continues the viewfinder without OIS while OIS firmware loading is incomplete ("OIS FW loading is not completed yet, continue VF without OIS...").

## 6. What this enables, and what is still missing
- **Enough for a sensor-side stream test.** The test would apply IDLE and one mode, write `0x0100=1`, poll the read-only **frame counter `0x0005`** for increments, then stop with `0x0106=0` / `0x0100=0`. An incrementing frame counter would prove the sensor streams, without any ISP involvement.
- **Still needed before implementing it:**
  - (a) Recover the **CCI write** request ABI (platform command `0x23200F`) from qccamplatform8994. The read path was recovered earlier; the write path has not been checked.
  - (b) A decision on how the driver gets the table data. Options: read the .dcc at runtime from the package (as the original does by file name), or generate a header at build time from the local reference copy and keep it unpublished.
- **Still missing for image capture:** CSIPHY/CSID/VFE programming on the SoC side, i.e. Phase B proper, plus the receive buffers.
