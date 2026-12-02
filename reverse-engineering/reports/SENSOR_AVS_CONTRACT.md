# Sensor ↔ AVStream private contract (recovered, in progress)

Caller: `qccamavs8994.arm64.sys` (sha256 `f5b1542d…9231439`), which contains the ARM64 camera core.
Reference provider: `qccamrearsensor_primarySMIApp8994.sys` (ARM32, sha256 `14230b5b…6a99`).
Labels: `[V]` verified in a binary or on hardware · `[H]` hypothesis · `[U]` unknown.

## 1. Discovery and binding `[V]`
- AVStream registers these device kinds (table at `0x14016DBF0`, 0x48-byte entries; GUIDs at `0x14016DD58…`):

  | ID | Kind | Interface GUID | Who registers it |
  |---|---|---|---|
  | 0x0106C427 | 1 flash | `{D2FF3F74-880F-4858-841C-FB0BC634676C}` | qccamflash8994 (rear + tertiary) |
  | **0x5E34E1C5** | **2 sensor** | **`{5E34E1C5-C5BC-4C7F-B6FC-E2443E45BE67}`** | **rear SMIApp driver** (`DAT_0043c8d0`, WdfDeviceCreateDeviceInterface in DeviceAdd 0x0083D058) |
  | 0xF27170B8 | 2 sensor | `{F27170B8-7B88-4F4A-B505-1D065616AADC}` | front + iris SMIApp drivers |
  | 0x01091E7C | 3 | `{3E9C0FDB-CEF9-4C4A-8E85-36E4A82EB80F}` | qccamisp8994 |

  The ARM32 core contains the same table, which confirms that the ARM64 AVStream absorbed the core.
- Open (`CameraDeviceOpen`, FUN_1400dee68):
  1. `IoGetDeviceInterfaces(GUID)`, then `IoGetDeviceObjectPointer`.
  2. Send IOCTL **`0x2326AB`** (CAMERA_DEVICE_IRPCMD_GETFNTABLE, function 0x9AA). No input; **8-byte output** = `SensorDeviceHandle`.
- Provider side (ARM32 handler 0x0041CBDC): writes `{handle, u8 flag=0, 0, 0}`. ARM64 AVStream reads only the 8-byte handle, and its flag byte (entry +0x30) stays 0.

## 2. Calling convention `[V]`
- `SensorDeviceHandle` points to an object whose **first field is the dispatch function**. The ARM32 handle (FUN_00402060) is 0x5D0 bytes:
  - `[0]` = dispatch 0x00402138
  - `[1]` = 0x00402D44
  - `[2]` = 0x00402D68
- Dispatcher signature, identical on both sides (AVStream FUN_1400df088 ↔ provider FUN_00402138):

  ```
  UINT32 Dispatch(Handle, UINT32 Command, PVOID In, UINT32 InLen, PVOID Out, UINT32 OutLen, UINT32 *ReturnedLen)
  ```

- Return value is a Qualcomm status:

  | Value | Meaning |
  |---|---|
  | 0 | OK |
  | 0x14 | unsupported (default case; AVStream tolerates it for cmd 0x0D) |
  | 0x0E | bad size |
  | 0x1D | bad pointer |

  AVStream treats `ReturnedLen > OutLen` as an error.

## 3. Commands
Sizes in the **ARM64 caller** are authoritative. Several ARM32 provider sizes differ (API revision), so ARM64 layouts must be taken from how AVStream consumes each output.

