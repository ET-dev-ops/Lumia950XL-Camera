# v0.5.0 blockers: CPP next-state check, AEC sensor info, cmd 0x4B (RE 2026-12-02)

Labels: `[V]` decompiled/disassembled; `[HW]` phone evidence (`testing/logs/camtrace-2026-12-02-v050/`); `[H]` hypothesis.

Binaries (from `reverse-engineering/analysis/ghidra-input/`):
- `qccamisp8994.arm64.sys` (ISP + CPP driver);
- `qccamavs8994.arm64.sys` (AVS);
- W10M `qccamrearsensor_primarySMIApp8994.arm.sys`, `qccamavs8994.arm.sys`, `qccamisp8994.arm.sys`.

Ghidra exports:
- `reports/ghidra/targeted/qccamisp8994.arm64.sys/cpp/`;
- `reports/ghidra/targeted/qccamavs8994.arm64.sys/aec/` and `.../tnr/`.

## Summary

| Blocker seen in v0.5.0 | Cause | Fix direction |
|---|---|---|
| CPP rejects every frame: "Next State Buffer current size is not matching with the previous one 2560 0 1440 0" | Temporal BF (temporal denoise) is enabled. The required `SET_NEXT_STATE_BUFFERS` is only sent on a CPP output-buffer enqueue *after* stream start, but AVS enqueues all its buffers *before* stream start. So the first frame fails, no buffer is ever returned, and nothing is re-enqueued: a deadlock. W10M never used temporal BF. | Test: a 2nd recording in the same boot should pass `[H]`. Permanent fix: an ISP change (needs approval). Not a sensor-driver issue. |
| `AEC_process FAILED result 1` on every frame | AEC sensor info is never delivered because sensor **cmd 0x12** returns 0x14. Without it the AEC operating mode stays 0, and `AEC_process` fails for any mode other than 2/3/4. | Sensor driver: serve cmd 0x12 as W10M does. Also fill cmd 0x15 `+0x0C`/`+0x10` (pixel clocks, W10M values). |
| "Error sending video capture resolution with result 20" | New ARM64-only cmd 0x4B (8 bytes in: video width/height). AVS only logs the failure. The data goes to the sensor driver only. | None needed. It cannot cause the CPP 0×0 (that hypothesis is refuted). |

## 1. CPP next-state check (`qccamisp8994.arm64.sys`)

### 1.1 The check `[V]`

**CPP control dispatcher `FUN_1400160b0`:**

| Cmd | Name | In size | Notes |
|---|---|---|---|
| 0 | `SET_BANDWIDTH` | 4 | frame interval |
| 1 | `SET_NEXT_STATE_BUFFERS` | 0xB0 | calls `FUN_140016f68(desc, stream, 1)` |
| 2 | `PROCESS_FRAME` | 0x908 | calls `FUN_140016f68(desc, stream, 2)` **only if descriptor byte `+0x768` (Temporal BF enable) ≠ 0** |
| 5 | `GET_CAPABILITIES` | – | |
| 6 | `RESERVED` | – | |

- `PROCESS_FRAME` also rejects Temporal BF on a non-real-time (snapshot) stream.

**`FUN_140016f68`, cmd 1 (set):**
- Requires an interleaved stream format (`stream+0xA8` ∈ {1, 2}).
- Validates two planes:
  - plane 1: width, height and address ≠ 0, stride a multiple of 16;
  - plane 2: width = plane-1 width, height = plane-1 height / 2, stride ≥ the 16-aligned width, address ≠ 0.
- Copies the 0xB0-byte descriptor to `stream+0x98`.

**`FUN_140016f68`, cmd 2 (process-frame check):**
- Compares the frame's output width/height (`desc+0x70/+0x72`, swapped when rotation `desc+0x84C & ~2` ≠ 0) with `stream+0x98/+0x9A`.
- A mismatch logs the error string (args: stream id, current W, stored W, current H, stored H) and returns 0xE.

**`[HW]`:** "2560 0 1440 0" means the stored next-state size is 0×0, so cmd 1 never ran. The trace has no "CPP Drv Processing CPP_CMD_ID_SET_NEXT_STATE_BUFFERS" line, although the same log bit prints every `SET_BANDWIDTH`.

