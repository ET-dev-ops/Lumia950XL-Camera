# CSI clock-mux configuration (`IOCTL_KMD_CAMERA_PLATFORM_CSI_CLK_MUX_CONFIG`, 0x232027), recovered 2026-12-01

Labels: `[V]` decompiled/disassembled from the shipped binary; `[S]` public documentation; `[H]` hypothesis; `[U]` not recovered.
Tools: Ghidra 12.1.4 headless with `reverse-engineering/ghidra/scripts/CameraDefineDecompile.java` (defines Thumb
functions that auto-analysis missed, `-readOnly`, so the shared project is unchanged) plus REA. Exports are under
`reverse-engineering/reports/ghidra/targeted/<binary>/`.

## 1. Summary

- `[V]` Platform command **0x232027 is the CSI clock-mux configuration**, not a rail/MCLK power enable. The W10M sensor's
  own log string names it `IOCTL_KMD_CAMERA_PLATFORM_CSI_CLK_MUX_CONFIG`. 0x23202B is its release.
- `[V]` The platform writes ten registers in the CAMSS top block **0xFDA00020–0xFDA00047**: five select registers and five
  matching enable registers (section 4).
- `[V]` On Windows 10 Mobile the rear sensor sends 0x232027 `{csid 0, mask 0}` from its **open (cmd 0x00)** handler,
  before the camera core's `VFE::Initialize` runs the ISPIF reset. It sends 0x23202B `{0}` from close (cmd 0x01).
- `[V]` On WOA nothing sends it at open: our sensor's cmd 0x00 handler returns canned replies only, and the ARM64 core is
  folded into AVS. Our detection power-up enables components 0–3 and then (since v0.4.3) **always disables 3..0**.
  That path ends by writing **every mux enable bit to 0**. So during every Camera-app ISPIF reset, the CSI clock-mux
  enables have been 0.
- `[H]` This is the strongest candidate yet for the ISPIF reset never completing. The v0.4.2 hold-power test, the only run with enables at 1,
  routed some mux slots to CSID1 (component 1), and the CSI1 clocks were off in every build before v0.4.9.
  No test has ever had "mux enabled" and "every routed CSID clock on" at the same time.

## 2. Who sends it on Windows 10 Mobile `[V]`

### 2a. Rear sensor `qccamrearsensor_primarySMIApp8994.arm.sys` (SHA-256 `14230b5b…6a99`)

- Open, cmd 0x00 → `FUN_00402e0c` (`CCameraSensorDriver_SMIApp_PowerOn`):
  1. library init (`FUN_0040a4b8`, callback +0x2E748)
  2. Invoke **0x23201B** (DeviceActivate)
  3. **`FUN_0041c954` `SensorDeviceActivate`** → Invoke **0x232027**, input `{ULONG 0, ULONG 0}`, 8 bytes. Its failure string is `-->DeviceControl(IOCTL_KMD_CAMERA_PLATFORM_CSI_CLK_MUX_CONFIG) failed`. Optional RGB LED/SPMI writes follow only when a device flag is set.
  4. `FUN_0041fca4`, then the sensor power-sequence callbacks +0x2E74C/+0x2E750/+0x2E760
  5. `FUN_00404790` (reply blocks), then `FUN_0041d82c` (CSID library init)
- Close, cmd 0x01 → `FUN_00402f60`: callbacks +0x2E754/+0x2E758 → **`FUN_0041caac` `SensorDeviceDeactivate`** → Invoke **0x23202B** `{ULONG 0}`, 4 bytes → 0x23201F → callback +0x2E75C → CCI context free → 0x232007 → 0x23201F.
- Cmd 0x70 → `FUN_004055d0`: takes a 4-byte "vfe interface mask", logs `vfe interface mask : 0x%x`, then Invoke 0x232027 `{0, mask}`.
- Every send goes through `FUN_0041fb94` = the platform private interface `Invoke(Context, Cmd, In, InLen, Out, OutLen)`. This is the same path our driver uses.

### 2b. Camera core `qccamcore8994.arm.sys` (SHA-256 `d00cf623…a415`)

- `CCameraEngine::OnInitialize` `FUN_00412ba0` calls `Sensor::CService` vtable **+0xE4** after `VFE::Initialize`.
- The Sensor service object comes from factory `FUN_004287a0`, vtable `0x005E9E98` (non-stub variant). +0xE4 → **`FUN_004297a4`** (`ConfigureCsiClockMuxes`):
  - gets a 4-byte value from the settings object (`*(this+4)` vtable +0x580) `[U: source of the value]`
  - if it differs from the cached `this+0x54` (initialised to −1), sends **sensor cmd 0x70** with that value through `FUN_004122cc`, then caches it.
- So the core only re-sends the mux with a VFE interface mask after the ISPIF reset. The first configuration comes from the sensor's open.

## 3. What the platform does