| Cmd | ARM64 caller (out size) | ARM32 provider | Meaning (provider) |
|---|---|---|---|
| 0x00–0x04 | ? | open/close/power-style calls (FUN_00402e0c, 402f60, 403044, 40323c) | lifecycle `[H]` |
| 0x06 / 0x08 / 0x09 / 0x72 | ? | large static tables (0xE854 / 0xAC6C / 0x884C bytes) | mode/tuning tables `[H]` |
| 0x0B | ? | 0x10 | info block at +0x20 |
| **0x0C** | **0x3C** (sensor detect: AF/OIS/HDR caps) | 0x40 | capabilities |
| **0x0D** | **0x10** (0x14 accepted) | FUN_00405428 | `[U]` |
| 0x0E | ? | FUN_004038a8 | `[U]` |
| **0x0F** | **0x38**, two-phase (sizes, then buffers) | 0x44: three {ptr, cap, len} string triplets | identification strings (camera ID / name / serial) |
| 0x10–0x12, 0x14, 0x17, 0x1A | ? | small info structs | `[U]` |
| **0x13** | **0x0C** | 0x0C | 3 values |
| **0x15** | **0x14** | 0x14 | 5 values |
| **0x16** | **0x44** | 0x4C | info |
| 0x1C / 0x1E / 0x2F / 0x3D / 0x50 / 0x55–0x5F / 0x70 | ? | FUN_ calls | mode set / stream / config `[H]` |
| 0x23 | ? | StartOfFrame | per-frame |
| 0x42 / 0x43 / 0x44 / 0x45 | ? | pointers to CDCC / NVM / raw-NVM / makernote data | **3A/ISP tuning pass-through** |
| 0x46 | ? | SetAECResults (0x40 in/out) | exposure/gain from AEC |
| 0x48 / 0x49 / 0x4A–0x4C | ? | lens position get/set, AF data | AF |
| 0x4F / 0x51 / 0x52 | ? | config: index, interface (8 bytes), orientation | PrepareHardware calls these itself |
| 0x6F | ? | ConfigVideoResolution (w, h) | |
| 0x71 | ? | ConfigOisMode | |

## 3a. ARM64 AVStream sensor wrappers: complete list for cluster 0x14003A318–0x14003BCB8 `[V]`
Per-sensor object: `+0x18` state (1 registered, 2 powered down, 3 open, 4 streaming); `+0x20` device handle; `+0x28/+0x30/+0x38` helper objects created on open (FUN_14003bd90: sizes 0x8D8 / 0x548 / 0x1CB0, constructors FUN_14003e980 / FUN_14003d9b8 / FUN_14003c670).

"exact" = AVStream requires ReturnedLen == size. "≤" = it requires ReturnedLen ≤ size.

**Lifecycle**

| Wrapper | Cmd | In | Out | Notes |
|---|---|---|---|---|
| a318 Init | **0x00** | – | – | open/power-on; state 1→3. Followed by **0x18** (out 0x10, exact) whose 4 u32 go to ISP vtable+0x88; 0x14 tolerated |
| a440 Deinit | **0x01** | – | – | if streaming, stop first; then close |
| a4ec Start | **0x02** | – | – | state 3→4 |
| a55c Stop | **0x03** | – | – | state 4→3 |
| a5cc | **0x04** | – | – | reset? |
| a644 Suspend | 0x01 | – | – | state 3→2 |
| a6c4 Resume | 0x00 | – | – | state 2→3 |

**Identification and detection** (called from FUN_14003bf68)

| Cmd | In | Out | Notes |
|---|---|---|---|
| 0x0C | – | 0x3C ≤ | capabilities |
| 0x0D | – | 0x10 | 0x14 accepted |
| 0x0F | – | 0x38 ≤ | identification strings, two-phase |
| 0x13 | – | 0x0C ≤ | |
| 0x15 | – | 0x14 ≤ | |
| 0x16 | – | 0x44 ≤ | |

**Info queries**

| Cmd | In | Out | Notes |
|---|---|---|---|
| 0x0B | – | 8 ≤ | |
| 0x10 | – | 8 ≤ | 0x14 → default 1 |
| 0x11 | – | 0x240 ≤ | 0x14 → field +0x0C = 1 |
| 0x12 | – | 0x24 ≤ | |
| 0x14 | – | 0x0C ≤ | |
| 0x17 | – | 0x38 ≤ | |
| 0x1A | – | 0x18 ≤ | |
| 0x1B | – | 8 | needs ReturnedLen ≠ 0 |
| 0x1F | – | 0x10 ≤ | |
| 0x21 | – | 8 | exact |
| 0x22 | – | 4 | |
| 0x41 | – | 0x0C | needs ReturnedLen ≠ 0 |
| 0x49 | – | 0x0C ≤ | |
| 0x4E | – | 0x24 ≤ | |
| 0x4F | – | 4 ≤ | |
| 0x19 | – | caller-sized | |
| 0x3B | – | 0x40C | |

Frame-time helper (ba08): calls 0x28 (out 0x0C, exact), 0x15 (0x14, exact) and 0x16 (0x44, exact), then computes `(f15[1]/1e6 · f28[1]) / f16[0]`.

**Modes**

| Cmd | In | Out | Notes |
|---|---|---|---|
| **0x1C** | 4: type 0→1, 1→4, 2→2 | **0x1DA8** ≤ | mode list `[H]` |
| **0x1E** | 0x18: {u32, u32, type, u64, id} | 1 byte | mode query `[H]` |
| 0x0E | 0x14 | 0x38 ≤ | |
| 0x20 | 4 | 0x10 | exact |