### 1.2 Where the Temporal BF flag comes from `[V]`

- **ISP `FUN_140002328` builds the `PROCESS_FRAME` descriptor** (the "Buffer Info channel=…" log).
  - For video OUTPUT1 it copies the 0x7C-byte block at ISP state `+0x62360` to descriptor `+0x768` (`memcpy_s(desc+0x768, 0x7C, isp+0x62360)`).
  - Other channels use `+0x623DC`, `+0x62458`, `+0x624D4` and `+0x62550` (six 0x7C blocks = 0x2E8 bytes).
- **ISP internal command 0x13A** (`FUN_1400050d8`): `memcpy_s(isp+0x62360, 0x2E8, in, 0x2E8)`. AVS sends it from its TemporalDenoise configurer (`TemporalDenoise.cpp`, `FUN_1400a3920` / `FUN_1400a3ee0` / `FUN_1400a40a8`). That object keeps per-channel enables at `+0x08`, `+0x84`, `+0x100`, `+0x17C` and `+0x1F8` (0x7C stride).
- **AVS enables it when the CPP reports temporal support:**
  - `FUN_1400a4928` sends ISP internal cmd **0x13D** (out 3 bytes). The ISP forwards it as CPP cmd 5 `GET_CAPABILITIES`.
  - `FUN_14001b7a0` sets byte 0 = 1 for CPP HW versions `0x10000000`/`0x10010000`/`0x50000000`/`0x50010000` (version from `FUN_14001bc10`), and 0 for `0x20000000`.
  - `FUN_1400a4998` bypasses temporal BF only if byte 0 = 0, a property `0x85000030/31/32` (per output mode) is 1, or a settings flag is set.
  - `[HW]` The trace shows `GET_CAPABILITIES` at 8406.6 ms and no "Temporal denoise not supported by HW" message, so the CPP reported support.
- **W10M never used it:** the ARM32 AVS contains **no** TemporalDenoise code or strings. 307 such strings exist in the ARM64 AVS; 0 in ARM32. The ARM32 ISP has the same next-state check strings, but nothing drove it.

### 1.3 Why `SET_NEXT_STATE_BUFFERS` is never sent `[V]` + `[HW]`

- **Only one sender: ISP `FUN_140004d20(isp, ch)`.** Steps:
  1. Copy the channel's 0x24-byte CPP stream record (ISP `+0x5FA14`, filled by internal cmd 0x123).
  2. **If record byte `+0x20` = 0:** clear the pending flag and return (`cbz w8` at `0x140004e0c`).
  3. Take the channel's **CPP output-buffer queue** (ISP `+0x5F058 + ch*8`; for ch 0 this is the queue `OUTPUT1_OUTPUT_BUFFER_ENQUEUE` fills).
  4. **If it is missing or holds < 2 buffers:** return *without* clearing the flag (`b.cc` at `0x140004e3c`).
  5. Otherwise dequeue 2 output buffers as next-state input/output and fill them with 0x80.
  6. Build the 0xB0 descriptor from their size and stride, then send CPP cmd 1 ("SetCPPNextStateBuffers successful/failed for %d").
  7. Clear the pending flag ISP `+0x629A5 + ch`.
- **It is called only from the CPP buffer-enqueue commands** (`FUN_1400050d8` cases 0x126/0x127/0x128 = OUTPUT1/2/3, 300/0x12D = OUTPUT1/2_ISP), and only if that channel's pending flag is set.
- **The pending flags (`+0x629A5…+0x629AA`) are set to 1 only by:**
  - `FUN_140004ad8`: the per-stream `SET_BANDWIDTH` sender. It is called at the end of the frame-drop-pattern setup in `FUN_140005ff0`, at stream start.
  - The CPP flush cases (0x12F/0x130/0x131/0x135/0x136).
  - Session reset (internal cmd 0x13F) clears state only up to `+0x62998`, so **the flags persist** while the ISP stays loaded. They start at 0 `[H: zero-initialised device context]`.