### 3a. W10M platform `qccamplatform8994.arm.sys` (SHA-256 `6ae3eb80…0aa2`), Invoke `FUN_0040261c` case 0x232027 `[V]`

- Input must be 8 bytes `{ULONG csid (0–3), ULONG mask}`. Power manager at `ctx+0x58`, 16 resources (`FUN_004086e8`).
- mask == 0: use the CSID's own list: CSID0 {10, 11}, CSID1 {12, 13}, CSID2 {14}, CSID3 {15}.
- mask != 0: the CSID list plus interface resources: bit0..3 → 6..9; bit8..13 → 0..5. Bits 30–31 must be 0 or 1.
- Then `FUN_0040854c` (ownership check), mark owned/enabled/owner=csid, `FUN_004082b4` (select writer), `FUN_00408698`.
  `FUN_00408698` assigns **every still-unowned resource** to this CSID and enables it, then calls `FUN_00408400` (enable writer).
- 0x23202B → `FUN_00408614` (release, by `(byte)In[0]`).

### 3b. WOA platform `qccamplatform8994.arm64.sys` (SHA-256 `92c908db…f8`), Invoke `FUN_140002260` case 0x232027 `[V]`

- Uses only `(byte)In[0]` as the component/CSID index. The mask is ignored. Power manager at `ctx+0x60`, 13 resources (`FUN_1400095b0`).
- Fixed lists: comp0 {6,10,0,1}, comp1 {7,11,2,3}, comp2 {8,12,4}, comp3 {9,12,5}.
- `FUN_140009338` (ownership check; its result is ignored by the caller), `FUN_140009290` (mark), then `FUN_140009500`.
  `FUN_140009500` assigns every unowned resource to this CSID, then calls `FUN_140009000` (select writer) and `FUN_140009150` (enable writer).
- 0x23202B → `FUN_1400093e8`: frees the CSID's resources and re-assigns them to another still-enabled CSID. When none is left, it clears every resource and writes **all enable bits = 0** (selects are not rewritten).

### 3c. Base address `[V]`

`CAMSS_BASE` = `FUN_14000a0d8(3)`. Its jump table resolves to `ldr x10, [DAT_14002af40]`, the platform's mapping of CAMP's second
memory resource (`FUN_14003b374`, PrepareHardware: raw resource index 1). In `_CRS` order that is **0xFDA00000, length 0x47**
(`CAMERA_ACPI_RESOURCE_MAP.md`; the running device reports `fda00000-fda00046`). The platform writes +0x44 as a 32-bit word
(through +0x47); MmMapIoSpace maps whole pages, so this works. Our v0.4.11 read-only mapping uses 0x48 bytes.
The ARM32 platform has the same `CAMSS_GetBase` strings and the same register offsets.

## 4. Register map (CAMSS top, base 0xFDA00000) `[V]` layout, `[H]` meaning

Each "select" field is 2 bits wide, the owner CSID index, at nibble spacing. Each "enable" is 1 bit. Both builds use identical bit positions.

| Select reg | Fields (resource → bits) | Enable reg | Enable bits |
|---|---|---|---|
| +0x20 | res 6,7,8,9 → [1:0],[5:4],[9:8],[13:12] | +0x24 | res 6..9 → bits 0..3 |
| +0x28 | res 0..5 → [1:0]…[21:20] | +0x2C | res 0..5 → bits 0..5 |
| +0x30 | ARM32 res 10,11 / ARM64 res 10 (both fields) | +0x34 | bits 0,1 |
| +0x38 | ARM32 res 12,13 / ARM64 res 11 | +0x3C | bits 0,1 |
| +0x40 | ARM32 res 14,15 / ARM64 res 12 | +0x44 | bits 0,1 |

`[H]` Mask bit names (W10M): bits 0–3 and 8–13 select VFE/ISPIF interface slots. +0x30/+0x38/+0x40 are per-CSID (CSID0, CSID1, CSID2/3).
`[S, recalled]` Linux msm8994 calls this region `csi_clk_mux` (0xFDA00020). Not re-checked.
`[S, recalled, not re-checked]` In the Linux msm camera driver, the ISPIF code read-modify-writes a PIX clock-mux register at
`clk_mux_base` and an RDI one at `+0x8`, with a 4-bit CSID field per interface. That matches +0x20 (4 PIX slots) and +0x28
(6 RDI slots). The CSIPHY code read-modify-writes a per-PHY mux word, matching +0x30/+0x38/+0x40. If accurate, this means these
words can be read, and that the ISPIF interface logic is clocked from the CSID clocks routed through this mux. Linux has no
"enable" words; +0x24/+0x2C/+0x34/+0x3C/+0x44 come only from the Qualcomm Windows platform `[V]`.

### Computed states

