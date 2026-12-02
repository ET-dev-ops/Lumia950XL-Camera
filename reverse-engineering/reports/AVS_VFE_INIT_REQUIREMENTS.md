# qccamavs8994 (ARM64): why OnInitialize fails after the cmd 0x1C mode-list reads

Target: `reverse-engineering/analysis/ghidra-input/qccamavs8994.arm64.sys` (sha256 f5b1542d…9231439).
Secondary target, needed to follow the failing call: `reverse-engineering/analysis/ghidra-input/qccamisp8994.arm64.sys`.
This is static analysis only. Both binaries were imported as **copies** into throw-away headless Ghidra 12.1.4
projects in the session scratchpad. Nothing in the workspace was modified except this report.

Labels: **[V]** = seen in decompiled or disassembled code (address given). **[H]** = inference.
**[HW]** = the hardware log described in the task (sensor commands seen by our replacement driver, IRQL 0).

---

## 0. Summary

1. **The failing check is in `FUN_140093598`, after the three 0x1C reads, and it is not a check on sensor
   data.** After the loop that reads the mode lists, the function issues command **1000 (0x3E8,
   `cmd_session_create`)** to the **ISP session manager**: the `qccamisp8994` device, ID `0x01091E7C`,
   interface `{3E9C0FDB-CEF9-4C4A-8E85-36E4A82EB80F}`. Only two things can make it fail at that point:
   - **(A)** the ISP session-manager handle `VFE+0x1EC0` is NULL, so the function returns **0x0D**; or
   - **(B)** the ISP driver rejects or fails `cmd_session_create` (0x0E, 0x2F, or an ISPIF/VFE hardware
     error code).

   [V] This cannot be the VFE path continuing: on success, VFE Initialize unconditionally issues sensor
   **cmd 0x21** next, and the hardware log has no 0x21.
2. **None of our replies violates a check that is reached.** At the failing step the only sensor-derived values
   are `pixIfCnt = max #streams with type 1` and `rdiIfCnt = max #streams with type 2`. Our replies give
   {1, 0}, which passes both AVStream's check and the ISP's checks [V]. No different sensor reply can avoid (A)
   or (B). The ISP performs ISPIF POWER_ON/RESET and opens a VFE session whatever the counts are, as long as
   they are valid.
3. **Next step: diagnose the ISP side**, not the sensor reply. Is `ACPI\QCOM2432` started with
   `qccamisp8994.sys`, and is interface `{3E9C0FDB-…}` registered and enabled? If it is, the ISP's own
   session-manager/ISPIF/VFE-open failure is the cause (section 3).
4. For later, once the ISP step passes: the next sensor commands are 0x21, 0x0C (InitializeData), then 0x14 and
   the Chromatix commands 0x09/0x06, 0x08 and 0x4D in SelectTuningData, all with exact-size requirements.
   Section 5 lists the requirements. **The 0x14 format we return (2) is fine. Formats 6..9 (YUV) would skip all
   Chromatix loading** [V].

---

## 1. Control flow from VFE Initialize to the failure