**Tuning tables** (input header contains version `0x0304`)

| Cmd | In | Out | Notes |
|---|---|---|---|
| 0x07 | 0x10 | 0xBC8 | |
| 0x08 | 0x10 | 0xAC6C | |
| 0x0A | 0x20 | 0xE854 | |
| 0x4D | 0x10 | 0x884C | |
| **0x09** | 0x10 | 0xE854 | **GetChromatixDataFromDriver**; on 0x14 falls back to **0x06** (in 0x0C). The ARM32 provider copies a static table `DAT_004524f8` (0xE854 bytes) for both. |

**Configuration and control**

| Cmd | In | Out | Notes |
|---|---|---|---|
| 0x05 | 1 | – | |
| 0x29 | 0x0C | – | |
| 0x3E | 8 | 8 | |
| 0x42 | 1 | – | |
| 0x43 | 4 | – | values 1/2/5 |
| 0x45 | 0x20 | – | |
| 0x47 | 4 | – | loop count ≥ 1 |
| 0x4A | variable | variable | |
| 0x4B | 8 | – | |
| 0x4C | 4 | – | |

Runtime-tuning helpers (`CameraSensorserviceRuntimeTuning`, 0x14003C7E8–0x14003D798): **0x1D** = get entry (in/out 0x0C), **0x2F** = set entry / re-init AF table (in 0x0C), **0x2E** = SetLensMove (in 0x10). These are not required for a first stream `[H]`.

Still to extract: the call sites at 0x14003F498–0x14003FAC8 (likely the 0x1CB0 helper object from FUN_14003c670) and about 150 call sites at 0x14008C000+, which belong to the capture/ISP pipeline (mode set, AEC results, per-frame calls). That is where the **stream-start call order** lives.

The **ARM64 numbering differs from the ARM32 provider for some commands** (ARM32 uses 0x72 for 0x884C, while ARM64 uses 0x4D). The two binaries are different API revisions, so each command's semantics must be cross-checked.

## 3b. Sensor-service parameter table (stream configuration) `[V]`
FUN_14003e980 builds a 0x8D8-byte **parameter block**. Each parameter is an object `{vtable, data[N], handle, u32 cmd, u8 enabled}`:
- `Set` (vtable slot 0) = `Dispatch(handle, cmd, &data, N, NULL, 0, NULL)`
- `Get` (slot 3) = `Dispatch(handle, cmd, NULL, 0, &data, N, &ret)`
- A disabled parameter returns 0x14 without calling the driver.

| Cmd | N | Cmd | N | Cmd | N |
|---|---|---|---|---|---|
| 0x23 | 8 | 0x30 | 4 | 0x38 | 8 |
| 0x24 | 0x0C | 0x31 | 4 | 0x39 | 8 |
| 0x25 | 0x0C | 0x32 | 8 | 0x3A | 0x10 |
| 0x26 | 0x0C | 0x33 | 0x0C | **0x3B** | **0x40C** |
| 0x28 | 0x0C | 0x34 | 0x0C | **0x3C** | **0x28** |
| 0x2A | 8 | 0x35 | 0x1C | 0x3D | 0x0C |
| 0x2C | 0x18 | 0x36 | 0x10 | 0x3E | 8 |
| 0x2D | 4 | 0x37 | 8 | 0x3F | 0x0C |
| 0x2E | 0x10 | | | 0x40 | 8 |
| | | | | 0x44 | 0x18 |
| | | | | 0x45 | 0x20 |
| | | | | **0x46** | 0x20 (SetAECResults in the ARM32 provider) |
| | | | | 0x4C | 4 |

Parameter vtables (Set at slot 0, Get at slot 3):

| Vtable | N |
|---|---|
| 0x179030 | 8 |
| 0x179060 | 0x0C |
| 0x179090 | 0x1C |
| 0x1790C0 | 3 |
| 0x1790F8 | 0x40C |
| 0x179128 | 0x28 |
| 0x179158 | 0x10 |
| 0x179188 | 0x20 |
| 0x1791B8 | 0x18 |
| 0x1791E8 | 4 |

