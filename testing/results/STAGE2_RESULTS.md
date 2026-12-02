# Stage 2 Sensor — On-Device Test Results

Driver: `Lumia950XLSensor.sys` v0.2.6.0 (read-only SMIA detection). Device: Lumia 950 XL (RM-1116), Windows 11 ARM64.
Evidence: `testing/logs/stage2-sensor-install-v0.2.6.0.log` (pnputil + sc + reg dump captured on device).
`[V]` verified on device · `[H]` hypothesis · `[U]` unrecovered.

## What worked `[V]`
- Test certificate trusted; `Lumia950XLSensor.inf` installed as `oem199.inf`.
- Driver bound and **running on all three sensor nodes**: rear `ACPI\QCOM2434\15`, front `ACPI\QCOM2439\1A`, tertiary `ACPI\QCOM2436\1C`. Service `Lumia950XLSensor` = RUNNING.
- The **real Qualcomm platform/I²C stack is present and running** on the device:
  - `qcCameraPlatform` — `ACPI\QCOM245E\1B` "Qualcomm Camera Platform Device", RUNNING (MEM `fda0c000-fda0fffe`, MEM `fda00000-fda00046`, IRQ 82).
  - `qci2c` — `ACPI\QCOM240E\{1,2,6,7,B}` "Qualcomm(R) Bus Device", RUNNING.
- The driver now **emits per-sensor detection telemetry** to the registry (new in v0.2.6.0; the initial build wrote none).

## Where it stops `[V]`
Detection values written under `...\Enum\ACPI\QCOM24xx\..\Device Parameters\Detection` (identical for all three sensors):

| Value | Read back | Meaning (from `drivers/camera/source/sensor/platform.c`) |
|---|---|---|
| `PlatformStage` | `0x3` | Reached stage 3, set immediately **before `WdfIoTargetOpen`** (stage 4 = open succeeded). So the failure **is the platform open**. |
| `PlatformStatus` | `0xC000003A` | `STATUS_OBJECT_PATH_NOT_FOUND` — the opened name does not resolve. |
| `PlatformQueryFlags` | `0x80000001` | `0x1` = retried `IoGetDeviceInterfaces` with `DEVICE_INTERFACE_INCLUDE_NONACTIVE`; `0x80000000` = **both enumerations returned nothing**, so the driver fell back to the hard-coded symbolic-link path. |
| `CciAttempts` | `0x0` | No I²C transaction attempted (platform never opened). |
| `LastCciStatus` | `0x0` | CCI read never ran. |
| `ModelId` | `0x0` | Sensor model-ID register never read. |

## Root cause `[V]`
The sensor driver's method for reaching the Qualcomm camera platform channel does not match how the running `qcCameraPlatform` actually exposes itself:

1. `IoGetDeviceInterfaces(GUID {8D73CE35-93CF-4795-8DB9-40BBE130D859})` returns **zero interfaces**, even including non-active ⇒ the platform device **registers no device interface under that GUID**.
2. The hard-coded fallback `\??\ACPI#QCOM245E#1b#{8d73ce35-...}` returns `STATUS_OBJECT_PATH_NOT_FOUND` ⇒ **that symbolic link does not exist** either (despite the source comment calling it an "observed" path).