| Step | Code | What happens |
|---|---|---|
| 1 | `FUN_14001e2d8` (core vt 0x140173820 slot +0x10) | Calls OnInitialize (slot +8) with `(sensorId, bOffline=0, vfeId=0)`. **vfeId is the constant 0, not sensor-derived** [V] |
| 2 | OnInitialize `FUN_14001dc10` | … creates VFE (`FUN_140091700`, 0x1FB0 bytes), then `VFE->vt[+0x118](VFE, 0, bOffline, vfeId)` [V] |
| 3 | VFE vt 0x14017D570 slot +0x118 = **`FUN_14008cd68`** (VFE::CService::Initialize) | (a) `(*(VFE+0x48))->vt[0]()`: initializes the 17-module container built by `FUN_140093f28` (17 `FUN_1400b0bb0` sub-objects). [H, strong] This is where the 17 × {0x14, 0x15, 0x16, 0x17, 0x10} chains come from. (b) `VFE+0x1FA8 = bOffline`, `VFE+0x1FA4 = vfeId`. (c) `(*(VFE+0x1F18))->vt[0]()`: current state step. (d) If `bOffline == 0`: settings +0x628, then **sensor cmd 0x21**, then ISP cmd 0xB0, then ISP cmd 0xBA [V] |
| 4 | Initial state: `VFE+0x1F18 = VFE+0x1EC8` (set in `FUN_140091700`, `param_1[0x3e3] = param_1+0x3d9`) [V]. vtable 0x14017CF00 slot 0 = **0x1400AD950**, which is the real entry of `FUN_1400ad958` (Ghidra split it at +8) [V] | |
| 5 | `FUN_1400ad958` (state "load session manager") | `CameraDeviceOpen(0x01091E7C, &VFE+0x1EC0, devMgr)` (`FUN_1400dee68`). On failure it logs "!!! Error loading Session manager..." **and still continues** [V]. Then `FUN_140093598(VFE)`. If that fails, it closes the ISP handle (`FUN_1400df110`) and returns the error. On success, state = VFE+0x1EE8 ("VFE current state: 2") [V] |
| 6 | **`FUN_140093598`** | The three 0x1C reads, then ISP cmd 1000 (section 2) |
| 7 | Back in `FUN_14008cd68` | On error: state = VFE+0x1F08 ("VFE current state: 4"), return the error [V] |
| 8 | OnInitialize | Logs "VFE::CService::Initialize() failed with result=%d", forces uninit (`FUN_140024e70(…,6)`, vt+0x18), which leads to **sensor cmd 1 (close)** [V/HW] |
| 9 | `CCaptureFilter::AcquireFilterResources` `FUN_1401d6348` | Status = `result | 0xE8010000`, logged via `vDbgPrintEx(0x51, …)` as "Camera core OnInitialize() failed: status = %#x" [V]. So the status is **0xE801000D** for case A, and 0xE801000E / 0xE801002F / other for case B [V for the OR; H that the caller or app sees it] |

**Why the failure must be inside `FUN_140093598`, after the 0x1C loop** [V + HW]:
- After `FUN_1400ad958` returns 0, `FUN_14008cd68` calls settings +0x628. That is the thunk at 0x14004a378:
  `sensor = *(settings+0x144b0)`, then sensor vt+0xF0 = `FUN_14003b0d8`, which issues **cmd 0x21** (out 8) whenever
  the sensor state is 3 or 4. The sensor is open (state 3), so 0x21 would be logged. It is not.
- All three 0x1C calls (inputs 1, 4, 2 = wrapper modes 0, 1, 2) were issued. The loop in `FUN_140093598` stops
  calling after the first failure (`if ((int)uVar3 == 0)`), so the first two wrapper calls returned 0. The third
  wrapper call `FUN_14003afc0` returns 1 only if `retLen > 0x1DA8` [V].

---

## 2. Every error return in `FUN_140093598` after the 0x1C reads [V]

Input buffer to ISP cmd 1000 (`local_68`, 0x10 bytes):
`{ u32 pixIfCnt, u32 rdiIfCnt, u32 flag (always 0), u32 vfeId = VFE+0x1FA4 (= 0) }`

| # | Condition | Return | Sensor-derived? | Our replies |
|---|---|---|---|---|
| E1 | A 0x1C wrapper fails: status ≠ 0, or `retLen > 0x1DA8` (`FUN_14003afc0`) | status, or 1 | yes | OK if our retLen ≤ 0x1DA8 [HW] |
| E2 | **`VFE+0x1EC0 == 0`**: the ISP session manager was not opened in `FUN_1400ad958` | **0x0D** | no | **candidate A** |
| E3 | **ISP cmd 1000 (`FUN_1400df088(VFE+0x1EC0, 1000, &in, 0x10, 0,0,0)`) ≠ 0** | ISP code | only `pixIfCnt`/`rdiIfCnt` | **candidate B** |
| E4 | `rdiIfCnt ≥ 4` (checked after cmd 1000) | 0x0E | yes | rdi = 0, passes |
| E5 | For each RDI stream: ISP cmd 0x3EC (`path_add`, in `{1, 0x7FFFFFFF, 0x1D}`, out 4) fails | ISP code | yes (count) | not executed (rdi = 0) |