- **v0.5.0 sequence `[HW]`** (`decoded-live26.txt`):
  1. 8916.1–8916.2 ms: AVS `SendBuffersToCpp` → five `CPP_CMD_ID_OUTPUT1_OUTPUT_BUFFER_ENQUEUE result = 0`. The flags are still 0, so nothing is sent.
  2. 8916.2 ms: `OnStartVideo` → ISPIF start → "Frame Drop pattern" → 8916.5 ms `SET_BANDWIDTH` for streams 1 and 3. **The flags become 1 here, after all buffers are queued.**
  3. 9089.8 ms onward: each `PROCESS_FRAME` (Temporal BF on) fails 0xE → "OnIspNotification: Rolling back" → the VFE buffer is re-enqueued. No CPP output buffer is ever completed or re-enqueued, so the pending flag is never acted on: **deadlock**, repeated 265 times.
  4. 23293.7 ms: stop → CPP flush OUTPUT1/OUTPUT3 → the flags are set to 1 again and remain set.
- **Correction to `CSI_RECEIVER_REGISTER_SPEC.md` §9.2:** the "Buffer Info" `OUTPUT plane1 = FFFFDC0E02C2F000` has low 32 bits **0x02C2F000**. That is exactly the first CPP output buffer AVS enqueued ("EnqueueBuffer channel = 1, Plane1 = 0000000002C2F000, Plane2 = 0000000002FB3000"). The high half is a print artifact `[H: %p of a 32-bit field]`, not a wrong address.

### 1.4 Consequences and options

- **Testable prediction `[H]`, no driver change:** a **second recording in the same boot** should get past the check.
  - The flags are already 1 from run 1, so on run 2 the 2nd output-buffer enqueue triggers `FUN_140004d20` (≥ 2 queued).
  - It uses 2 of the 5 output buffers as next-state buffers (sized 2560×1440 NV12, matching the frame) and leaves 3 for output.
  - What could still fail: record `+0x20` = 0 at that moment, or the next-state descriptor validation.
- **Permanent fix candidates (each needs approval; none is implemented):**
  1. **Report "no temporal support" from the CPP:** ISP `FUN_14001b7a0`, byte 0 = 0. AVS then bypasses temporal BF, which is **W10M behaviour** (no TBF). A small extension of the existing ISP patch. Byte 1's meaning is still unknown and must be checked before patching.
  2. **Make the flags 1 before the first enqueue**, for example by an ISP-side initialisation. This keeps temporal denoise but needs a code cave.
  3. **AVS property `0x85000030/31/32`** (per-output bypass): its source is not yet RE'd (registry or app property `[H]`). If externally settable, no binary patch is needed.

## 2. AEC: `AEC_process FAILED with result = 1` (`qccamavs8994.arm64.sys`)

### 2.1 Chain `[V]`

- **`CAECProperty::SetSensorInformationForPreview` = `FUN_1400f1018`.** It reads, through CCameraSettings (vtable 0x140179EE0), in this order:

  | Settings slot | Function | Sensor-service slot | Sensor cmd | Field used |
  |---|---|---|---|---|
  | `+0x658` | `FUN_14004a780` (PClk) | `+0xC0` → `FUN_14003bc18` | **0x15** (out 0x14) | `+0x0C` |
  | `+0x660` | `FUN_14004a7e0` (PClksPerLine) | `+0xC8` → `FUN_14003bc68` | **0x16** (out 0x44) | `+0x04` |
  | `+0x690` | `FUN_14004a988` | `+0xC0` (0x15) | 0x15 | `+0x04` (frame interval µs → fps Q8 = 1e6/x·256) |
  | `+0x6F0` | thunk `FUN_14004ade8` | `+0xC8` (0x16) | 0x16 | whole block: `+0x00`, `+0x20/+0x24`, `+0x3C × +0x40` |
  | `+0x618` | `FUN_14004a2a8` | `+0xA8` → `FUN_14003ad70` | **0x12** (out 0x24) | `+0x0C` |

  The ARM64 slot→command mapping comes from the MOVZ immediates in each wrapper: `+0xB0` = 0x13, `+0xC0` = 0x15, `+0xC8` = 0x16, `+0xA8` = 0x12.
