# Sensor power-up + model-ID read (recovered from original ARM32 rear sensor)

Source: `qccamrearsensor_primarySMIApp8994.arm.sys` (sha256 `14230b…`) + `qccamplatform8994.arm64.sys`. `[V]` verified · `[H]` hypothesis · `[U]` unrecovered.

## Key bridge `[V]`
The camera platform **command namespace `0x2320xx` is shared between the ARM32 and ARM64 stacks.** The ARM32 sensor's power-up issues the same command codes that the ARM64 platform `Invoke` dispatcher (`FUN_140002260`) handles. So the ARM32 power sequence can, in principle, be replayed through our ARM64 `Invoke` interface.

## Platform power vs sensor power `[V]`
- `0x23201B` = **DeviceActivate** (`FUN_140003010`): ref-counts and calls `PoFxActivateComponent` — wakes the **platform device** (PoFx D0). The sensor `PowerOn` calls this first.
- `0x23201F` = **DeviceDeactivate** (`FUN_140003090`): `PoFxIdleComponent` — idles the platform.
- `0x232027` / `0x23202B` = per-**component** rail/clock enable/disable (see PLATFORM_PRIVATE_INTERFACE_ABI.md). The actual sensor rails/MCLK come from here.

## ARM32 `CCameraSensorDriver_SMIApp_PowerOn` sequence `[V]` shape, `[U]` details
`FUN_00402e0c`:
1. `FUN_0040a4b8(ctx)` init/guard (returns 0x14 on fail).
2. `vtable[ctx+0x2E748](ctx)` — power step 1 `[U]`.
3. **`0x23201B`** (activate platform power).
4. `vtable[ctx+0x2E74C]`, `[+0x2E750]`, `[+0x2E760]` — further power/clock/reset + CCI-config steps `[U]`.
5. Then the model-ID read.
The `[U]` vtable steps (which internally issue `0x232027` rail-enable with the sensor's component index, MCLK, reset-GPIO deassert, and settle delays) are set up from the sensor's data tables (the 4 MB `.data`); the **component index, MCLK, reset GPIO and delays are not yet individually recovered.**

## Model-ID read `[V]`
Detection `FUN_0040abd8` (`cam_drv_on`) reads the SMIA++ **SensorModel** as a 16-bit value (standard SMIA register `0x0000`), stored at `ctx+0x2B79C`. Known model IDs special-cased in code: **`0x5E80`** (with revision 0x09/0x0F), **`0x3BB`**, **`0x7A3`** (rotation), **`0x0298`** (NVM fix). These are the values a *successful* read should return — useful success signals. Our Stage 2 scan already reads reg `0x0000` 16-bit; the slave address is still to be confirmed from `cam_drv_on`'s CCI config (`FUN_0040b248`).

## Bottom line for our ARM64 Stage 2 driver
- A correct model-ID read requires a **multi-command power-up**, not a single call: `0x23201B` (platform activate) → sensor rail/clock/reset power (`0x232027` + MCLK/reset) → `0x232003` (CCI init) → read `0x0000` → power down.
- `0x23201B` is a safe PoFx activate. The remaining unknowns (`0x232027` component index for the rear sensor, MCLK, reset GPIO, delays) are held in the sensor's data tables / vtable and the stubbed ARM64 core, so they are **most efficiently resolved empirically** on-device (armed with these commands + the known model IDs) — or by a deeper trace of the ARM32 sensor vtable + its 4 MB config data.