How the counts are computed [V, loop at 0x1400935F0…]:
- For each mode i < `NumModes` (`*(VFE+0x50)`, stride 0x43C), and each stream j < `NumStreams`:
  - read `Stream.type` at mode + 4 + j·0x40 + 0x3C;
  - count type == 1 (pixel) and type == 2 (RDI).
- Take the maximum of each count over all modes and over the three 0x1C calls.
- With our reply (one stream per mode, type 1): **pix = 1, rdi = 0**.

---

## 3. ISP side of cmd 1000 (`qccamisp8994.arm64.sys`) [V]

Dispatch path: the AVS handle from GETFNTABLE is created by `FUN_14000a5e8`, which takes one of **10** handle slots
and sets `handle[0] = 0x14000a770`, the real entry of `FUN_14000a784` ("cam_session_mgr_device_control").
`uidControl == 1000` with `nInLen == 0x10` goes to **`FUN_14000ad60`** (session_create). Other session commands:
- 0x3E9: destroy?
- 0x3EA: `intf_add`
- 0x3EB: `intf_delete`
- 0x3EC: `path_add` (in 0xC, out 4)
- 0x3ED: `path_delete`
- 0x3EE: `get_intf_info`
- other values: `FUN_14000c0c0` (this includes 0xB0 and 0xBA)

`FUN_14000ad60` failure conditions, in order. Return values are taken from the disassembly (w20 → w0 at 0x14000b20c):

| # | Condition | Return | Log string |
|---|---|---|---|
| S1 | `pix == 0 && rdi == 0`, or `numVfe (ctx+0xA18) < pix` | 0x0E | "wrong pSessionCreateCmd params" |
| S2 | All 4 session slots in use | 0x2F | "no more sessions available for creation" |
| S3 | `vfeId (0) ≥ numVfe` | falls through to 0x2F | "some resources aren't available…" |
| S4 | VFE0 pixel interface busy (`vfeCtx+0x25C != 0`) and pix = 1. **pixIfAvailable is 0 or 1, so pix must be ≤ 1** | 0x2F | "Not enough pixel interfaces" |
| S5 | Free RDI interfaces on VFE0 (3 total) < rdi | 0x2F | "Not enough rdi interfaces" |
| S6 | ISPIF resources unavailable (`FUN_14000c938` sets the flag) | 0x2F | "some resources aren't available for session creation" |
| S7 | `FUN_14000ca70`: when no ISPIF user exists yet, sends ISPIF **POWER_ON (500)** and **RESET (0x1F6)**, then registers a callback | that error code | "failed perform ISPIF_CMD_ID_POWER_ON/RESET" |
| S8 | `FUN_1400769e0` opens the VFE manager session: handle pool, then `FUN_140077170` (open VFE0 device, `VFE_CMD_ID_GET_CONTEXT_INFO`, `vfe_mgr_vfe_init`) | that error code | "Failed to open vfe device for vfe0" / "vfe_mgr_vfe_init … failure" |

**Retry side effect** [V `FUN_14000ad60` failure path after S8]: if S8 fails, only the session slot byte is cleared.
The VFE0 pixel-interface flag (+0x25C, set by `FUN_14000c7d0`) and the ISPIF allocation are **not** released. So if
attempt 1 fails at S8, attempts 2 and 3 would then fail at S4 (0x2F) [H, follows from the code].

**Sensor-value constraints imposed here** [V]:
- `1 ≤ pix + rdi`
- `pix ≤ 1`: **at most one type-1 stream in any mode**
- `rdi ≤ 3`
- vfeId is the constant 0

Our {1, 0} satisfies all of them.

---

## 4. Ranked diagnosis