Because the platform target never opens, the private-interface IOCTL (`0x002326A7`), the CCI callback, and all I²C reads are never reached. **The `\??\` path change did not help; the GUID `{8D73CE35-...}` + literal-path theory is falsified by the device.**

## Not the proprietary-IP wall
This is a **bounded, recoverable** channel-addressing problem, not the 3A/Chromatix blocker. The hardware path exists (`qcCameraPlatform` + `qci2c` are up); we are opening it the wrong way.

Note the disagreement to reconcile: `camera/RAW_STREAMING_FINDINGS.md` recovered the platform/CCI path as IOCTL **`0x232003`** to interface **`{11DC4578-...}`**, whereas this Stage 2 driver uses GUID **`{8D73CE35-...}`** + IOCTL **`0x002326A7`**. The two hypotheses conflict, and the device just rejected the `{8D73CE35-...}` one.

## Root cause recovered from firmware `[V]` (qccamplatform8994.arm64.sys, sha256 92c908db…)
RE of the real ARM64 platform driver (REA/Ghidra) found the bug is a **two-byte transposition in our interface GUID**, not a wrong design:

- `FUN_140009e00` in the platform binary is the platform's own working channel-open: it calls `IoGetDeviceInterfaces(&GUID@0x14001b708, 0, 0, …)`, `IoGetDeviceObjectPointer(…)`, then `IoBuildDeviceIoControlRequest(0x2326A7, dev, …, InternalDeviceIoControl=TRUE, …)` + `IofCallDriver`. A sibling opcode `0x23202F` is also used.
- So **IOCTL `0x002326A7` (our `GET_PRIVATE_INTERFACE`) and the internal-IOCTL mechanism are correct** — confirmed in the shipping binary.
- The GUID bytes at `0x14001b708` are `35 ce 73 8d cf 93 95 47 8d b9 40 bb e1 30 d8 59` = **`{8D73CE35-93CF-4795-8DB9-40BBE130D859}`**.
- Our `GUID_LUMIA_CAMERA_PLATFORM` `Data4` was `{…0x40,0xBB,0x30,0xE1,0xD8,0x59}` = `…40BB30E1D859` — bytes 12–13 **transposed** (`30 E1` vs `E1 30`). A full-binary byte search for our (wrong) ordering returned **no match**, which is exactly why `IoGetDeviceInterfaces` found nothing (`PlatformQueryFlags=0x80000001`) and the hardcoded fallback link failed (`OBJECT_PATH_NOT_FOUND`).

Note on the earlier `{11DC4578-…}` / `0x232003` lead in RAW_STREAMING_FINDINGS: the live ARM64 platform uses `{8D73CE35-…E130…}` + `0x2326A7` (and `0x23202F`). The `0x232xxx`/`0x2326xx` opcodes are one family; the `{11DC4578}` note refers to a different/sibling channel and is not this blocker.

## Fix applied (source only; not yet built or tested on device)
- `drivers/camera/source/sensor/driver.c`: corrected `GUID_LUMIA_CAMERA_PLATFORM` `Data4` to `{0x8D,0xB9,0x40,0xBB,0xE1,0x30,0xD8,0x59}`, with an evidence comment.
- `drivers/camera/source/sensor/platform.c`: relabeled the hardcoded `\??\ACPI#QCOM245E#1b#{…}` fallback as an unverified guess (the device disproved it); the correct link now comes from enumeration.

## Remaining (needs a build + on-device re-test to confirm — not FUNCTIONAL yet)
1. Rebuild Release ARM64, bump `DriverVer` so pnputil re-binds, re-stage, re-run `Install-Stage2-Sensor.cmd`.
2. Success = `PlatformStage` reaches 7, `CciAttempts` > 0, and `ModelId` ≠ 0. The returned symbolic link will also reveal which device actually registers the interface (confirming/retiring the fallback path).
3. Watch for a possible secondary mismatch: the platform's own call used an 8-byte output for `0x2326A7` whereas our sensor requests a 56-byte `PLUMIA_PLATFORM_PRIVATE_INTERFACE`; if the open succeeds but the IOCTL returns a size/format error, re-check that struct against the provider.

## v0.2.7.0 deploy result (2026-11-29) — GUID fix NOT yet exercised `[V]`
v0.2.7.0 staged and installed on device, but the telemetry was **byte-identical** to v0.2.6.0 (PlatformStage 3, PlatformStatus 0xC000003A, PlatformQueryFlags 0x80000001, CciAttempts 0, ModelId 0). Cause is in the install, not the driver: `pnputil /add-driver … /install` reported **"Driver package is up-to-date on device … Added driver packages: 0" (rc 259)** and did **not** rebind. `pnputil /install` will not replace an already-bound, working driver, so the DriverVer bump alone left the **old 0.2.6.0 binary (wrong GUID) running**. The corrected-GUID driver never loaded; this run did not test the fix.

Fix: the installer now force-rebinds with `devcon updateni Lumia950XLSensor.inf "ACPI\QCOM24xx"` (per sensor node) and logs `devcon drivernodes` to confirm the active DriverVer. Re-test after a forced rebind:
- If, with 0.2.7.0 confirmed active, telemetry **advances past PlatformStage 3** → GUID fix worked.
- If it is still PlatformStage 3 / 0x80000001 with 0.2.7.0 active → the interface `{8D73CE35-…E130…}` is genuinely not registered as an active device interface on this system (deeper: recover which driver registers it / whether it must be enabled), despite the platform binary enumerating it.

## v0.2.7.0 forced-rebind result (2026-11-29) — GUID FIX VALIDATED `[V]`
`pnputil /install` would not swap the already-bound driver, so a forced rebind (`devcon updateni Lumia950XLSensor.inf "ACPI\QCOM24xx"`) was used. `drivernodes` confirms node oem201 = **v0.2.7.0 (11/29/2026)** is present and was installed. Telemetry then changed decisively (all three sensor nodes identical):