- **Only on success** does it fill the AEC sensor-info record and call `AEC_set_parameters` (`FUN_14021d6c8`) with **type 0x26**. Otherwise it logs "FILE: CAECProperty.cpp LINE: 353 RETURN: %d" (`0x161`).
- **Type 0x26 is the only writer of the AEC operating mode** (`*aec = param[0x17]` = 2 or 4 from `FUN_1400f1860`, VideoMode).
- **`AEC_process` (`FUN_14021a618`):**
  - op_mode 2/4 → `FUN_1402180a0`; op_mode 3 → `FUN_140218aa8`; any other value → result 0.
  - It returns `result == 0` (`cset eq` at `0x14021a718`), so **1 = failure**.
  - `RunAECCore` (`FUN_1400ebd90`) jump table: 1 → "AEC_process FAILED with result = 1" (CAECElfs.cpp 756/759).
- **`[HW]`:** three "CAECProperty.cpp LINE: 353 RETURN: 20" at init (7243/7948/8088 ms), then 266× "AEC_process FAILED with result = 1". Our cmd 0x12 goes to the default case (0x14 = 20). **So the AEC never received sensor info and its op_mode stayed 0.**

### 2.2 What W10M returns `[V]`

- **Cmd 0x12** (dispatcher `FUN_00402138`): exactly 0x24 bytes copied from handle `+0x2FC`. The open handler `FUN_00404790` writes (assembly `0x404842`–`0x40485a`; `r9 = 1`, `r8 = 0`, `s0` = literal at `0x404974` = 0.0f):

  | Off | Value |
  |---|---|
  | +0x00 | 1 |
  | +0x04 | 0 |
  | +0x08 / +0x0C / +0x10 | 0.0f |
  | +0x14 | handle+0x310, not written by open `[H: 0]` |
  | +0x18 / +0x1C / +0x20 | 0 |

  The only other writer is `FUN_00403968`, which sets `+0x00` to 3 or back to 1. So the AEC's field `+0x0C` is always 0.
- **Cmd 0x15** after ConfigResolution (`FUN_00403a10`):

  | Off | Value | Mode 4 |
  |---|---|---|
  | +0x00 / +0x04 | mode `+0x8D0` (frame interval) | – |
  | +0x08 | handle+0x340 = 0 | – |
  | **+0x0C** | `(int)(mode+0x874 vt_pix_clk Hz ÷ mode+0x8C8 (1.0f))` | 460,687,500, the value we already serve in cmd 0x0E `+0x20` (`LUMIA_DCC_MODE_VT_PIX_RATE_HZ`) |
  | **+0x10** | mode `+0x7C` op_pix_clk Hz | 460,800,000 (`LUMIA_DCC_MODE_PIX_RATE_PPS`; `[H]` op_pix total, as in `REAR_SENSOR_CSI_PROGRAMMING.md` §8a) |

  Our v0.5.0 reply leaves `+0x0C`/`+0x10` at 0. So even with 0x12 fixed, the AEC would see PClk = 0.

### 2.3 Proposed sensor change (v0.5.1; built 2026-12-02, see §4)

1. **Cmd 0x12:** in = none, out exactly 0x24. Reply with the W10M open-state block `{1, 0, 0.0f, 0.0f, 0.0f, 0, 0, 0, 0}`, status 0. Not gated: W10M has these values from open.
2. **Cmd 0x15:** keep the gate. Fill `+0x0C = 460,687,500` and `+0x10 = 460,800,000`; `+0x00/+0x04` stay the measured 53,691 µs.
3. **Expected `[H]`:** "LINE: 353" disappears and the AEC runs in op_mode 2. Whether `FUN_1402180a0` then succeeds is not analysed. It also needs the chromatix AEC tables (served since v0.4.12) and stats (arriving).

## 3. Cmd 0x4B "send video capture resolution" `[V]`