| Rank | Cause | Evidence | What fixes it |
|---|---|---|---|
| 1 | **E2: ISP session manager not available** (`qccamisp8994` not loaded on `ACPI\QCOM2432`, or interface `{3E9C0FDB-CEF9-4C4A-8E85-36E4A82EB80F}` not registered or enabled). `FUN_1400dee68` then returns 3, the log says "Error loading Session manager", the 0x1C reads still happen, and the function returns 0x0D | [V] code path matches the log exactly. [H] ISP runtime status on the device has never been recorded in the workspace (inventory says "Runtime/install support unknown") | Install and start the ISP driver and confirm the interface. **No sensor change helps** |
| 2 | **E3 at S7/S8: ISP present, but ISPIF power-on/reset or VFE0 open fails** (clocks, power, PEP/CAMP/MMU dependencies, firmware state) | [V] these are the only hardware-touching steps before cmd 1000 returns. [H] about which one fails | ISP/platform bring-up. Not sensor-controllable |
| 3 | E3 at S1/S3: `numVfe == 0` (the ISP initialized without discovering its VFEs) | [V] check exists; [H] likelihood | Same as rank 2 |
| 4 | E3 at S4/S2 because of leaked state from an earlier attempt, or from another camera instance in the same boot | [V] the leak path exists; [H] that it triggers | Reboot between tests; fix rank 2 first |
| 5 | E1: our `retLen` for 0x1C exceeds 0x1DA8 | [V] check; [HW] says OK | Return `retLen ≤ 0x1DA8` (0x1DA8 is fine) |
| — | E4/E5: RDI count | not triggered (rdi = 0) | Keep ≤ 3 type-2 streams; prefer 0 for now |

**Corrective sensor reply values for this failure: none required.** Keep:
- 0x1C: `NumModes ≤ 7`; per mode exactly **one** stream with `type (+0x3C) = 1`; no type-2 streams; `retLen ≤ 0x1DA8`.
- `pix` must stay ≤ 1. A mode with two type-1 streams would itself cause S4.

**Cheap ways to tell rank 1 from rank 2.** All read-only; none changes signing or boot configuration.
- On the device:
  - `pnputil /enum-devices /deviceid "ACPI\QCOM2432" /drivers` to see the status;
  - `pnputil /enum-interfaces /class {3E9C0FDB-CEF9-4C4A-8E85-36E4A82EB80F}` to see whether the interface is enabled.
- From our sensor driver, which runs at IRQL 0 for these calls [HW]: when the third 0x1C arrives, call
  `IoGetDeviceInterfaces({3E9C0FDB-…}, NULL, 0, &list)` and log whether the list is empty. An empty list means
  rank 1 [H].
- The AVS error string goes through `vDbgPrintEx(ComponentId 0x51, level 0, …)` when its global enable byte
  (`DAT_1401bcbfc`) is set [V]. How to set that flag is not recovered [U]. The status value is
  0xE801000D (rank 1) vs 0xE801002F/0xE801000E/other (rank 2–4).

---

## 5. What comes next once cmd 1000 succeeds

These are requirements for the following steps, not causes of the current failure.

### 5a. Rest of VFE Initialize (`FUN_14008cd68`) [V]

| Order | Call | Requirement |
|---|---|---|
| 1 | **Sensor cmd 0x21** (`FUN_14003b0d8`, out 8, no input) | Status 0 with `retLen == 8` (an 8-byte callback value), **or 0x14**, which is tolerated ("Software exposure bracketing not supported"). **Status 0 with `retLen ≠ 8` returns 1, which is fatal.** Recommended: reply **0x14** [V] |
| 2 | ISP cmd 0xB0, in = the 8-byte value from 0x21 (0 when 0x14) | ISP-side |
| 3 | ISP cmd 0xBA, out 4, stored at VFE+0x1F30 | **A failure here is fatal** (the default 0x60000000 is stored, but the error is returned) [V] |

### 5b. RegisterObserver

VFE vt+0x40 = `FUN_14008fc68` stores the pointer and returns 0 [V].

### 5c. InitializeData: settings vt+0xC90 = `FUN_1400453d8` [V]

- `CFlashData::Init`: skipped if there is no flash service.
- Then **sensor vt+0x80 → cmd 0x0C** (`FUN_14003bb28`, out 0x3C, fails if `retLen > 0x3C`).
- Byte **+0x35** of the 0x0C output is copied to settings+0x18264.
- **This is the only sensor command in InitializeData.**

