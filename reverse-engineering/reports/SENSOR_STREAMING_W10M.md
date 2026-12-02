# Sensor streaming on AVS cmd 0x02/0x03: what the W10M rear sensor driver does

Date: 2026-12-02. Source: `qccamrearsensor_primarySMIApp8994.arm.sys` (W10M, ARM32). Decompile: `reports/ghidra/targeted/qccamrearsensor_primarySMIApp8994.arm.sys/camif/all-decompiled.txt`.

Labels: `[V]` verified from the binary. `[HW]` observed on the phone. `[H]` hypothesis.

## 1. Why this matters `[HW]`

With the ACPI override and the patched ISP, the VFE starts and waits for the capture ACK, which times out after about 2 s because no frame arrives. AVS sends sensor **cmd 0x02 as VFE start begins** and **cmd 0x03 right after the timeout** (`ISP_MUTEX_LEAK_APC_MISMATCH.md` §7). Our probe answers both with a canned OK.

## 2. Command mapping `[V]`

Dispatcher `FUN_00402138`:

| AVS cmd | W10M handler |
|---|---|
| 0x00 | `FUN_00402e0c` (open) |
| 0x01 | `FUN_00402f60` (close) |
| **0x02** | **`FUN_00403044` (start streaming)** |
| **0x03** | **`FUN_0040323c` (stop streaming)** |
| 0x04 | close + open |

Both 0x02 and 0x03 run under the driver mutex, and both use the global sensor object `g = *(0x8390c0)` and the CSI object `o = *(0x461560)`.

## 3. Start (cmd 0x02, `FUN_00403044`) `[V]`

1. `ctx+0x5cd = 1`. If already streaming (`ctx+0x544 == 3`), return.
2. **CSI receiver start**, when `g+0x6c == 3` (the framework mode set at init):
   - `o+0x1f5 = 1`, `o+0x1f4 = ctx+0x5cc`;
   - **`FUN_0041ddd4(o+0x1d0 /*CSI index*/, o)`**;
   - on success `o+0x1cc = 1`, otherwise return 1.
3. **Sensor stream-on:** the method at `g+0x2e778` = `FUN_00409afc` (installed by the init table in `FUN_0040a4b8`).
   - It calls `FUN_0040b4bc(g, &op=0, &modeId /*u16 at g + modeIdx*0x8a4 + 0x90c*/, &flag)`.
   - That calls the framework operation `ops[+0x18]`, which leads to `FUN_0040dc44(0, &state=0, &mode, &flag)`:
     1. `FUN_004138dc(0x1C + mode)`: **apply the mode's DCC register block**;
     2. `FUN_00411064()`: update configs, i.e. frame/line length `0x0340/0x0342` and digital gains `0x0212/0x0214`, through the write queue `FUN_0040f138` / `FUN_00417028`. Module ID 0x2355 rev 7 uses `FUN_00418400` instead;
     3. `FUN_004163b8(mode+0x5c, 0xffffff80, 1, mode, …)`: applies DCC block `0x16 + n`;
     4. module 0x21C7 rev 0x0C only: lens-actuator init (`FUN_0041686c`; writes to slave 0x18: reg 2 = 0x16, reg 6 = 0xB4);
     5. `FUN_004154c0(flag)`: exposure/gain registers (`FUN_00412e80`);
     6. **`FUN_00411d2c()`: unpause, `0x0100 = 0x01` (mode_select streaming) and `0x0138 = 0x01`**.
4. `ctx+0x544 = 3`, then `FUN_0041ee08(g+0x20)` (copies the mode configuration into a per-instance table).

## 4. Stop (cmd 0x03, `FUN_0040323c`) `[V]`

1. `ctx+0x5cd = 0`.
2. **Sensor stream-off:** the method at `g+0x2e77c` = `FUN_00409c10`, called with the byte `g+0x2e737` set around the call.
   - It calls `FUN_0040b4bc(g, &op = 2, or 1 if a context flag is set, …)`, which leads to `FUN_0040dc44(0, &state≠0, …)` and then **`FUN_00411a2c` (pause: `0x0138 = 0`, `0x0106 = 0`, `0x0100 = 0`)**.