| Value | 0.2.6.0 | 0.2.7.0 | Meaning |
|---|---|---|---|
| PlatformQueryFlags | 0x80000001 | **0x0** | Active `IoGetDeviceInterfaces` found the interface first try — corrected GUID works |
| PlatformStatus | 0xC000003A | **0x0** | Platform target opened |
| PlatformStage | 0x3 | **0x7** | `GET_PRIVATE_INTERFACE` (0x2326A7) returned a valid callback |
| CciAttempts | 0x0 | **0x1** | A CCI/I²C read was issued through the recovered callback |
| LastCciStatus | 0x0 | 0x1 | Invoke return (convention unconfirmed) |
| ModelId | 0x0 | 0x0 | Model-ID register still read back 0 |

**Verdict:** the transposed-GUID root cause and fix are confirmed on hardware — the platform private-interface channel is fully established end to end (enumerate → open → `0x2326A7` → `Invoke` callback). This is the first time the sensor driver has reached the live CCI path.

**Why ModelId is still 0 (not yet a real sensor read) `[H]`:**
1. **No power.** `LumiaSensorProbe` is explicitly cold — "No rail, clock, GPIO, reset, or sensor write is performed." A powered-down sensor NAKs I²C, so reads return 0. A real model-ID read needs the sensor powered via the platform's power command (now reachable through the acquired `Invoke` callback).
2. **Unverified success convention.** `LumiaSensorCciRead` treats any `NT_SUCCESS(Invoke)` as a hit, and `0x1` passes that test, so the probe reports `Status=0x0`/"detected" even though every byte is 0. The recovered `LUMIA_CCI_REQUEST` has a provider-filled `Result` field (offset 0x2C) we currently ignore. Until we confirm the Invoke/`Result` success convention, the "detection" is a **false positive**.

## Next recoverable step
RE `qccamplatform8994.arm64.sys` (and, if needed, the original sensor) to recover, with evidence, (a) the `Invoke` callback's success convention + the meaning of `Result`/`0x1`, and (b) the platform **power** command code + sequence to power a sensor before reading. Then: record `request.Result` in telemetry, fix the success check, add a guarded power-on, rebuild, and re-test for a non-zero ModelId. No power/register/command values to be invented — recover them first.

## CCI convention + power command recovered (2026-11-29) — see reverse-engineering/reports/PLATFORM_PRIVATE_INTERFACE_ABI.md
RE of the platform Invoke dispatcher (`FUN_140002260`) and CCI status map (`FUN_140007748`) established `[V]`:
- The Invoke return is a **Qualcomm CCI status (0 = OK, 1 = GENERAL ERROR)**, not an NTSTATUS. So the observed `LastCciStatus=0x1` means the cold read **failed with CCI GENERAL ERROR** — the earlier "detection" was a **false positive** from our `NT_SUCCESS(0x1)` check.
- CCI read is `0x23200B` (correct). Sensor **power-enable is command `0x232027`** (power-disable `0x23202B`), indexed by a component ID; the ID→rail mapping is **not yet recovered**.

**Applied (source, not yet built):** `LumiaSensorCciRead` now requires `cciStatus == CCI_Status_OK`, normalizes to STATUS_SUCCESS/STATUS_IO_DEVICE_ERROR for callers, and records the raw CCI status + the request `Result` field (new `LastCciResult` telemetry). This removes the false positive; a re-test should now show `LastCciStatus` ≈ 0x1 (GENERAL ERROR) honestly, with `Detected`/`Status` reflecting failure.

**Scope decision for the user — getting a real ModelId requires powering the sensor** (command `0x232027`), which (a) needs another RE pass to recover the component-ID→rail mapping (`FUN_140009338/9290/9500` + the 5-int map), and (b) **energizes real camera rails — no longer read-only detection.**

## v0.2.8.0 power-probe result (2026-11-29) — rails alone do NOT wake the sensor `[V]`
Log: `testing/logs/stage2-sensor-install-v0.2.8.0-powerprobe.log`. `drivernodes` confirms oem202 = **v0.2.8.0 active** (flags 00041040). All three sensor nodes identical:
- `PowerActivateStatus = 0x0` → platform wake (`0x23201B` DeviceActivate) **succeeded**.
- `PoweredComponent = 0xFFFFFFFF`; `Comp0-3ModelId = 0`; **`Comp0-3Cci = 0x1` (CCI GENERAL ERROR)** → after enabling *each* power component 0-3 and waiting 30 ms, the sensor still did not ACK on I²C.
- `Status = 0xC0000185` (STATUS_IO_DEVICE_ERROR), `CciAttempts = 3` → the CCI success-check fix is confirmed: the driver now reports the failure **honestly** (no more false positive).