### 5d. SelectTuningData `FUN_14002c3a0(engine, 0)`, then `(engine, 1)` [V]

Sensor commands, in order:

1. Settings +0x758 = `FUN_14004b568` → `FUN_140050de0`, which issues **sensor cmd 0x14** (vt+0xB8). It returns TRUE
   when `format (out+0) ∈ 6..9` (YUV). **If TRUE, SelectTuningData returns 0 immediately and no Chromatix is
   loaded.** Our format 2 (Bayer) gives FALSE, so tuning continues.
2. Settings +0x770 = IsRawDumpInterfaceEnabled && !IsPixelInterfaceEnabled: VFE output-channel flags from
   settings +0xA90. If TRUE, tuning is skipped. No sensor command was seen here [H: +0xA90 not fully traced].
3. Engine vt+0x20 GetBestShotMode, then settings +0x7F8 GetTuningData (a stored pointer). **If the pointer is
   NULL, SelectTuningData logs and returns 0**, which means no Chromatix is requested [V `if (iVar1 != 0 ||
   local_38 == 0) return iVar1`].
4. **Sensor vt+0x48 → cmd 0x09** (`FUN_14003b940`):
   - input 0x10 = `{u32 a, u32 b, u16 0x0304, u16 1, u8 0}`;
   - output **exactly 0xE854** (status 0 with any other retLen gives 1, which is fatal);
   - status 0x14 falls back to **cmd 0x06** (`FUN_14003b8a0`, input 0x0C), which also needs exactly 0xE854;
   - a failure is fatal ("GetChromatixData() failed").
5. If **not** HasInternalAF **and not** FixedFocus: **sensor vt+0x60 → cmd 0x07**, exactly 0xBC8, fatal on error.
   Both flags come from the cmd 0x0C caps (CSensorData copy at settings+0x144B8):
   - HasInternalAF = `caps.u32[+0x10] == 2` (settings +0x6B0 = `FUN_14004ab88`);
   - FixedFocus = `caps.u32[+0x10] ∉ {2, 4}` (settings +0x688 = `FUN_14004a948`).

   **Our all-zero caps mean FixedFocus = TRUE, so cmd 0x07 is skipped** [V].
6. **Sensor vt+0x68 → cmd 0x08**: input 0x10 with header 0x0304/0x0304, output exactly 0xAC6C. Fatal on error.
7. AF/BestShot handling, then **sensor vt+0x70 → cmd 0x4D**: input 0x10, output exactly 0x884C. Fatal on error
   ("GetChromatixCPPData").
8. The second call passes "mode" 2 instead of 0/1 as the 2nd input dword (`uVar7 = 2` for `param_2 == 1`).

Then `SetCurrentTuningDataSet` (settings vt+0x808 = `FUN_14004bd30`) only stores a value; it issues no sensor command.

**Answer to question (4):**
- InitializeData issues **cmd 0x0C** (≤ 0x3C bytes).
- SelectTuningData issues **cmd 0x14** (format; 6..9 disables tuning) before Chromatix. Every Chromatix table
  needs an **exact** returned length: 0xE854 for 0x09/0x06, 0xBC8 for 0x07, 0xAC6C for 0x08, 0x884C for 0x4D.
  A zero-filled table of the right size passes the AVS checks [V]. Whether the 3A/ISP code then accepts zero
  tuning is unknown [U].

---

## 5e. Update 2026-11-30: rank 1 ruled out on the phone; built-in logging found

**Phone evidence** [HW]: `pnputil /enum-interfaces` reports both ISP interfaces `Enabled` on `ACPI\QCOM2432\16`:
- `{3E9C0FDB-…}\Exclusive`
- `{10421065-…}\NonExclusive`

`devcon` reports the ISP "Driver is running". Rank 1 in its "interface missing" form is ruled out.

**How AVS opens the ISP** [V]:
- `CameraDeviceOpen` (AVS FUN_1400dee68) calls `IoGetDeviceInterfaces({3E9C0FDB}, NULL, 0)`.
- It opens the **first** symbolic link with `IoGetDeviceObjectPointer(…, 0xC0000000)`.
- It then sends internal IOCTL 0x2326AB (GETFNTABLE, 8-byte output).
- If that open or IOCTL fails, it returns 3 or 0xD. The VFE path then still runs the 0x1C reads, and `FUN_140093598` returns **0x0D** (E2).