- **ARM64 sender `FUN_14003b418`** (sensor-service `+0x108`): `{w, h}` from settings vt `+0xAC8` → `Dispatch(sensor, 0x4B, &wh, 8, NULL, 0)`. `OnConfigureVideo` only logs a failure (`VIDEO_CONFIG_PREVIEW_CONFIGURER.md` §2).
- The data reaches **only the sensor driver**. The CPP stream size comes from `SET_NEXT_STATE_BUFFERS` (§1), so **0x4B cannot explain the CPP 0×0**. The earlier `[H]` in `CSI_RECEIVER_REGISTER_SPEC.md` §9.2 is refuted.
- **W10M:** the ARM32 AVS has no "video capture resolution" string. The ARM32 sensor's 0x4B is a different command: a GET with out 0x1C through the library callback at ctx `+0x2E7B4`.
- **Decision:** keep 0x14. Accepting it would only silence a log line and is not derived from W10M.

## 4. v0.5.1 build (2026-12-02)

Implements §2.3 in the sensor driver only. Installed and tested the same day: **regression**, see §5.

- **Cmd 0x12** (`avsprobe.c` `LumiaAvsCmd12Reply`, table `g_LumiaAvsCmd12`): exactly 0x24 B = `{1, 0, 0, 0, 0, 0, 0, 0, 0}` (the three 0.0f fields are the bit pattern 0). Size query (NULL out) returns 0x24; a short buffer returns 0x0E. Not gated: W10M holds this block from open. Canned, no hardware access. `LUMIA_AVS_CMD12_SIZE` = 0x24 in `lumia_sensor.h`.
- **Cmd 0x15** (`LumiaAvsOutputRate`): after the existing configured gate (first 0x3C SET of the session), `+0x0C = LUMIA_DCC_MODE_VT_PIX_RATE_HZ` (460,687,500) and `+0x10 = LUMIA_DCC_MODE_PIX_RATE_PPS` (460,800,000). `+0x00/+0x04` are unchanged (53,691 µs); `+0x08` stays 0, as in W10M (handle+0x340). Before the gate the reply is still all zeros.
- **Not modelled:** W10M `FUN_00403968` moves cmd 0x12 `+0x00` between 1 and 3. The AEC reads only `+0x0C` (§2.1), so this does not matter for the AEC path.
- **Verifier** (`tests/verify_sensor_package.py`): cmd 0x12 handler once, size 0x24, table contents, zero-then-copy order, no hardware access or gating; cmd 0x15 has exactly four field writes, `+0x0C`/`+0x10` after the gate, and the generated DCC clocks are 460,800,000 / 460,687,500.
- **Decoder** (`tools/decode_probe_dump.py`): prints the cmd 0x12/0x15/0x16 counts from `AvsCmdCounts`, plus cmd 0x15 served/gated.
- **Build:** DriverVer 12/02/2026, 0.5.1.0. MSBuild 0 warnings, 0 errors. Inf2Cat and verifier PASS for both configurations. Test-signed.
  - Release `.sys` SHA-256 `C2B358CB8A4E7A5441C636D76CDDD5A33AF625D13ED505184E4ED4A770A477D8` (214,112 B).
  - Debug `.sys` SHA-256 `5D8DD26C3ECCA85F4E17B4C26E7878272C703AEB9C4F8531F61E87C4663F56D0` (247,904 B).
- **Test plan (needs approval):** install v0.5.1, then run two `tests/MediaCapture-Test.ps1` recordings in one boot.
  - Recording 1 checks the AEC: "CAECProperty.cpp LINE: 353" should be gone; look for whether "AEC_process FAILED" stops or changes. `FUN_1402180a0` has not been analysed, so another AEC failure is possible.
  - Recording 2 checks the CPP prediction of §1.3 (the pending next-state flags survive session reset, so `[H]` the 2nd stream should not deadlock).
  - The CPP blocker of recording 1 is expected to remain: v0.5.1 does not touch the ISP.

## 5. v0.5.1 on the phone (2026-12-02) `[HW]`