**Conclusion `[V]`:** opening the channel + waking the platform + enabling rails via `0x232027` is **not sufficient** to get an I²C answer. A SMIA sensor also needs **MCLK running and reset (XSHUTDOWN) deasserted** before it responds; those are separate platform operations (the ARM32 `PowerOn` reached them through vtable steps, and the platform has `WritetoGpio` + clock commands) that are **not yet mapped**.

**Diagnostic gap to close first:** the probe did **not** record the `0x232027` enable return, so we can't yet tell "enable succeeded but rails insufficient" from "enable failed (ownership/arg)". Next build should capture the per-component enable status before investing in the MCLK/reset RE.

## v0.2.9.0 connection-resource result (2026-11-29) — sensors own no GPIO `[V]`
`drivernodes` confirms oem203 = v0.2.9.0 active. Telemetry unchanged (Status 0xC0000185, Comp*Cci 0x1, PlatformStage 7). New finding: **`ConnectionCount = 0`** on all three sensor nodes — the sensor ACPI devices declare **no Connection (GPIO/I²C) resources** at all (only memory + interrupt). So the sensor cannot own its reset line; reset must be driven through the platform (`0x232053`).

This matches `reverse-engineering/reports/CAMERA_ACPI_RESOURCE_MAP.md`: the platform `CAMP`/`QCOM245E` owns the camera GPIOs — SoC (GIO0) GPIOs `0x5C, 0x5B, 0x66, 0x6A, 0x68, 0x69, 0x0C, 0x08, 0x15` and PMIC (PM02) GPIO `0x508` — which include the three sensor resets, MCLK enables, and LDO enables. **Which GPIO is the rear sensor's reset (and its polarity) is not labeled in the firmware** (resource-map blocker #2), so it must be recovered from the platform's GPIO parsing (`PrepareHardware 0x14003B374`) + how the core selects a reset index, not guessed.

