# Qualcomm Camera Platform — Private-Interface ABI (recovered)

> **Correction 2026-12-01 `[V]`:** `0x232027`/`0x23202B` are **`IOCTL_KMD_CAMERA_PLATFORM_CSI_CLK_MUX_CONFIG`** and its
> release, not rail/clock power enables. "Component" = CSID index, "resources" = CSI clock-mux slots, and
> `FUN_140009000`/`FUN_140009150` write the select/enable registers at CAMSS top 0xFDA00020–0x47. See `CSI_CLOCK_MUX_CONFIG.md`.
> The power-model text below is kept for history.

Source: `qccamplatform8994.arm64.sys` (sha256 `92c908db…`), REA/Ghidra 12.1.4. `[V]` verified in binary · `[H]` hypothesis.

## Acquisition path `[V]`
1. Interface class GUID **`{8D73CE35-93CF-4795-8DB9-40BBE130D859}`** (bytes at `.rdata 0x14001b708`). Enumerate with `IoGetDeviceInterfaces`, open the returned symbolic link.
2. Send internal IOCTL **`0x002326A7`** (`GET_PVT_INTF`). Handler `FUN_1400029a8` (`CameraKMDPlatformInternalEvtIoControl`) fills the 56-byte output:
   - `out[40] = Context` (opaque device context)
   - `out[48] = Invoke = FUN_140002260`
   - returns 0 on success, `0xC000000D` (STATUS_INVALID_PARAMETER) on NULL out.
3. Sibling IOCTL **`0x002326AB`** (`GET_FUNCTION_TABLE`) returns a function pointer from `ctx+0xB0`.

## Invoke callback `[V]`
`NTSTATUS-shaped Invoke(Context, Command, InBuf, InLen, OutBuf, OutLen)` → `FUN_140002260`, a switch on `Command`. **Return value is a Qualcomm CCI status, not an NTSTATUS** (0 = OK, 1 = GENERAL ERROR, …). Command codes (`0x2320xx`):

| Command | Handler | Meaning `[V]`/`[H]` |
|---|---|---|
| `0x232003` | FUN_140004148 ×3 | init/configure the CCI master objects `[H]` |
| `0x232007` | FUN_1400042c8 ×3 | deinit/close `[H]` |
| **`0x23200B`** | FUN_140003918 | **CCI read** (selects camera index at req+0x3A; ours) `[V]` |
| `0x23200F` | FUN_140003a18 | CCI write `[H]` |
| `0x232017` | FUN_140001890 → WritetoGpio | **GPIO WRITE** `[V]`: InputBuffer = `{ ULONG gpioIndex; UCHAR value }`; writes `GPIO[gpioIndex] = value` (drives reset/XSHUTDOWN etc.). |
| `0x23201B` / `0x23201F` | FUN_140003010 / FUN_140003090 | **DeviceActivate / DeviceDeactivate** — ref-counted PoFx `PoFxActivateComponent`/`PoFxIdleComponent` (wake/idle the platform device). The sensor PowerOn calls `0x23201B` first. `[V]` |
| **`0x232027`** | FUN_140009338/9290/9500 on power mgr `ctx+0x60`, index = `(byte)*InBuf` via a 5-int map | **power/enable a component** `[H]` |
| **`0x23202B`** | FUN_1400093e8(powermgr, idx) | **power/disable a component** `[H]` |
| `0x23202F` | returns `*(ctx+0x78)` | getter (used by platform init) `[V]` |
| `0x232033` | returns `DAT_14002af40` | getter `[H]` |
| `0x232037`/`3B`/`3F`/`43`/`4B`/`4F`/`57`/`7B` | various FUN_14000xxxx | further CCI/clock ops `[H]` |
| `0x232047` | stores `*InBuf` into `ctx+(InBuf[2]+0x10)*8`, idx<6 | register a sub-device slot `[H]` |
| `0x232053` | FUN_1400019a8 → WritetoGpio | **GPIO READ** `[V]`: InputBuffer = `{ ULONG gpioIndex }`; reads `GPIO[gpioIndex]`. (Write is `0x232017`.) |
| `0x23206F` / `0x232073` | FUN_140001f78(1/2) | **Gyro** start/stop (ADSPSensorStartStopGyro) — not image sensor `[V]` |
| `0x23205B`,`5F`,`63`,`67`,`6B` | FUN_1400019xx–1Exx | misc `[H]` |

## Power vs reset — why rails alone failed `[V]`
`0x232027`'s hardware apply (`FUN_140009000`) only writes **packed rail/clock enable bits** to a control register — it does **not** touch any GPIO. The sensor **reset (XSHUTDOWN)** line is a GPIO driven by `WritetoGpio` (`FUN_14003b6b8`: opens the GPIO target, IOCTL `0x480004`/`0x480000` = write pin high/low), reachable through commands `0x232017` / `0x232053`. So a full sensor power-up is: enable rails/clocks (`0x232027`) **→ deassert reset GPIO** (`0x232053`, or the sensor's own ACPI GpioIo resource) → settle → CCI read. The v0.2.8.0 probe did the first step only, leaving the sensor in reset — hence CCI GENERAL ERROR. The reset **GPIO pin identity** is board/sensor-specific (the sensor device's ACPI `_CRS` Connection resources, which our PrepareHardware already enumerates, or the platform's GPIO config).