**Preview start** (core FUN_14001ff58, `"CoreProfile:Configure Sensor Starts"`):
1. Start the gyro service.
2. `SetVideoMode(mode)`.
3. ISP calls; send the video capture resolution.
4. Wait.
5. `SelectTuningData` / `SetCurrentTuningDataSet` / `ReApplyParms` (Chromatix).
6. Configure ELFS (3A).
7. "Configure VFE Starts".

**`CPreviewConfigurer::Configure`** (FUN_140041518):
1. Runs the configurer chain 0, 0x21, 0x22, 5, 6, 0x23, 0x24, 0x25, 0x0E, 0x11, 0x27, 0x28, (3), 0x13. **Each step tolerates 0x14 (unsupported).**
2. Fills the 0x28-byte block and **Sets cmd 0x3C. This one must succeed.** Layout:

   | Offset | Contents |
   |---|---|
   | +0x00/+0x04 | two u32 from camera-device vtable+0xAD0 |
   | +0x08 | capture type: 1 preview, 4 video, 8 burst, 0x10 HDR |
   | +0x0C | from vtable+0x80 |
   | +0x10 | from vtable+0x90 |
   | +0x14 | 1 |
   | +0x18/+0x1C | from vtable+0xA68 / +0xA70 |
   | +0x20/+0x24 | 1.0f, 1.0f |
3. Runs configurer 1.

**Consequence:** most configuration commands can safely answer 0x14 in a first implementation. The hard requirements are the detection set, Init (cmd 0), mode list (0x1C), 0x3C, Start (2) and Stop (3), plus whatever the ISP needs for CSI (likely 0x3B / 0x0E / 0x1C contents). Which unknown commands are truly fatal is best measured on hardware: log every call and reply 0x14 by default.

## 3c. HARDWARE RESULT: v0.4.0 probe, 2026-11-30 (avs-probe-dump (1).log) `[V]`
After a reboot consumed the one-shot arm, AVStream opened the rear interface (**GETFNTABLE ×3**) and issued **69 commands**. No crash. Sequence:
1. **Detection ×2** (seq 0–6, 7–13): 0x0F, 0x0F (two-phase), 0x16, 0x15, 0x13, 0x0D (→0x14, tolerated), 0x0C. All canned replies were accepted, so **the sensor was detected**.
2. **Parameter-block init** (seq 14–43): a Get of every parameter in §3b order (0x23, 0x25, 0x26, 0x28, 0x2A, 0x2C, 0x2D, 0x2E, 0x30, 0x31, 0x3B, 0x32…0x39, 0x4C, 0x3A, 0x3C, 0x3D, 0x3E, 0x3F, 0x40, 0x46, 0x44, 0x24, 0x45) with exactly the static sizes. All returned 0x14, tolerated.
3. 0x1D (runtime tuning, in/out 0x0C, all zero) → 0x14, tolerated.
4. **0x00 open** → OK. 0x18 (0x10) → 0x14, tolerated. 0x11 (0x240) → 0x14, tolerated. 0x0C ×2 → OK.
5. **0x14 ×17** (out 0x0C) → 0x14 each. Semantics `[U]`: likely a loop or poll.
6. **0x1C mode list** (in = u32 **1**, i.e. preview type; out 0x1DA8) → 0x14.
7. **0x01 close.** AVStream abandoned the sensor at this point.

⇒ **The first hard requirement is the mode list (cmd 0x1C, 0x1DA8 bytes)**, and possibly cmd 0x14 before it.

Every static size and command number in §3a/§3b was confirmed on hardware.

## Original-sensor replies vs the ARM64 contract (2026-12-01) `[V]`