E2 is still possible through the ISP rejecting the open [V, qccamisp8994]:
- ISPEvtDeviceFileCreate (FUN_140074eb8):
  - Fails if the opener is user mode.
  - For any reference string other than "\NonExclusive", it creates 5 buffer queues and a spinlock.
  - Then it calls `cam_session_mgr_device_open` (FUN_14000a5e8). That fails with 0x1D if the global session-manager context `DAT_140067ec8` is NULL ("pSessionMgrContext is NULL"), or 0x2F if all 10 handle slots are taken.
  - Any failure completes the create with `STATUS_UNSUCCESSFUL`.
- ISP GETFNTABLE (FUN_1400070c0, IOCTL 0x2326AB) fills `{handle, 1, fileCtx, FUN_140005ff0}`.
- The same handler also implements:
  - 0x232003: stores the input pointer at fileCtx+0x5F018;
  - 0x232007: `IOCTL_KMD_ISP_ACTIVATE_CLOCKS`, clocks 0/2/3;
  - 0x23200B: `IOCTL_KMD_ISP_DEACTIVATE_CLOCKS`.
- AVS sends 0x232007 itself from `VcmManager::ActivateIspClocks` (FUN_1401f5d98, via `IoBuildDeviceIoControlRequest`). Clock activation is AVS-owned, not a sensor-driver duty.

**Built-in diagnostics** [V, same framework in both drivers]:
- **Message buffer:** every core message is formatted into an in-memory ring (AVS 0x1401C6450, ISP 0x1400645A0) whatever the settings.
- **ETW output:** messages are also written with `EtwWrite(handle, desc, NULL, 1, {ansi text})` when all of these hold:
  - `HKLM\SYSTEM\CurrentControlSet\Services\qccamavs\Tracing\TraceEnable` is nonzero. It is read at driver load and also registers the ETW provider.
  - The message type's bit is set in `IHVSTREAMING | 1`:
    - The mask is the `ControlSet001\Control\Session Manager\Debug Print Filter\IHVSTREAMING` value.
    - The type→bit table is {8, 9, 10, 11, 0, 0, 0, 12, 13}.
    - "Session manager loaded/!!! Error loading" are type 1, so they need bit 9.
  - A trace session has enabled the provider.
- **Provider GUIDs:** AVS `{E0141511-4523-463E-9709-B1A6FADBCBFB}` (rdata 0x14016F068); ISP `{62774A98-5C63-43E1-8B13-3C5E8958E414}` (rdata 0x140043340).
- **DbgPrint:** types 4–6 are also printed with `DbgPrintEx(0x51 = IHVSTREAMING, …)`.

Scripts:
- Phone: `drivers/camera/tests/Enable-CamTrace.cmd`, `Collect-CamTrace.cmd`, `Disable-CamTrace.cmd`.
- PC decoder: `drivers/camera/tools/decode_camtrace.py`. The ETL record layout it assumes (GUID at +0x18, 0x50-byte header) is [H]; it falls back to a plain string dump.

## 6. Unknowns

- Whether `qccamisp8994` is loaded and its `{3E9C0FDB-…}` interface is enabled on the test device. This is the
  deciding fact between ranks 1 and 2.
- Which ISP step (S1–S8) fails if the ISP is present. Needs ISP debug output or a kernel debugger.
- Where the second "0x0C" in the hardware log comes from. One is `CSensorData::Init` (settings +0xCA8 →
  `FUN_1400458a8`) [V]; the other was not traced [U].
- Whether the ISP frees the 10-slot session-manager handle pool when AVS drops its file object (`FUN_1400df110`
  only dereferences). Repeated attempts within one boot could exhaust it [H, low].
- How to enable AVS (`DAT_1401bcbfc`) or ISP (`DAT_140060d70`) debug logging.
- Settings +0xA90 (output-channel enable flags used by SelectTuningData) was not traced to its data source.