Install `oem207.inf` (all 3 sensor nodes 0.5.1.0, System32 hash = Release). Armed boot 20261201201035. Two `MediaCapture-Test.ps1` recordings (2560×1440, 10 s) in that boot, one ETW trace each. Evidence: `testing/logs/camtrace-2026-12-02-v051/` (`camtrace-live27a/b.etl`, `decoded-live27a/b.txt`, probe dumps after each recording, `mediacapture-test-v051-rec1/2.log`). No crash.

**Result: both recordings `RECORDED-NO-DATA`, and nothing streamed. The camera core initialisation now fails.**

- "CAECProperty.cpp LINE: 353" is gone: cmd 0x12 is answered (count 1 per recording).
- But at 7108.6 ms, still inside `OnInitialize`: "AEC_set_parameters: Aec_Error: Sensor Config input is wrong" (`aec_set.c(1834)`). Then "aec_calculate_sensitivity: Set sensor configuration has not been set" (`aec_set.c(184)`).
- At 7344.7 ms: "[CAECBracketing] [Config] Incorrect sensor information provided" (`CAECBracketing.cpp(200)`), then `CAECBracketing.cpp` 243 → `CAECElfs.cpp` 388 → `m_ELFS.Config() failed with result 14` → `OnInitializeServices() failed` → "OnInitialize() failed. Forcing uninitialization". The pin's STOP → ACQUIRE fails with 0xE801000E.
- So: no `OnConfigureVideo`, no cmd 0x3C SET (`AvsConfiguredSets` 0), no cmd 0x02, no SOF, no CPP or `AEC_process` messages. Recording 2 is identical (9 error lines each).
- **Why the values were wrong `[HW]`:** at that point the session's 0x3C SET had not happened. All cmd 0x15 replies (22) and cmd 0x16 replies (94) were the open-state zeros (`AvsRateGated` 22, `AvsRateServed` 0, `AvsGeometryGated` 94). The AEC got PClk 0, PClks per line 0 and frame interval 0.
- **Why v0.5.0 survived the same moment `[HW]`:** v0.5.0 `decoded-live26.txt` shows `SetSensorInformationForPreview` three times:
  - once inside `OnInitialize` at 7243 ms, before "Configure Sensor";
  - twice after "Configure Sensor Ends" (7783 ms), at 7948 and 8088 ms, when 0x15/0x16 were served (`AvsRateServed` 0x120).
  - In v0.5.0 all three stopped at cmd 0x12 (RETURN 20) *before* `AEC_set_parameters`, and the init-time failure was tolerated (`OnInitialize` LEAVING normally at 7313 ms).
- **The CPP prediction (§1.3) is untested:** neither recording reached streaming.

### 5.1 Next `[H]`, needs approval

- **Candidate v0.5.2:** gate cmd 0x12 on the same configured state as 0x15/0x16. Before the session's 0x3C SET it would return 0x14, the v0.5.0 behaviour, tolerated at init `[HW]`. After the SET it would return the W10M block. The two post-configure `SetSensorInformationForPreview` calls would then deliver the served PClk/line length/interval. This is an ARM64-ordering adaptation, not W10M behaviour: W10M serves 0x12 from open.
- **RE first (recommended):**
  - the validation behind `aec_set.c(1834)` (inside `AEC_set_parameters` `FUN_14021d6c8`, type 0x26): which sensor-info fields must be non-zero or in range, including the 0.0f cmd 0x12 `+0x0C`;
  - `CAECBracketing.cpp(200)`: what it checks, and why v0.5.0 did not reach it.
  Without this, the post-configure call could still be rejected.
- The phone now runs v0.5.1, which is worse than v0.5.0 (initialisation fails). It stays installed until the next build replaces it.

### 5.2 RE result (2026-12-02, `AEC_SENSOR_CONFIG_CHECK.md`) `[V]`

