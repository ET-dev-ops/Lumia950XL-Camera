# Video configuration after the MMU6 fix: `StartVideo` → `OnConfigureVideo` (recovered 2026-12-01)

Labels: `[V]` decompiled/disassembled from the analysed binary; `[HW]` observed on the phone; `[H]` hypothesis.
Binary: ARM64 `qccamavs8994.arm64.sys` (SHA-256 `f5b1542d…1439`, identical to the phone's copy). Exports:
`reverse-engineering/reports/ghidra/targeted/qccamavs8994.arm64.sys/videoconfig/`.

## 1. What failed on the phone `[HW]` (v0.4.15)

All three attempts got further than ever before:
1. `OnInitialize` succeeds.
2. `VcmManager::ActivateVcm` succeeds.
3. The preview pin goes STOP → ACQUIRE → PAUSE.
4. On PAUSE → RUN, `CCaptureFilter::StartVideo` → `OnConfigureVideo` fails. Trace:
   - "Error sending video capture resolution with result 20";
   - "Error configuring Service: Configurer Type: 42, Result 20" → `SetState` 0xE8010014.

## 2. `OnConfigureVideo` body `FUN_14001ff58` `[V]`

1. Settings `SetVideoMode`.
2. **Sensor service vtable `+0x108` → command 0x4B** ("send video capture resolution", in 8 bytes, no out). A failure here is
   **only logged**, so it is not the fatal step.
3. **`FUN_14001fec0(sensorService, 0x2A)`:**
   - `GetConfigurer(0x2A)` (vtable `+0x28`) returns the configurer; then `configurer->Configure()` runs.
   - A non-zero result is fatal ("Error configuring Service …").
4. Then: tuning (`SelectTuningData`), ELFS/3A for video, and "Configure VFE" (VFE service configurer 0x2A).

Sensor-service method table (`[V]`, base **0x140177C30**; the first slot is the 0x00 open wrapper):

| Slot | Target | Meaning |
|---|---|---|
| `+0x28` | `FUN_14003a610` | GetConfigurer. Needs sensor state 3/4, else 0x0D. Delegates to the configurer container at `this+0x30`, vtable `+0x10` |
| `+0x48` | `FUN_14003a818` | GetChromatixData → cmd 0x09 |
| `+0x100` | `FUN_14003b148` | cmd 0x0E (in 0x14, out ≤ 0x38) |
| `+0x108` | `FUN_14003b418` | **cmd 0x4B**, send video capture resolution |

## 3. Configurer type 0x2A = `Camera::Core::Sensor::CPreviewConfigurer` `[V]`

- **Container GetConfigurer** `FUN_14003e438`: jump table at 0x14003E474, one signed 16-bit entry per type, scaled ×4. Type 0x2A →
  0x14003E648: if the byte at `container+0x4C8` is set, it returns the configurer at `container+0x4A8` (vtable **0x140178CF8**);
  otherwise it returns 0x14 ("Error *getting* configurer"). The phone log said "Error *configuring*", so the configurer existed.
- **`Configure` = `FUN_140041518`** (its own log string names it `Camera::Core::Sensor::CPreviewConfigurer::Configure`):
  1. Runs the sub-configurers `0, 0x21, 0x22, 5, 6, 0x23, 0x24, 0x25, 0x0E, 0x11, 0x27, 0x28, (3), 0x13`. **Each tolerates 0x14.**
  2. Builds a 0x28-byte preview request at `helper+0x7B8` from camera settings and sensor queries (layout in section 5).
  3. **`FUN_14003fa90(helper+0x7B0)`, the SET of the preview request. Fatal on any non-zero result.**
  4. Runs sub-configurer type 1 (0x14 tolerated).

## 4. The fatal SET is command 0x3C, disabled by our earlier 0x14 reply `[V]`

- `helper` is the 0x8D8-byte object from `FUN_14003e980`. Its member at `+0x7B0` has class vtable 0x140179128:
  `[0]` SET `FUN_14003fa90`, `[2]` Init `FUN_14003fa30`, `[3]` GET `FUN_14003fac8`.
- `FUN_14003e980` initialises it as **`Init(device, 0x3C)`**, and the next member (`+0x7F0`, generic class 0x140179060) as `Init(device, 0x3D)`.
- **Init `FUN_14003fa30`:**
  - store command 0x3C;
  - set the enable flag `+0x3C = 1` and zero the 0x28-byte buffer;
  - **GET** = `cmd 0x3C, in none, out 0x28`;
  - **only if the result is exactly 0x14, clear the enable flag.** The returned bytes are not validated.
- **SET `FUN_14003fa90`:** if the enable flag is 0 it **returns 0x14 without calling the sensor**. Otherwise it sends `cmd 0x3C, in 0x28, no out`.
- **Phone evidence:**
  - Every session's configurer burst shows `0x3C in 0 out 40 → 0x14` (our canned reply). The enable flag was therefore cleared.
  - The later SET short-circuited to 0x14 inside AVS. No 0x3C SET (in 0x28) ever reached the probe, consistent with the log.
- The 0x3D member behaves the same with a 0x0C-byte GET (generic class, `FUN_14003f440` / `FUN_14003f4d0`).

## 5. Preview request (SET payload, 0x28 bytes) as filled by `CPreviewConfigurer` `[V]` fields, `[H]` meaning

| Offset | Source | Note |
|---|---|---|
| +0x00 / +0x04 | camera settings vt `+0xAD0` (two u32) | `[H]` preview size or mode |
| +0x08 | capture type: 1 (preview/video), 4 (ZSL/still), 8 (burst), 0x10 (video HDR) | from settings `+0xAE0` / video-mode-ext bits |
| +0x0C | sensor query `+0x80` result word | `[H]` |
| +0x10 | sensor query `+0x90` result word | `[H]` |
| +0x14 | 1 | |
| +0x18 / +0x1C | settings `+0xA68` / `+0xA70` | `[H]` frame-rate range |
| +0x20 / +0x24 | 1.0f, 1.0f | scale factors |

## 6. W10M comparison `[V]`

- The W10M ARM32 rear sensor has no 0x3C case. Its **0x3D `ConfigResolution`** (`FUN_00403a10`) takes a **0x30-byte** request (opMode, width,
  height, max frame interval, zoom) and computes the CSI/PHY parameters from the DCC mode table (`REAR_SENSOR_CSI_PROGRAMMING.md`).
- The ARM64 0x3C request is 0x28 bytes with a different layout, so this is an API-revision difference (like 0x4D/0x72). The ARM64 AVS's preview request
  has no direct W10M reply to copy.
- **0x4B** differs too: ARM32 0x4B is a GET (0x1C bytes out); the ARM64 AVS sends 8 bytes in. ARM64 tolerates a failure there.
- **0x12** (ARM32 returns 0x24 bytes from handle+0x2FC) was answered 0x14 on the phone without visible harm.

## 7. Proposed v0.4.16 (needs approval to build and deploy)

- Probe answers **0x3C GET** (`In == NULL/0`, `OutLen == 0x28`): status 0 with 40 zero bytes. Contents are not validated, and the call only
  decides the enable flag.
- Probe answers **0x3C SET** (`InLen == 0x28`, no out): status 0, and records the 40-byte request in telemetry (`Avs3CRequest`, the last
  value seen) for decoding.
- Everything else unchanged, including the FD power-up.
- Expected:
  - `CPreviewConfigurer` passes and `OnConfigureVideo` continues to tuning, ELFS/3A and "Configure VFE".
  - Then likely sensor stream start (0x02), answered OK with no real stream.
  - **We will see the next AVS step and its errors. No image is expected:** the sensor is not really configured or streaming from these
    replies, and real mode programming plus CSI setup comes later.
- `[H]` Risk: AVS may start the VFE with no CSI input and wait for frames. A wait or timeout is likely, not a crash. Per-call flushed
  telemetry stays on.