- **ARM32 open (cmd 0x00) fills the reply blocks** (`FUN_00404790`, called from PowerOn): +0x20.. (cmd 0x0B), +0x30..+0x6C (0x0C), +0x70..+0x90 (0x0F ID strings), +0xB4/+0xB8 (0x10: ctx+0x6C, CSID index), +0x2FC.. (0x12), +0x32C..+0x334 (0x14: mode-entry +0x8B0, 2, +0x8B4), +0x34C..+0x384 (0x16, mostly 0), +0x398..+0x3A4 (0x17: 1 and mode-entry +0x84/+0x88/+0x8C), +0x3E8..+0x404.
- **Cmd 0x11 (the 0x240-byte per-channel CSI table) stays all-zero at open.** `FUN_00404790` fills it only when the chip family is 10/11, which `FUN_0041fb14` never returns. Otherwise only ConfigResolution (0x3D) fills it. So during AVS OnInitialize the original returns **status 0 with 0x240 zero bytes**. Our probe returns **0x14 (unsupported)** for 0x11. That is a real difference, although AVS did not log a GetISPIFInfo failure.
- **The ARM64 AVS layouts differ from the ARM32 sensor's**, so the ARM32 replies cannot be copied 1:1:
  - 0x0C: AVS reads 0x3C bytes, ARM32 writes 0x40.
  - 0x16: 0x44 vs 0x4C.
  - 0x3D: AVS sends it with a 0xC-byte output, while ARM32 0x3D is ConfigResolution (0x30).
  - 0x44: AVS expects 0x18 bytes, while ARM32 0x44 is GetInfoRawNVMData (8).
  - Several AVS commands (0x25, 0x26, 0x2A, 0x2C–0x40, 0x4C) are not handled by the ARM32 dispatcher at all, which returns 0x14 for them.
  - ⇒ The meaning of each ARM64 command must come from the **ARM64 AVS consumer** of that command. The ARM32 sensor only supplies the values.

### The 0x23–0x4C batch is a property-support probe (2026-12-01) `[V]`

- AVS calls the dispatcher from 243 sites, with no command table. The batch at the start of each OnInitialize
  (0x23, 0x25, 0x26, 0x28, 0x2A, 0x2C–0x40, 0x44–0x46, 0x4C; In = 0, small Out) comes from
  generic **sensor-property objects**. Example: `FUN_14003F498` keeps the command at obj+0x20, a
  "supported" flag at obj+0x24 and the value at obj+8, and sends `Dispatch(cmd, obj+8, 0xC)` only if
  supported, otherwise returning 0x14.
- Answering 0x14 marks a property unsupported, and AVS carries on (OnInitialize reaches VFE init). These
  are runtime controls (exposure/gain/AF-type), **not ISP/ISPIF setup inputs**.
- **Consequence for the ISPIF reset:** the reset itself (ISP `FUN_14001EE40`) writes fixed values
  (0xF1FFF/0xF1FF9) plus a mask derived from ISP context and waits 2000 ms. It reads no
  sensor reply. Mapping the remaining property commands is still needed for streaming/3A later,
  but it is not expected to unblock the reset.

Logging caveat: the logged IRQL (always 2) was sampled while holding the probe's own spinlock, so it is meaningless. The next build samples IRQL at dispatch entry. Real implementations (CCI, power) must assume they may be called at DISPATCH_LEVEL until this is measured.

## 3d. HARDWARE RESULT: v0.4.1 probe, 2026-11-30 (avs-probe-dump (2).log) `[V]`
- GETFNTABLE ×5, **389 commands**. The log holds the first 128.
- **Every call arrives at IRQL 0 (PASSIVE_LEVEL).** Real sensor work (CCI, power) can run synchronously in the dispatcher.
- **The format chain is accepted:** after cmd 0, 0x18 and 0x11 (both → 0x14) and 0x0C ×2, AVStream runs 0x14 → 0x15 → 0x16 → 0x17 → 0x10 seventeen times per init attempt. All succeed; in v0.4.0 each stopped at 0x14.
- **The mode list is accepted:** 0x1C is called 3× per attempt (9 in total) and all succeed.
- **Then cmd 1 (close)** follows. There are three attempts in total, each with exactly these commands.
- Never issued: 0x09/0x06 (Chromatix), tuning tables, 0x3C set, 0x1E, start (2).
- ⇒ The failure now lies **after the mode list and before tuning selection**, i.e. VFE::CService::Initialize or InitializeData. A dedicated RE pass is in progress → AVS_VFE_INIT_REQUIREMENTS.md.

## 4. What remains
1. Extract every ARM64 sensor call site: the wrapper cluster `0x14003A318–0x14003BCB8`, about 50 functions, plus the inline calls. Record (cmd, in/out sizes) and how each output field is consumed.
2. Recover the ARM64 call **order**: detection → OnInitialize → stream start. This determines which commands are needed for a first stream.
3. Recover CSIPHY/CSID programming: the ARM32 provider maps two MEM resources in PrepareHardware (`DAT_00832060/64`). AVStream logs "RDI Info from Sensor … nCSIDIndex … csiDT", so part of the CSI configuration is reported to AVStream through a command.
4. Implement it in our driver:
   - register `{5E34E1C5-…}`;
   - answer IOCTL `0x2326AB` with a handle;
   - implement the dispatcher, behind a registry switch so a contract bug cannot take AVStream down at boot.