- The `aec_set.c(1834)` rejection is **not fatal**: `AEC_set_parameters` 0x26 stores op_mode and all fields, then returns 0 on both paths (W10M the same).
- The fatal error is **`CAECBracketing::Config`**: it needs a non-zero **sensor cmd 0x0E** reply (`+0x20` vt pixel clock, `+0x0C` line length), and our 0x0E is gated until the 0x3C SET.
- v0.5.0 survived only because `CAECElfs::Config` tolerates a 0x14 from `SetSensorInformationForPreview` and then skips CAECProperty, CAECStats and bracketing Config.
- W10M ran the same AEC code in the same order. It passed because its cmd 0x0E reads the sensor mode table, which the W10M open (cmd 0x00) fills before the open-state handler.
- **The candidate in §5.1 (gate cmd 0x12) is rejected:** it would skip those AEC config steps for good. **New proposal v0.5.2:** serve cmd 0x0E from open (W10M parity); everything else stays.
- **v0.5.2 built 2026-12-02** (`AEC_SENSOR_CONFIG_CHECK.md` §6) and tested the same day (see §6 below).

## 6. v0.5.2 on the phone: the 2nd-recording prediction is refuted `[HW]`

Evidence: `testing/logs/camtrace-2026-12-02-v052/` (two recordings in armed boot 20261201205522; details in `AEC_SENSOR_CONFIG_CHECK.md` §7).

- Both recordings now reach streaming (AEC init passes, one 0x3C SET each, 266/267 SOFs, 0 `AEC_process` failures). **The CPP next-state check is now the only blocker.**
- **Recording 1:** the same sequence as v0.5.0 (§1.3): five `OUTPUT1_OUTPUT_BUFFER_ENQUEUE` at 8481.2–8481.3 ms, then `OnStartVideo`, frame-drop setup and `SET_BANDWIDTH` for streams 1 and 3 at 8481.4–8481.6 ms. Every `PROCESS_FRAME` fails "2560 0 1440 0" (264×). At stop (22843 ms) OUTPUT1 and OUTPUT3 are flushed, then streams 1–6.
- **Recording 2 (the §1.4 test):** **no** "SetCPPNextStateBuffers" and no `SET_NEXT_STATE_BUFFERS` anywhere. The same order: enqueue ×5 at 6339.1–6339.2 ms, then `SET_BANDWIDTH` for the new streams 7 and 9. Every `PROCESS_FRAME` fails "2560 0 1440 0" (266×, microStreamID 7).
- **So the prediction is wrong:** the flush at the end of recording 1 did not leave the ISP in a state where the next enqueue sends the next-state buffers. In `FUN_140004d20` terms, either the channel's pending flag was 0, or the CPP stream record byte `+0x20` was 0 (silent early return), at the enqueue of recording 2 `[H]`. Recording 2 also allocated new CPP streams (7–12), so the ISP/CPP session is rebuilt between recordings; which of the two conditions failed is not RE'd.
- **Consequence:** no recording order gets past the check. The fix has to be one of the §1.4 permanent candidates. Candidate 1 (CPP reports "no temporal support", so AVS bypasses temporal BF) is W10M behaviour and does not depend on the flag timing. Before any patch: RE `FUN_14001b7a0` byte 1, check that AVS really bypasses on byte 0 = 0 (`FUN_1400a4998`), and RE the AVS property `0x85000030/31/32` (candidate 3, maybe no binary patch at all).

## 7. Fix options RE (2026-12-02) → `CPP_TNR_FIX_OPTIONS.md`

- The CPP is version 0x50000000 `[HW]`; its capability reply byte 0 is read by **both** AVS TemporalDenoise and AVS CPP wavelet denoise, and byte 1 by nothing `[V]`. So candidate 1 (ISP byte 0 = 0) also turns off CPP wavelet denoise.
- Candidate 3 is the **CPP-bypass override** (`0x85000030/31/32` = CPPByPassOverridePreview/Capture/Snapshot), set from the registry value **`EnableCppByPass`** (REG_DWORD 1 under `HKLM\Software\Qualcomm\Camera`), read at every camera open. It bypasses the whole CPP: no binary patch `[V]`.
- A TNR-only fix (W10M parity) is a one-instruction **AVS** patch (`0x1400a4988`). Recommended order: test `EnableCppByPass` first, then the AVS patch.
- **`EnableCppByPass` tested 2026-12-02 `[HW]`:** no CPP errors; both recordings contain data, and the saved MP4 shows a real (out-of-focus) camera image. See `CPP_TNR_FIX_OPTIONS.md` §8.
