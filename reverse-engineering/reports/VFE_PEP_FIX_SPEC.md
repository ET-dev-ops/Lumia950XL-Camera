# VFE0 PEP acceptance: fix specification

Date: 2026-12-01. Follows `VFE_BANDWIDTH_VOTE_PEP.md`. Status: **specification only**. Nothing is built or deployed, and the phone is unchanged.

Labels: `[V]` verified from binaries or firmware. `[D]` vendor documentation. `[H]` hypothesis. `[S]` proposed change.

## 1. What the PEP requires before it accepts VFE0 `[V]`

Sources:
- PEP: `qcpep8994.woa.arm64.sys` (the phone's copy). Decompile: `reports/ghidra/targeted/qcpep8994.woa.arm64.sys/all-decompiled.txt`.
- Structures (Microsoft Learn `[D]`):
  - `PEP_REGISTER_DEVICE_V2` = {DeviceId, KernelHandle, Register, DeviceHandle, DeviceAccepted};
  - `PEP_DEVICE_REGISTER_V2` = {Flags u64, ComponentCount u32, Components[] at +0x10};
  - `PEP_COMPONENT_V2` = {Id GUID, Flags u64 +0x10, DeepestWakeableIdleState +0x18, **IdleStateCount +0x1C**, IdleStates +0x20}.

`FUN_140050118` (register device) accepts a device only if all of the following hold:

1. **The device ID is in the ACPI-built device list** (`FUN_14006f5b8`, by `RtlCompareUnicodeString` on the namespace path).
2. **The component count matches.** The PEP's count (`cfg+0x40`, incremented once per ACPI `COMPONENT` by `FUN_140198700`) must equal `Register->ComponentCount`. The only exception is a device whose type (`cfg+0x80`, the optional integer after the path in the `DEVICE` package) is neither 0 nor 2. VFE0 has no type, so its type is 0.
3. **The F-state count matches for every ACPI component.** The PEP side is `set[0]+0x28` of the component's F-state object (`comp+0x18`; record stride 0x68, via `FUN_140062b50(obj, 0)`). `FUN_140061438` keeps it as "highest FSTATE index + 1". It must equal that component's `IdleStateCount`.
   - The check is skipped only for the two special devices (`DAT_140173790`, `DAT_140173738`).

On a mismatch the PEP sets `DeviceAccepted = 0` (PepDeviceNotAccepted) and marks the device state 4. PoFx then answers every `PoFxPowerControl` for the device with STATUS_NOT_SUPPORTED `[D]`.

What the ARM64 ISP registers (`FUN_1400087b0`):
- 4 components (IDs in `VFE_BANDWIDTH_VOTE_PEP.md` §2).
- `IdleStateCount` = 2 and `DeepestWakeableIdleState` = 1 for each.

ACPI has 3 components with 2 F-states each. **To be accepted, VFE0 needs a 4th ACPI component with exactly 2 F-states (FSTATE 0 and FSTATE 1).**

## 2. Where the PEP reads the camera configuration `[V]`

- `FUN_140033fb0` walks the evaluated `PEP0` methods. A fixed list (`DVMM PGSD LDRS LDBG ADCN PGCC SPTM`) has dedicated handlers.
- **Any method whose name ends in `MD`** goes to `FUN_14018fce0` (`DEVICE` package parser) into the primary device list `DAT_1401736d0`. Names ending in `MX` go to the secondary list.
- DSDT: `Scope(\_SB_.PEP0) { Method(CPMD) { Return(CPCC) } … Name(CPCC, Package(3) { DEVICE \_SB.JPGE, DEVICE <CCI>, DEVICE \_SB.VFE0 }) }`, at `DSDT-table.ASL` line 20941 onwards.
- The component parser (`FUN_14018c6a8`) accepts `FSTATE`, `PSTATE`, `PSTATE_SET` and two keyword classes.
- A resource-less `FSTATE` package is normal in this firmware: there are 67 `Package(2){"FSTATE", n}` instances. Whole components made only of empty F-states also exist, for example:
  - `\_SB.PCI0`, `\_SB.PCI0.RP1`, `\_SB.UAR2`, `\_SB.UAR8`;
  - `\_SB.ADSP.SLM1.ADCM.AUDD` components 1, 2, 4–7, 0xA, 0xB, 0xE.

## 3. Option A: add component 3 to VFE0 (ACPI) `[S]`

### 3.1 ASL change

```
// in Name(CPCC) -> Package(0x5) { "DEVICE", "\\_SB.VFE0", COMPONENT 0, COMPONENT 1, COMPONENT 2 }
// becomes Package(0x6) and gains, after COMPONENT 2:
Package(0x4)
{
    "COMPONENT",
    0x3,
    Package(0x2) { "FSTATE", Zero },
    Package(0x2) { "FSTATE", One }
}
```

- This gives no F-state resources, no P-state sets and no device type. It is the minimum that satisfies §1. Its shape copies firmware components that already exist.
- **It is not the "real" definition of component 3 (`CFE3EAE8-…38B9`).** No firmware here defines one, so the PEP will do nothing when component 3 changes F-state.
- The ISP never sends P-state requests to component 3: `FUN_140008d28` is only called with components 0/1 (VFE) and 2 (CPP).

### 3.2 Exact AML edit (on `DSDT-table.aml`, SHA-256 `BE6CB0C5…7260FB`, 184,851 bytes)

The chain is verified by PkgLength walking (`reverse-engineering/tools/acpi-pep/amlchain.py` lists every Scope/Method/Device whose range contains the insertion point; only these two are found):
- outer `Scope(\_SB_)` at 0x24 (PkgLength 184814, 3-byte encoding, ending at the table end 0x2D213);
- inside it, `Scope(\_SB_.PEP0)` at 0x15D11 (PkgLength 15108, 3-byte encoding, end 0x19816);
- `Name(CPCC)` at 0x15D37, whose `Package(3)` op is at 0x15D3C (PkgLength 10470, 3-byte, end 0x18623);
- VFE0 `Package(5)` op at 0x17008 (PkgLength 5658, 3-byte, end 0x18623). VFE0 is CPCC's last element.

| Step | Offset | Change |
|---|---|---|
| 1 | 0x18623 | **Insert 40 bytes:** `12 27 04 0D 43 4F 4D 50 4F 4E 45 4E 54 00 0A 03 12 0B 02 0D 46 53 54 41 54 45 00 00 12 0B 02 0D 46 53 54 41 54 45 00 01` |
| 2 | 0x1700C | VFE0 NumElements 0x05 → **0x06** |
| 3 | 0x17009 (3 bytes) | VFE0 PkgLength 5658 → **5698** (still a 3-byte encoding) |
| 4 | 0x15D3D (3 bytes) | CPCC PkgLength 10470 → **10510** |
| 5 | 0x15D12 (3 bytes) | `Scope(\_SB_.PEP0)` PkgLength 15108 → **15148** |
| 6 | 0x25 (3 bytes) | Outer `Scope(\_SB_)` PkgLength 184814 → **184854** (still a 3-byte encoding) |
| 7 | 0x04 (u32) | Table length 184,851 → **184,891** |
| 8 | 0x09 | Recompute the checksum so the byte sum ≡ 0 |

- **Byte check:** the inserted bytes match, byte for byte, the existing AUDD component 2 (`… 0A 02 …`, one occurrence in the DSDT) except for the index byte.
- **Verification before any use:** unassemble the patched table with the SDK `asl.exe /u` and diff it against `DSDT-table.ASL`. Only the VFE0 package count and the new component may differ.

### 3.3 Delivery without touching the UEFI: acpi.sys registry override `[V]`

Source: the phone's `acpi.sys` (10.0.22000, copied read-only to `analysis/os/acpi.phone-22000.sys`). Functions are under `reports/ghidra/targeted/acpi.phone-22000.sys/`.

- **Gate:** `FUN_1c00b82d8` sets flag `0x10000` only if `SystemStartOptions` contains `TESTSIGNING` (`FUN_1c00b88c8`). `FUN_1c008c8a8` does nothing without that flag.
- **Key:**
  - `HKLM\SYSTEM\CurrentControlSet\Services\ACPI\Parameters\<Sig>\<OEMID>\<OEMTableID>`, where spaces become `_` (`FUN_1c008cb60`). Here that is `…\Parameters\DSDT\QCOMM_\MSM8994_`.
  - Its subkeys are hex revisions. The highest one ≥ the table's OEM revision (3) is used (`FUN_1c00ab7a0`), for example `00000003`.
- **Values:**
  - `Action` REG_DWORD: 0 = apply.
  - Binary values `00000000`, `00000001`, … (each ≤ 0x4000 bytes, read until one is missing), holding records `{u32 offset, u32 length, data[length]}` (`FUN_1c00ab158`). A record with length 0 sets the table size to `offset`. Records may grow the table.
- **To deliver:** write the whole patched table as records, in values of up to 0x4000 bytes, under `…\00000003`.
- **To undo:** delete the `…\Parameters\DSDT` key. If the phone cannot boot, delete it offline from the SYSTEM hive in mass-storage mode, or boot without `TESTSIGNING` (which disables the override).
- **Still to check:** `TESTSIGNING` in the phone's `SystemStartOptions` (the phone was unreachable during this RE). That test-signed drivers load already implies it.

## 4. Option B: patch the ARM64 ISP to 3 components `[S]`

Instruction sites in `qccamisp8994.arm64.sys` (VA = file image base 0x140000000):

| VA | Original | Patch |
|---|---|---|
| 0x140008834 | `mov w8,#0x4` (ComponentCount) | `#0x3` |
| 0x1400088d4 | `cmp w23,#0x4` (component init loop) | `#0x3` |
| 0x1400089bc | `cmp w19,#0x4` (latency/residency loop) | `#0x3` |
| 0x1400089c8 | `mov w19,#0x4` (cleanup loop) | `#0x3` |
| 0x140007268 | `bl 0x140008698` (activate component 3) | `nop` |
| 0x1400072d8 | `bl 0x140008728` (idle component 3) | `nop` |
| 0x1400216d4 | `bl 0x140008698` (activate 3, CPP path) | `nop` |
| 0x1400216f4 | `bl 0x140008728` (idle 3, CPP path) | `nop` |

- PoFx must never see component index 3 once only 3 components are registered.
- The binary must then be re-signed with the workspace test certificate and the DriverStore copy replaced (a system-driver replacement).
- This modifies Qualcomm code, and the patched file must not be distributed.

## 5. Recommendation

Option A first:
- It is data-only and leaves vendor binaries untouched.
- It has firmware precedent for the added package, and it is reversible by deleting one registry key.
- Option B stays as the fallback.

## 6. Risks once the PEP manages VFE0 (both options) `[H]`

1. **FD collapse.** Component 0's F0 list is `VDD_CAMSS_VFE` on, then **`VDD_FD` on → off**, then the VFE clocks. Our driver powers the FD domain directly (the MMU6 fix). If the ISP activates component 0 after that, the PEP's `VDD_FD` off may collapse FD again and bring back the MMU6 SMMU fault.
   - Before the first armed test, check the order (FD power-up time against ISP component-0 activation).
   - Be ready to re-assert FD power after activation.
2. **Normal idle power-down.** Component 0/1/2 F1 gates the VFE/CPP clocks and turns the footswitches off. This is the W10M design. Until now the VFE was powered only because it was left on at boot.
3. **Boot risk** from a malformed table: mitigated by the disassembly diff (§3.2) and the offline undo (§3.3).

## 7. Proposed build steps (PC only; needs approval)

1. Generate `DSDT-vfe0-c3.aml` with the §3.2 edit, plus a generator script that asserts every offset and old value before changing it.
2. Verify with `asl.exe /u` and a diff against the original ASL; check the checksum and length.
3. Emit install / uninstall `.cmd` scripts (reg.exe binary values in records ≤ 0x4000) and an offline-recovery note.
4. Deploying needs separate approval: install, reboot, check that the PEP accepts VFE0, then the camera test.

## 8. Build status (2026-12-01): Option A built on the PC, not deployed

- **Generator:** `drivers/camera/tools/gen_acpi_override.py`. Before patching, it asserts:
  - the source hash and OEM fields;
  - every offset and old value: the VFE0/CPCC/`Scope(\_SB_.PEP0)`/`Scope(\_SB_)` PkgLengths and NumElements;
  - that the AUDD reference component appears exactly once and component 3 is absent.
- **Output:** `drivers/camera/build/acpi-override/` (firmware derivative; do not redistribute).
  - `DSDT-vfe0-c3.aml`: 184,891 bytes, SHA-256 `A4647C76CE26CE562BAAD30DA01BFAD24266365946B484FA877EF3E961D98056`, valid checksum.
  - Only the 11 expected bytes change before 0x18623 (length 0x04–0x07 as needed, checksum 0x09, the PkgLengths at 0x25/0x15D12/0x15D3D/0x17009, NumElements 0x1700C). The tail is shifted by exactly 40 bytes.
  - `Lumia950XL-VFE0-DSDT-Override.reg`: SHA-256 `8527D892…81EB2`. 12 values (11 × 0x4000 and 4,771 bytes). Value `00000000` starts with the size record `{184891, 0}`.
- **Further acpi.sys finding `[V]`:** a DSDT override is applied to a header-only copy of the firmware table (Length forced to 0x24; `FUN_1c00b8cb8`, also `FUN_1c00b7438` for FACP/SSDT/PSDT/APIC/PCCT). So the override must carry the whole table. Its grow path copies `old->Length` bytes, so the size record must come first. The generator models this loop (`simulate_acpi_sys`) and fails the build on any overrun.
- **Verification done:**
  1. SDK `asl.exe /u /ResDecode` disassembly diff, original against patched: only the header comment, the file name, `Package(0x5)` → `Package(0x6)` for VFE0, and the new `COMPONENT 0x3 {FSTATE Zero} {FSTATE One}`.
  2. The PEP-config parser on the patched ASL shows VFE0 with 4 components; component 3 has FSTATE 0 and 1.
  3. The modelled acpi.sys record replay of the generated values gives the patched table exactly. So does the re-parsed `.reg` file.
  4. The phone scripts (`drivers/camera/acpi-override/*.ps1`) parse with no errors in Windows PowerShell 5.1. Their `Expand-OverrideRecords` rebuilds the patched table from the real values (same SHA-256).
  - **Not possible:** an `asl.exe` round-trip compile. The compiler rejects its own disassembly at line 10 for the unmodified original too, so this is a tool limitation.
- **Not done (needs approval):**
  - copy the folder to the phone;
  - run `Check-AcpiOverride.ps1` (read-only; it also confirms TESTSIGNING);
  - `Install-AcpiOverride.ps1`, then reboot, then the check again (expect the PATCHED live DSDT);
  - the camera test (watch `VFE_BW` and `fd_gdsc`).
- **Recovery:** `drivers/camera/acpi-override/README.md` (uninstall script; offline SYSTEM-hive key delete; or turn test signing off).

## 9. Deployed (2026-12-02) `[HW]`

- **Staged** to `C:\Data\Lumia950XLSensor-Stage2\acpi-override`; all 6 files verified by SHA-256.
- **Preflight (`Check-AcpiOverride.ps1`):**
  - `SystemStartOptions` = ` TESTSIGNING  NOEXECUTE=OPTIN  FVEBOOT=1622016  NOVGA`, so TESTSIGNING is present;
  - live DSDT = original `BE6CB0C5…`;
  - no override key.
  - `manage-bde -status C:` reports the volume fully decrypted with no protectors, so the offline recovery needs no key.
- **Install:** `reg import` succeeded. The read-back of 12 values expands to `A4647C76…98056`, matching the build.
- **Reboot:** the phone was back in about 5.5 min (boot 2026-12-01 14:04:16 local, -480).
  - `Check-AcpiOverride.ps1` reports **live DSDT 184,891 bytes, SHA-256 `A4647C76…98056` = PATCHED (override active)**.
  - No new crash event (the last 41/1001/6008 is still 2026-11-30 20:56Z).
- **Devices after boot:** `qcISP` (`ACPI\QCOM2432\16`, VFE0) is running with problem code 0. Camera platform, rear sensor, JpegE and AVStream are running.
- **Unchanged:** the boot-time `VfeDomainBoot` snapshot (taken before the ISP votes) is byte-identical to before.
- **Not yet shown:** that the PEP accepts VFE0. That needs a camera session (armed probe and MediaCapture test), where we expect `VFE_BW transitioning to state a` without `Failed to request bandwidth`.

## 10. Armed camera test with the override (2026-12-02) `[HW]`

Evidence is in `testing/logs/crash-2026-12-02-acpi-override/`:
- `mediacapture-test-v0423-acpi.log`, `avs-probe-dump-v0423-acpi.log` / `decoded-probe24.txt`;
- `camtrace-live24.etl` / `decoded-live24.txt`;
- `MEMORY.DMP` (735 MB, kept local); `analyze*.txt`, `stack-residue.txt`, `pep-walk.kd` / `pep-devices.txt`.

**What happened:**
- The MediaCapture test reached `StartRecordToStreamAsync`, then the phone **bugchecked and rebooted**.
- Event 41 and 6008 were logged. The probe was disarmed as designed, and the next boot was normal.

**The PEP now accepts VFE0 (dump, `pep-walk.kd`):** the PEP device record `\_SB.VFE0` shows **components = 4, state = 3** (registered; a rejected device would be 4). JPGE, CAMP, GPU0, PCI0 and UAR2 also show 3. The override fixed the acceptance.

**Probe:**
- 522 AVS calls; the v0.4.23 run without the override had 523, the extra one being the final close. The session never closed, and the CSI mux is still marked held.
- `AvsFutureResServed` 3. FD was powered at every logged call (`fd_gdsc` = pwr), so **this is not the MMU6/FD fault**.
- The trace stops mid-configuration (`CAC_WB_CONFIG`, 8.98 s). The last second before the crash was not flushed.

**Crash (`analyze.txt`):**
- **0x1 `APC_INDEX_MISMATCH`**, raised at `nt!KiSystemServiceExit`, after **syscall 7 (`NtDeviceIoControlFile`)** from `svchost.exe` (the camera frame server).
- Thread `KernelApcDisable` = −1. `MutantListHead` holds **one owned KMUTEX**, at `0xffffbd8a80476b58` (ApcDisable 1, OwnerThread = the crashing thread).

**Owner of the leaked mutex `[V]`:**
- It sits in a 0x440-byte nonpaged block tagged `qcv0`. `qcv0` is the ISP's `WdfDriverCreate` `DriverPoolTag` (`FUN_140086000`, i.e. `DriverEntry`).
- The block's vtable is `Wdf01000!FxIoQueue`. Its context-type info is `qccamisp8994+0x51138` = `QUEUE_CONTEXT` (0x40 bytes).
- The context's first field is the WDFDEVICE handle; the mutex is at **context+8**. This is the ISP's global command mutex:
  - `DAT_140072510` points to it, initialised in `FUN_140075e10` after `WdfIoQueueCreate`;
  - it is acquired by `FUN_1400757a8` ("ACQUIRE_GLOBAL_MUTEX") and released at the end of each command handler (`FUN_1400050d8`, `FUN_140005ff0`, …).
- Stale stack contents show the path: `ks!CKsPin::ClientSetDeviceState` (pin → RUN) → qccamavs8994 → the ISP dispatcher `FUN_140005ff0`. Deeper frames were overwritten.

**Interpretation:**
- `[V]` The override changed the outcome at the same step: a clean `STATUS_NOT_SUPPORTED` bandwidth failure before, an ISP mutex leak during the RUN transition now.
- `[H]` VFE start now passes the bandwidth vote and takes a path W10M never took without a streaming sensor (a start or precapture wait/timeout, or an error path). That path returns to user mode still holding the ISP global command mutex.
  - Our sensor driver does not yet make the sensor stream, so the VFE can never see a start-of-frame.
  - On W10M the sensor streamed, so this path was not hit.

**State left on the phone:**
- The override is still installed, and the boot is normal.
- The probe is disarmed. AVS only sees a sensor on armed boots, so no camera session can reach RUN on normal boots.
- Undo: `Uninstall-AcpiOverride.ps1` + reboot.

**Next options:**
1. RE the ISP RUN/VFE-start path (`FUN_140005ff0` branches, `FUN_14007b048` `DAL_vfe_start`, `FUN_14000d3b0` start precapture, `FUN_14007a1b0`) to find the release that is skipped, and what condition takes that path.
2. Implement real sensor streaming, so the VFE sees frames as on W10M (needed for a picture anyway).