3. `FUN_0041fa84(1000)`: wait 1000 µs.
4. **CSI receiver stop**, when `ctx+0x544 == 3` and `g+0x6c == 3`: **`FUN_0041ed44(o+0x1d0, o)`**, then `o+0x1cc = 0`.
   - The default path calls `FUN_0041dae8` (CSIPHY register +0x140) and `FUN_0041dbe8`.
   - The combo path calls `FUN_0041f248`, an IOCTL to another driver.
5. `ctx+0x544 = 2`.

## 5. Where the CSI configuration comes from `[V]`

`ConfigResolution` (`FUN_00403a10`, the 0x3C SET path) fills the CSI block `*(0x461554)[3]`, again only when `g+0x6c == 3`:
- lane count (`bVar17`); `+0x10` and `+0x20` from mode data;
- up to four channel records of 0x44 bytes at `+0x40/+0x84/+0xC8/+0x10C`, built from the mode's channel records at `mode+0x11c…0x128` (count at `mode+0xb0`, stride 0x7c);
- the PHY mode: `[CSIPHY Config] ID = %d, PHY default mode %d lanes`, or 2+1 combo, which sets `+0x1c4 = 1` and `+0x1c8 = PHY`;
- the log line `[CSID Config] CSID = %d, NumOfDataLane(s) = %d`.

## 6. How the CSI hardware is programmed `[V]` / `[H]`

- **Direct MMIO from the sensor driver.** The ISP and platform drivers contain no CSID/CSIPHY code. The CSID/CSIPHY strings exist only in this sensor driver.
  - `FUN_0041d958` (CSID reset): `base+8 = 0xFFFFFFFF`, `base2+0xC = 0xFFFFFFFF`, 1 µs, `base+8 = 1`, through mapped bases kept per instance.
  - `FUN_0041dae8`: CSIPHY register `+0x140` = 1 (or 0x11 in combo mode).
  - `FUN_0041da98`: encodes a channel-ID routing value (`cid << 3` plus enable bits); used 16 times.
  - The CSI start fills a 0xD8-byte shadow and a 0x6C-byte block, then writes them through helpers (`FUN_0041da00`, `FUN_0041dbe8`, `FUN_0041e8b4`).
- **Register blocks `[V]` (ACPI):** the rear sensor device (`CAMS`/`ACPI\QCOM2434`, the device our driver binds to) owns memory `0xFDA08000`/0x3FF and `0xFDA0AC00`/0x3FF, plus interrupt 0x53. By role and layout these are CSID0 and CSIPHY0 `[H]`. The front sensor uses `0xFDA08800`/`0xFDA0B400`.

## 7. What we have vs. what is missing

| Piece | Status |
|---|---|
| Sensor register sequence (mode block, unpause/pause) | **Have** (`drivers/camera/source/sensor/stream.c`, v0.3.0, from W10M; **streaming verified on the device**: frame counter 0x0005 ran at about 18–20 fps) `[HW]` |
| Update configs / exposure / DCC block 0x16+n (`FUN_00411064`, `FUN_004154c0`, `FUN_004163b8`) | Missing; image-quality items, not needed for the first frame `[H]` |
| **CSIPHY/CSID programming** (`FUN_0041ddd4` start, `FUN_0041ed44` stop, and helpers) | **Missing. The next RE step is the register-level decode.** |
| Mapping the CAMS memory resources (`0xFDA08000`, `0xFDA0AC00`) in our driver | Missing (small) |
| Wiring: 0x3C → build the CSI config; 0x02 → CSI start then sensor start; 0x03 → sensor stop, 1 ms, then CSI stop | Missing (the probe's 0x02/0x03 are canned) |

## 8. Next step

Decode `FUN_0041ddd4`, `FUN_0041da00`, `FUN_0041dbe8`, `FUN_0041e8b4`, `FUN_0041d958`, `FUN_0041dae8` and `FUN_0041ed44` to register level:
- every offset and value;
- which values come from the mode/DCC data (lane count, settle count from `FUN_0041da00`, channel ID / data type / decode format);
- which are constants.

Then decide the rear sensor's PHY mode and lane count from our DCC mode data. Every write must trace to W10M code or DCC data; no CSIPHY/CSID value is to be invented.