| State | +0x20 | +0x24 | +0x28 | +0x2C | +0x30 | +0x34 | +0x38 | +0x3C | +0x40 | +0x44 |
|---|---|---|---|---|---|---|---|---|---|---|
| W10M after open, ARM32 `{0,0}` (only the rear sensor active) | 0 | 0xF | 0 | 0x3F | 0 | 0x3 | 0 | 0x3 | 0 | 0x3 |
| WOA after ARM64 `{0}` from a clean state | 0 | 0xF | 0 | 0x3F | 0 | 0x3 | 0 | 0x3 | 0 | 0x3 |
| WOA after our detection's POWER_DISABLE 3..0 (every build since v0.4.3) | 0 | **0** | 0 | **0** | 0 | **0** | 0 | **0** | 0 | **0** |
| WOA v0.4.2 hold (enable 0,1,2,3 kept) | 0x3210 | 0xF | 0x322110 | 0x3F | 0 | 0x3 | 0x11 | 0x3 | 0x22 | 0x3 |

(Upper bits are assumed 0. The platform keeps shadow copies and never reads the hardware. The v0.4.2 row routes resources 2/3/7/11 to CSID1, whose clocks were off then.)

## 5. Consequences

1. `[V]` One ARM64 Invoke, `0x232027` with input byte 0 = 0, reproduces the W10M open-time mux state exactly. The platform driver does the writes itself, so we write no register.
2. `[V]` Earlier docs (`PLATFORM_PRIVATE_INTERFACE_ABI.md`, `sensor.c` comments, `lumia_sensor.h`) described 0x232027/0x23202B as "power/enable a component (rails/clocks/MCLK via PEP)". That is wrong: the handler writes only the CAMSS clock-mux block. This also explains why POWER_ENABLE never powered the sensor in v0.2.x.
3. `[H]` Proposed v0.4.11 (needs approval to build and deploy):
   - At AVS sensor open, mirror the original: Invoke 0x23201B, then 0x232027 `{0, 0}` (8 bytes).
   - At close: 0x23202B `{0}`, then 0x23201F.
   - Read the ten CAMSS-top registers read-only (behind the existing camss_top_ahb clock gate) at the boot baseline, right after the call, and through the reset wait. Keep the ISPIF status sampling.
   - Success signal: status0 bit 27 latches and the ISP's reset no longer times out.

## 7. Hardware result (v0.4.11, 2026-12-01) `[HW]`: hypothesis CONFIRMED

| Point | +0x20 | +0x24 | +0x28 | +0x2C | +0x30 | +0x34 | +0x38 | +0x3C | +0x40 | +0x44 |
|---|---|---|---|---|---|---|---|---|---|---|
| boot baseline (after detection teardown) | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |
| first AVS open, right after 0x232027 `{0,0}` | 0 | **0xF** | 0 | **0x3F** | 0 | **0x3** | 0 | **0x3** | 0 | **0x3** |
| first AVS close, right after 0x23202B `{0}` | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 | 0 |

- The readings match the computed states in section 4 exactly, so the register map and the release semantics are confirmed.
- With the mux configured at open, the ISP's ISPIF reset completes in all 3 Camera-app attempts. The 2.0 s `DAL_ispif_reset CameraWaitOnSignal result 0xC` timeout seen in every build v0.4.1–v0.4.10 is gone. VFE0 reset, CPP init and stream opens follow.
- Init now stops one layer up, at chromatix tuning data (sensor commands 0x21 / 0x09 / 0x06; see `DEVELOPMENT_TRACKER.md`).
- Evidence: `testing/logs/camtrace-2026-11-30/avs-probe-dump-v0411.log`, `decoded-probe11.txt`, `camtrace-live10.etl`, `decoded-live10.txt`.

## 6. v0.4.11 implementation (BUILT 2026-12-01; result in section 7)

- `drivers/camera/source/sensor/csimux.c`: `LumiaCsiMuxOnOpen` (AVS cmd 0x00, before the ISPIF window starts) sends 0x23201B, then
  `LumiaSensorCsiClkMuxConfig(0, 0)` = Invoke 0x232027 with `ULONG[2] {0, 0}`. `LumiaCsiMuxOnClose` (cmd 0x01) sends 0x23202B `{0}`
  (4 bytes), then 0x23201F. `LumiaCsiMuxRelease` (D0Exit) releases a held mux. PASSIVE only, armed rear node, wait-lock serialized.
- Timing basis `[HW]`: AVS calls sensor commands at IRQL 0 (v0.4.9 AvsLog). In the failing attempt, open precedes
  `ISPIF_CMD_ID_RESET` by ~45 ms and close comes after the 2 s timeout (v0.4.4/v0.4.5), so the mux is held through the reset.
  Retries 2–3 (0x2F, no reset) open/close within ~15 ms.
- Read-only telemetry: per-sample `Mux[10]` (record 196 bytes) and snapshots `MuxBeforeOpen` / `MuxAfterOpen` / `MuxAfterClose`.
  Expected `MuxAfterOpen` = row 1 of the computed-states table; `MuxBeforeOpen` = row 3 (all enables 0) if this analysis is right.
- Release binary disassembly confirms the exact sequence and input sizes.