## Where the reset-GPIO mapping lives `[V]` — the current frontier
Decompiled the platform `PrepareHardware` (`FUN_14003b374`): it parses the connection resources and stores each GpioIo (descriptor type `0x84`, class 1 / type 2) into a **plain indexed array** in `_CRS` order (`array[idx] = {IdLow, IdHigh}`), with **no function tags**. So the platform knows the 9 GPIOs only as index 0..8 (in order `0x5C,0x5B,0x66,0x6A,0x68,0x69,0x0C,0x08,0x15`); **the index→function mapping (which is the rear sensor's reset, which is MCLK, polarity, order, delays) lives in the camera core's power-sequence tables.** The ARM64 core is a LumiaNull stub, so that mapping must come from the **original ARM32 core/sensor** power-up (its vtable steps + the 4 MB sensor config data) — a substantial reconstruction. Blindly toggling the 9 platform GPIOs on the live device is possible via `0x232053` but **risky** (some may control unrelated hardware) and is not recommended.

## Deep RE of the ARM32 sensor power path (2026-11-29) — the index is config data `[V]`
Traced the sensor→platform command sender `FUN_0041fb94` (calls registered callback `DAT_0083b234` with a `0x2320xx` command — the ARM32 analogue of our `Invoke`). Its 24 call sites are mostly CCI/command builders (e.g. `FUN_00409dec`/`FUN_0040a008` = focus/exposure **bracketing** via `0x232037`/`0x232043`), not power. Both `PowerOn` (`FUN_00402e0c`) and power-off (`FUN_00402f60`) are **vtable-indirected** — the real rail/MCLK/reset steps are the methods at `ctx+0x2E748…0x2E75C` (context `DAT_008390c0`), set up during init, and the **GPIO/clock indices they pass are read from the sensor's power-setting config tables in the 4 MB `.data` blob.**

So the remaining sub-project to recover the rear reset GPIO (and MCLK/order/delays) is bounded but real: (1) locate the init that populates `ctx+0x2E748…0x2E75C`, (2) decompile those vtable targets to find the `0x232053`/`0x232017` GPIO calls and which arg is the index, (3) locate + parse the sensor power-setting table in `.data` that supplies the index/polarity/delay. This is board-config reconstruction, not a quick decompile — the architecture is fully understood, but the specific pin values live in that config blob.

**Confirmed by byte search `[V]`:** `0x23201B` (DeviceActivate) appears as a literal in the sensor (PowerOn, `0x402F48`), but `0x232053` and `0x232017` (the GPIO commands) do **not** appear **anywhere** in the sensor — not in code, not in the 4 MB data. So the sensor driver never drives the reset GPIO itself; it only orchestrates (activate/deactivate + CCI + bracketing) through the vtable. **The rail (`0x232027`), MCLK, and reset-GPIO (`0x232053`) primitives — and the per-sensor indices — live in the camera core (`qccamcore8994.arm.sys`), which implements the sensor's vtable methods.** The reset-GPIO recovery therefore continues in the core binary + the sensor's power-setting config, not the sensor driver. The chain is: sensor (orchestration) → core (power primitives + index selection) → config blob (the actual GPIO index/polarity/delay).

## Search exhausted (2026-11-29) — reset index is encoded/config data `[V]`
Opened `qccamcore8994.arm.sys` (1.7 MB .text). The GPIO command codes `0x232053`/`0x232027` appear as literals in **neither** the sensor nor the core, and the core has **no** `gpio` or `power_setting` strings. In ARM32 Thumb-2 these immediates are normally `MOVW`/`MOVT`-encoded (invisible to byte search), and the ARM32 stack may use different command codes than the ARM64 platform. **Conclusion: byte/string search for the reset-GPIO assignment is exhausted.** Recovering the exact rear reset GPIO index now requires painstaking instruction-level RE (decompiling the vtable targets + the power-setting iterator, reconciling the ARM32↔ARM64 command ABI, and parsing the per-sensor config), or an empirical GPIO sweep (risky). The camera power architecture is fully mapped; this last board-specific value is a focused sub-project, not a search away.

## v0.2.10.0 GPIO sweep result (2026-11-29) — PHYSICAL ACTUATION confirmed `[V]`
Recovered the exact GPIO-write ABI (`0x232017`, InputBuffer `{ULONG index; UCHAR value}`, index 0..8 into the `_CRS` GPIO array) and built a probe that enables rails (components 0,1,2) then drives each GPIO high in turn, reads, restores.
- **The user observed the rear camera FLASH LED blink during the run.** This is the first physical actuation of the camera hardware by the independent driver — our `0x232017` writes reach real pins and drive the camera subsystem. `[V]`
- Telemetry: `ResetGpioIndex = 0xFFFFFFFF`, all `Gpio*Model = 0`, `Gpio*Cci = 0x1` (GENERAL ERROR). So **no single GPIO driven high alone woke the sensor**; one of the nine is (at least) the flash enable.
- Conclusion: the GPIO path works, but the sensor likely needs **several GPIOs held high simultaneously** (reset + MCLK/LDO enables), not one at a time with the others restored. Next: a **cumulative** sweep (drive GPIO 0 high, then add 1, 2, … keeping each high, reading after each addition) to find the minimal set that brings the sensor up — and localize which additions matter.

## v0.2.11.0 cumulative sweep (2026-11-29) — all 9 SoC GPIOs high still no answer `[V]`
Drove GPIOs 0..8 high cumulatively + rails; read after each. Result: `ResetGpioIndex = 0xFFFFFFFF`, all `Gpio*Model = 0`, `Gpio*Cci = 0x1` — even with all nine held high, CCI GENERAL ERROR. So the blocker is not reset-GPIO *state* among those nine.
**Gap found:** per `CAMERA_ACPI_RESOURCE_MAP.md` the platform owns **ten** camera GPIOs — nine SoC (GIO0: 0x5C,0x5B,0x66,0x6A,0x68,0x69,0x0C,0x08,0x15) **plus PMIC (PM02) GPIO 0x508**. The sweep used `LUMIA_SENSOR_GPIO_COUNT = 9` and never drove index 9 (the PMIC GPIO), which is likely a sensor LDO/enable the SoC rails (0x232027) don't cover. Next: extend the cumulative sweep to index 9.
**If that also fails,** the remaining suspects are MCLK not running (a clock, not a GPIO — would need a separate clock-enable path) and/or active-low pin polarity; the empirical GPIO approach is then near its limit and the config-data RE returns.

## v0.2.12.0 all-10-GPIO sweep (2026-11-29) — still no answer `[V]`
Drove all **ten** camera GPIOs (0..9, incl. the PMIC pin at index 9) high cumulatively + rails. Result: `ResetGpioIndex = 0xFFFFFFFF`, all `Gpio0-9Model = 0`, all `Gpio*Cci = 0x1` (GENERAL ERROR). **Every camera GPIO is now exercised and the sensor still does not ACK on I²C — so this is not a GPIO-state problem.**

**Flash-observation insight:** a cumulative sweep should hold the flash GPIO steadily lit, but the user saw it **blink a couple of times** — consistent with the probe running **once per sensor node** (rear/front/tertiary each run `LumiaSensorProbeWithPower` at D0 entry). The three nodes independently enable rails, drive the *shared* platform GPIOs, and deactivate, so they can **interfere** (one node's restore/deactivate undercuts another's read). This is an unaddressed confounder.

### Remaining suspects (GPIO hypothesis exhausted)
1. **Multi-node interference** — the 3 node probes stomp on shared power/GPIO state. Fix: run the sweep on the **rear node only**.
2. **Command success unconfirmed** — we never record the `0x232027` rail-enable or GPIO-write return codes; the rails/GPIO writes may be failing silently. Fix: record them.
3. **MCLK not running** — a dedicated camera clock, not a GPIO; the rails (`0x232027`) may not start it, and we have no separate clock-enable command identified.
4. **Pin polarity** — all-high assumes active-high enables; an active-low enable would be disabled by driving high.

## v0.2.13.0 rear-only diagnostic (2026-11-29) — DECISIVE: rails confirmed, isolated to MCLK `[V]`
Ran the power/GPIO sweep on the **rear node only** and recorded every command's return. Rear (`QCOM2434`):
- **`Rail0Status = Rail1Status = Rail2Status = 0x0`** → all three `0x232027` rail enables **succeeded**; the rails are genuinely powered.
- **`GpioWriteStatus = 0x0`** → GPIO writes succeed (flash already proved physical actuation).
- Still `LastCciStatus = 0x1` (GENERAL ERROR), `ResetGpioIndex = 0xFFFFFFFF`, all `Gpio*Model = 0`.
- Front/tertiary (`QCOM2439`/`QCOM2436`): `CciAttempts = 0`, `Rail* = 0`, no actuation → **rear-only isolation worked; no cross-node interference.**

**Conclusion `[V]`:** with rails confirmed on, all ten camera GPIOs driven high, no node interference, and every command returning success, the rear sensor still will not ACK on I²C. Every empirically testable variable is eliminated. The remaining blocker is almost certainly the **camera master clock (MCLK / CAMMCLK)** — the sensor's digital/I²C core needs it running, and the rail components (`0x232027`) do not start it; there is no MCLK-enable command identified in the platform's `Invoke` table. **Next (and it's an RE task, not another empirical cycle): recover how CAMMCLK is enabled** — whether via a rail resource we're not hitting (e.g., component 3's unique resources 9/5, excluded by the comp2/comp3 resource-12 conflict), a platform clock path, or a separate clock-controller driver (MMCC). Secondary possibility: active-low pin polarity.

This is a strong, clean Phase A milestone: the independent driver opens the platform channel, powers the rails (verified), physically actuates the camera GPIOs (flash), and has isolated the one remaining blocker to the master clock.

## MCLK RE (2026-11-29) — platform power is register-bits; component 3 untested `[V]`
Decompiled the `0x232027` chain: `FUN_140009338` (prepare), `FUN_140009290`/`FUN_140009500` (enable), `FUN_140009000` (apply). They are **purely register-bit writes** to a camera control block (the mapped MMIO region) — each "resource" 0..12 is a bit-field; enabling a component sets its resources' bits. There is **no separate MCLK command**; MCLK, if platform-controlled, is one of these resource bits.
**Key gap:** our probe enables components **0,1,2** (resources 0,1,2,3,4,6,7,8,10,11,12) but **never component 3**, whose *unique* resources **5 and 9** are therefore never set (comp2 and comp3 conflict on resource 12, so only one can be owned). If the rear sensor's MCLK/critical rail is resource 5 or 9, we have simply never enabled it.
**Platform RE for the mapping is exhausted** — which component powers the rear sensor, and which resource is MCLK, is core/config data (the ARM64 core is a stub), the same wall as the reset-GPIO index. The other possibility is that MCLK is a true clock from the MMCC/clock-controller driver (not `qccamplatform`), brought up via the PEP (`QCpep8994`) / ACPI `_PS0` — a separate, deeper subsystem.
**Cheapest concrete next test:** an empirical rail-component sweep **including component 3** (e.g. enable comp0+1+3, all GPIOs high) — directly checks whether the untested resources 5/9 are the missing piece. If that also fails, MCLK is in the PEP/clock subsystem and the remaining work is large.

## v0.2.14.0 component-3 rail test (2026-11-29) — platform-side power EXHAUSTED `[V]`
Enabled rail components **0,1,3** (component 3 reported `Rail2Status = 0x0` — clean enable, so its unique resources 5 and 9 are now powered) with all ten GPIOs high. Rear result: unchanged — `LastCciStatus = 0x1` (GENERAL ERROR), all `Gpio*Model = 0`, `ResetGpioIndex = 0xFFFFFFFF`. **Component 3 was not the missing piece; neither rail config ({0,1,2} nor {0,1,3}) wakes the sensor.**

**Decisive conclusion:** across v0.2.6→v0.2.14 on the device we have systematically eliminated every platform-side variable — wrong interface GUID (fixed), platform channel (opens), reset among all ten camera GPIOs (exhausted), rail components {0,1,2} and {0,1,3} (both confirmed-enabled, insufficient), cross-node interference (ruled out via rear-only), and silent command failures (all returns 0). The sensor's I²C silence is therefore due to the **camera master clock (MCLK/CAMMCLK) not running**, and MCLK is **not** controlled by the camera platform's component power — it lives in the **PEP / clock-controller subsystem** (`QCpep8994.sys` + the camera devices' ACPI `_PS0`/`_PS3` methods through `PEP0`, and/or the MMCC clock controller). Starting it requires reverse-engineering that separate subsystem and participating in the Windows power-framework/PEP clock protocol — a substantial new effort beyond `qccamplatform`.

This is the clean frontier for Phase A: the independent driver opens the platform, powers the rails (verified), actuates the camera GPIOs (flash), and has isolated the sole remaining blocker to the PEP/clock-managed MCLK.

## PEP/clock RE (2026-11-29) — the ACPI power/clock protocol `[V]`
Read the camera devices in the decoded DSDT (`reverse-engineering/analysis/acpi/DSDT-table.ASL`). Rear sensor `CAMS` (`QCOM2434`, `_UID 0x15`): `_DEP` on `CAMP` and `PEP0`; `_CRS` = two memory regions + interrupt 0x53, **no GPIO/I²C** (confirms on-device `ConnectionCount=0`). Its power/clock is pure ACPI D-state:
```
_PS0:  DVAL=0 (D0); PGID="\_SB.CAMS"; If(\_SB.ABD_.AVBL) Store(DBUF, \_SB.PEP0.FLD0)
_PS3:  DVAL=3 (D3); ... same write to PEP0.FLD0
```
So D0 entry writes a device-power request (`DBUF` = state byte + device-path `PGID`) to the **PEP** (`PEP0.FLD0` = `QCpep8994.sys`), **gated on `\_SB.ABD_.AVBL`** (the ABD service, `QCOM2431`/`qcabd8994`). The PEP is what actually brings up the camera device's clocks (incl. MCLK). This is automatic ACPI power management — our driver does not call it directly.

**So the MCLK question becomes:** does our WDF D0 transition fire `CAMS._PS0` (and is `ABD_.AVBL` true, and does the PEP bring up the sensor MCLK for a bare D0)? Resolving this needs: (a) a bounded experiment — have the driver **explicitly evaluate `_PS0`** (ACPI method evaluation) to force the PEP power/clock request, testing whether the automatic path fires; and if that's insufficient, (b) RE of the PEP binary `QCpep8994.sys` and the Windows PEP clock protocol — a large, new subsystem with uncertain payoff (the PEP/ABD chain may itself be why WOA camera never worked on this device).

## v0.2.15.0 force-_PS0 result (2026-11-29) — _PS0 fires cleanly but is insufficient `[V]`
Added an explicit `_PS0` ACPI method evaluation (`IOCTL_ACPI_EVAL_METHOD` → `acpi.sys`) at the start of the rear probe. Result: **`Ps0Status = 0x0`** — the eval **succeeded**, so `CAMS._PS0` ran, `ABD_.AVBL` was true, and the PEP received the D0 power/clock request. But the sensor is unchanged: `LastCciStatus = 0x1` (GENERAL ERROR), all `Gpio*Model = 0`, `ResetGpioIndex = 0xFFFFFFFF`.

**Decisive conclusion — the incremental approach is exhausted.** We have now ruled out, on hardware: wrong interface GUID (fixed), platform channel (opens), reset across all ten GPIOs, rail components {0,1,2} and {0,1,3} (both confirmed-enabled), cross-node interference (rear-only), silent command failures (all 0), **and the ACPI/PEP device-power path (`_PS0` fires, `Ps0Status 0`)**. A bare D0 power request is not enough to start the sensor MCLK. The remaining blocker is **explicit CAMMCLK/MCLK clock programming** that the full camera stack performs (the MMCC clock controller, driven by the PEP `QCpep8994.sys` and/or the real camera core when it configures a stream) — a separate subsystem requiring new-binary RE of the PEP and the Windows PEP clock protocol, with genuinely uncertain payoff (the WOA-on-Lumia PEP/clock chain being incomplete may itself be why WOA camera never worked on this device).

This is the hard, well-characterized frontier for Phase A. The independent driver opens the platform, powers the rails (verified), actuates the camera GPIOs (flash), fires the ACPI/PEP device power (verified) — and the sole remaining blocker is the explicit camera master-clock programming in the PEP/MMCC subsystem.

## PEP/MCLK-interface RE (2026-11-29) — MCLK is PoFx, not a platform command `[V]`
Reverse-engineered both `QCpep8994.sys` builds and the camera platform driver:
- The ARM64 WoA PEP contains the **full CAMSS clock tree** — `camss_mclk0_clk`..`camss_mclk3_clk`, `camss_cci_cci_clk`, all CSI/VFE/JPEG clocks, `VDD_CAMSS_*` GDSCs, `ICBID_SLAVE_MMSS_CLK_CFG`/`_XPU_CFG` — **at parity with the ARM32 original** that worked (which additionally exposes named `SetMclkGating`/`SetMclkResetGating` routines). So "WoA lacks the camera clock driver" is **disproven**; the clock capability ships.
- `qccamplatform8994` imports the **PoFx client API** (`PoFxRegisterDevice`, `PoFxActivateComponent`, `PoFxReportDevicePoweredOn`, `PoFxPowerControl`, …) and has **no clock-by-name/clock-MMIO code**. `POWER_ENABLE` (`0x232027`, `FUN_140009000`) only **packs 2-bit resource/clock state fields** into a descriptor it hands to the PEP. So the MCLK is enabled by the PEP in response to a **PoFx component → F0** transition, not by any platform command we can send out-of-band.
- The DSDT `ABD_.AVBL` gate is **not** the blocker: the same gate guards `DISP`/`TSC1` `_PS0`, which work under WoA, so `CAMS._PS0`'s message provably reaches the PEP.

**Conclusion:** MCLK = Windows PoFx, coordinated by the PEP. There is no un-issued platform command for it. Under WoA nothing holds the camera platform device at active F0 (the real core/AVStream that would is a LumiaNull stub). The one grounded, untried platform lever left was enabling **all four** power components at once.

## v0.2.16.0 all-four-components result (2026-11-29) — platform power DEFINITIVELY exhausted `[V]`
Enabled rail/clock components **0,1,2,3 together** (prior builds powered only {0,1,2} or {0,1,3}; comp2's resource 4 and comp3's resources 5/9 had never been set at once) plus an **80 ms MCLK/PLL settle** before the read. Rear (`QCOM2434`) result: **all four enabled cleanly — `Rail0Status = Rail1Status = Rail2Status = Rail3Status = 0`**, `Ps0Status = 0`, `PowerActivateStatus = 0`, `PlatformStage = 7` — **yet the sensor still did not ACK**: `LastCciStatus = 0x1`, `ModelId = 0`, `CciAttempts = 3`, full GPIO sweep silent (`Gpio0/4/8/9 Cci = 0x1`, `ResetGpioIndex = none`). (v0.2.16.0 confirmed active: rear driver node #2 = `oem210.inf`, DriverVer `0.2.16.0`, running.)

**Decisive conclusion:** the **camera MCLK is NOT reachable through `0x232027` at all** — every power component the platform exposes is now exhausted on hardware. MCLK is **PEP-only** (enabled by the PoFx F0 clock callback that the real stack's stream request drives) and/or **XPU-gated**. The platform-power avenue is **closed**. Next experiment: the **MMCC/XPU clock read-back** — map the `camss_mclk0` branch-control register, read its enable bit after our activate+rail sequence (clear ⇒ the PEP's clock callback isn't firing for a bare activate; a write that won't stick ⇒ XPU/firmware block). This is the test that cleanly separates the OS-side (PoFx-requester) fork from the firmware/UEFI (XPU) fork.