### GPIO write ABI (actionable) `[V]`
To deassert reset, send `Invoke(ctx, 0x232017, InputBuffer={ULONG gpioIndex; UCHAR value}, 8, NULL, 0)`. `gpioIndex` is 0-based into the platform's GPIO array, stored in `_CRS` order by `FUN_14003b374`: **0=`0x5C`, 1=`0x5B`, 2=`0x66`, 3=`0x6A`, 4=`0x68`, 5=`0x69`, 6=`0x0C`, 7=`0x08`, 8=`0x15`** (SoC GPIOs; `0x508` PMIC is separate). `value` = pin level (reset deassert is typically high=1 for active-low XSHUTDOWN). The platform never drives these itself — the index always comes from the (stubbed ARM64) core, so **which index is the rear reset is the one remaining unknown.** Because all nine are confirmed camera GPIOs, a bounded on-device sweep (drive each high → read model-ID → restore) is a safe way to identify it, with the known model IDs (`0x5E80`/`0x3BB`/`0x7A3`/`0x0298`) as the success signal.

## CCI status enum `[V]` (`FUN_140007748`)
`0 CCI_Status_OK` · `1 GENERAL ERROR` · `2 ERROR_IRQ` · `4 IRQ EXPIRED` · `8 NOT_SUPPORTED` · `0x10 MASTER_NOT_READY` · `0x20 BAD_PARAM` · `0x40 NULL_PTR` · `0x80 BAD_STATE` · `0x100 NO_RESOURCE` · `0x200 HARDWARE_ERROR` · `0x400 INSERTION_FAILURE` · `0x800 SET_PARAM_NOT_SET` · `0x1000 INVALID_FRAME` · `0x2000 ABORT` · `0x4000 HEAP_EMPTY` · `0x8000 BUSY` · `0x40000 ALLOCATION_FAILURE`.

## Power model — command `0x232027` enable / `0x23202B` disable `[V]` mechanics, `[H]`/`[U]` mapping
`FUN_140002260` case `0x232027`: `idx = (byte)InputBuffer[0]` (0–3), looks up a 5-int **resource-ID list** for that component, calls `FUN_140009338` (prepare/ownership check — returns `6`=busy if a resource is owned by another component) then `FUN_140009290` (enable), then `FUN_140009500`.
- `FUN_140009290` walks the resource-ID list (terminated by `0xD`), marks each resource owned by `idx`, then `FUN_140009000` applies the hardware enable. Returns `0` on success, `3` on bad args.
- Per-component resource-ID lists (verified in the table): **comp0 `{6,10,0,1}`, comp1 `{7,11,2,3}`, comp2 `{8,12,4}`, comp3 `{9,12,5}`**.

What is NOT in this binary:
- **`[U]` What each resource ID (0–12) physically is** (rail / clock / MCLK / reset GPIO). No rail/clock name strings; IDs are resolved by lower layers (`FUN_140009000` → ACPI/hardware). The GPIO strings present are CCI interrupt-queue status, not sensor power rails.
- **`[U]` Which component index is which sensor.** The index is chosen by the **caller** (`InputBuffer[0]`), i.e. by the core/sensor driver — not decided here. The WOA ARM64 core/sensors are LumiaNull stubs, so the authoritative mapping + full power-up **sequence** (which component, MCLK, reset-GPIO deassert, settle delays, ordering) must be recovered from the **original ARM32 core/sensor drivers**.

Implication: a correct, safe sensor power-on needs (1) the per-sensor component index and (2) the full power-up sequence, recovered from the original core/sensor — OR a bounded on-device sweep that enables each platform-defined component (using the platform's own configs), attempts the model-ID read, and powers off. Either way, powering **energizes real camera rails**.

## Consequences for our Stage 2 sensor
- CCI read command `0x23200B` and the acquisition path are correct and work on device (v0.2.7.0: PlatformStage 7).
- **Bug fixed:** `LumiaSensorCciRead` treated the Invoke return with `NT_SUCCESS()`, so CCI error `1` was read as success (false detection). Now it requires `== CCI_Status_OK` and records the raw CCI status + the request `Result` field.
- **To read a real ModelId** the sensor must be powered first (command `0x232027`). The **component-ID → rail mapping is not yet recovered** (the 5-int map + power-manager functions `FUN_140009338/9290/9500` need decoding) and must not be invented. Powering also energizes real camera rails — it is no longer "read-only".
