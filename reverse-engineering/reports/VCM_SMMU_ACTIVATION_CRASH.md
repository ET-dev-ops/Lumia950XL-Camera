# v0.4.12 Camera-app crash: camera core init now succeeds, then the VCM/SMMU activation aborts (2026-12-01)

Labels: `[V]` decompiled/disassembled or read from the dump; `[HW]` observed on the phone; `[H]` hypothesis; `[U]` unknown.
Evidence folder: `testing/logs/crash-2026-11-30-v0412-camera/`. It holds the dump `113026-30984-01.dmp`, `analyze*.txt`, the
partial trace, the phone's `qcsmmu8994.sys`/`.inf` and `qccamavs8994.phone.sys` (identical to the analysed AVS,
SHA-256 `f5b1542d…1439`), and `smmu.disasm.txt`.

## 1. What happened `[HW]`

- v0.4.12 install, unarmed reboot and armed boot were clean. On opening the Camera app the phone froze. Events: Kernel-Power 41 at
  19:18:03, 6008 (unexpected shutdown 19:16:30). The phone rebooted by itself and wrote a **kernel triage dump**
  (`CrashDumpEnabled = 7`).
- The one-shot arm was already consumed, so the reboot came up with the probe off. No repeat.
- The probe telemetry and the ETW trace for the session were lost: the hive and the ETW buffers were not flushed before the freeze.
  The trace file stops at 1.8 s. The registry still holds the boot flush (7 calls).

## 2. Bugcheck `[V]`

- **0x3D INTERRUPT_EXCEPTION_NOT_HANDLED**, parameters 0, processor 6, process `svchost.exe` (camera frame server).
  Bucket `0x3D_qcsmmu8994!unknown_function`.
- Entry `nt!KiKernelSp0SystemErrorHandler`: an ARM64 **SError**, an asynchronous external abort, i.e. a bus access that
  failed in hardware.
- Raw stack (the triage dump keeps the thread stack), innermost first:
  `qcsmmu8994+0x76bc ← +0x7778 ← +0xb1fc ← +0x972c ← +0x11b54 ← +0x120d4 ← qccamavs8994+0x1f56b4 ← +0x1d64fc ← +0x1ecf10 ← +0x1eabbc`.
- AVS functions (from their log strings): `CPin::SetState` (STOP→ACQUIRE) → `CPreviewPin::AcquireResources` →
  `CCaptureFilter::AcquireFilterResources` (`FUN_1401d6348`) → **`VcmManager::ActivateVcm`** (`FUN_1401f5630`) → SMMU interface
  `SetState(ctx, 1)`.
- **Faulting access** (`qcsmmu8994` `FUN_140007690`, phone binary SHA-256 `f25a9016…6855`):
  `ldr w9, [x9, w8 uxtw]` at +0x76B8, with `x9 = ctx+0x440` (mapped SMMU base) and `w8 = ctx[0x2C] << 12`. This is a **read of
  the first register (SCTLR) of context bank N**. The code then ORs in bit 2 and writes it back, i.e. it enables the context. The
  SError is reported on the next instruction (+0x76BC), so this read aborted.

## 3. What it proves `[V]`

- **The camera core `OnInitialize` succeeded.** `AcquireFilterResources` calls `ActivateVcm` only when `OnInitialize` returned
  success (`if (-1 < status)`). In v0.4.11 it stopped at "OnInitialize() failed" (chromatix). So the W10M chromatix tables
  were accepted, and camera init completed on WOA for the first time.
- `ActivateVcm` order: `VcmManager::ActivateIspClocks` (`FUN_1401f5d98`) opens the ISP interface and sends
  **0x232007** (`IOCTL_KMD_ISP_ACTIVATE_CLOCKS`). It proceeds only on success (otherwise it logs "Failed to turn on ISP clock!").
  It then calls `SetState(1)` on up to three SMMU interfaces obtained by `IRP_MN_QUERY_INTERFACE` in
  `VcmManager::AcquireInterface` (`FUN_1401f5318`; interface GUID `{36079AE4-78E8-452D-AF50-0CFF78B2F1CA}` or
  `{1C3FC0E8-0B11-4EE0-BE89-3E21420A865F}`, 0x140-byte interfaces). The third interface is used only when a type field == 0xCF.
- `qcsmmu8994` imports **no PoFx/power API**, only `MmMapIoSpace` and WDF. It never powers SMMU hardware itself.
- The camera SMMU is **MMU1** (`ACPI\QCOM2400\1`, 0xFDA44000/0xB000, IRQs 0x5E/0x60/0x61/0x62; `XPUE = 1`). VFE0 and AVS0
  depend on it, and it is running on the phone. The DSDT has **no PEP package for MMU1**. It sits in the VFE domain powered by
  `\_SB.VFE0` component 0, F-state 0: footswitch `VDD_CAMSS_VFE` plus `camss_vfe_vfe0`, `vfe_axi`, `top_ahb`, `vfe_ahb` and
  `camss_ahb` clocks. F-state 1 turns them all off.

## 4. Open question: why the context-bank read aborted

| Hypothesis | For | Against |
|---|---|---|
| `[H1]` VFE domain or clocks not on at that instant (PoFx activation async, or 0x232007 "clocks 0/2/3" not covering MMU1's needs) | MMU1 lives in VDD_CAMSS_VFE, and an SError is typical of an unclocked/collapsed block | AVS's 0x232007 returned success just before. Our own boot-time 0x232007 also holds the ISP clocks, and VFE/top/AHB clocks read ON in every earlier sample |
| `[H2]` Context bank N is secure/XPU-protected (`XPUE = 1`) | An XPU violation also surfaces as an external abort | Same DSDT and same TZ as W10M, where this path works `[H]` |
| `[H3]` WOA `qcsmmu8994` (DriverVer 1.0.1067, 2021) picks a different bank or sequence than the W10M stack | – | Not examined |

`[U]` The bank index (`ctx[0x2C]`) and the MMIO base are in kernel memory that the triage dump does not contain.

## 6. SMMU driver RE (2026-12-01) `[V]`

Separate Ghidra project `reverse-engineering/ghidra/smmu/Lumia950XL-SMMU` (the shared camera project is untouched).
Inputs are under `reverse-engineering/analysis/smmu-input/`: the phone's ARM64 `qcsmmu8994.sys` (1.0.1067, SHA-256 `f25a9016…6855`)
and the W10M ARM32 one (SHA-256 `b928072b…b521`). Exports are under `reports/ghidra/targeted/qcsmmu8994.arm64.phone/`.
New script `CameraDecompileContaining.java` decompiles the function that contains each crash-stack address.

- **Call path:** interface `SetState` `FUN_140012088` → `FUN_140011b00` → `FUN_140009618`, which takes a mutex, checks the device-context
  magic 0x1A2B3C4D/0xA1B2C3D4 and stores the on-state at `+0x610`. That calls **`FUN_14000af58`, the lazy global reprogramming
  of the SMMU on every enable**. No power API is used anywhere (the driver imports only `MmMapIoSpace` + WDF).
- **Secure vs direct:** `FUN_14000af58` calls `FUN_140002fc8` when `ctx+0x5E0 == 1`. That function sends WDF IOCTL 0x568004 to an
  I/O target at `ctx+0x5E8`, carrying `0x2000C02` (`[S, recalled]` TZ SCM service 0x0C / cmd 2 = IOMMU restore-secure-config).
  Otherwise it programs the SMMU directly.
- **`ctx+0x5E0` = 1** only if the **global XPUE** byte (`DAT_140018c00+0x1A`) is set **and** one of the instance's context
  descriptors (byte `+0x459`, one per bank) is flagged secure (`FUN_140001d14`).
  - `XPUE`/`PTCA`/`AGPA`/`VRTO` are global, taken from the first instance (`FUN_14000cce8`); a later mismatch is ignored.
  - All seven DSDT SMMUs return `XPUE = 1`.
  - The per-bank flags come from `CTXI` = `{count, flag…}`: MMU0 `{2,0,1}`, MMU3 `{3,0,0,1}`, MMU4 `{5,0,1,1,1,1}`, but
    **MMU1 `{3,0,0,0}`**.

  So for the camera SMMU the firmware selects the **direct path by design**, and the XPU explanation (H2) is effectively ruled out.
- **Register pages** (`OFFI` `{0,1,2,3,4,8}` → `ctx+0x24..+0x38`): GR0 = page 0, GR1 = 1, **page 2** (`ctx+0x2C`), pages 3 and 4,
  and context banks from page 8. MMU1 = 0xB000 = 8 + 3 pages.
- **The direct path on MSM8994:**
  - The variant comes from the SoC ID (`FUN_14000cae8`): 0xCF/0xFD → **5**.
  - Step 1: write the variant-5 table for the instance GUID into **page 2**. For MMU1 (`c00de5a5-e6e0-4dd7-b8c3-2b71ab6fca15`):
    `0x0=3, 0x4C=0xFFFFF, 0x60=0x1555, 0x514=0, 0x540=4, 0x56C=4, 0xAC=0x2400, 0x15C=0x8844, 0x20C=0x2400, 0x2BC=0x8812,
    0x314=0, 0x394=0, 0x414=0x12, 0x494=0x5A, 0x8..0x14=0`. `[S, recalled]` These match the Qualcomm IOMMU "BFB" registers.
  - Step 2: `FUN_140007690` reads page 2 +0x0, sets bit 2 and waits. `[S, recalled]` This is the `MICRO_MMU_CTRL` halt request,
    skipped only for variant 1. **The abort was raised at this read.** Because writes are posted, one of the table writes just
    before it may be the real culprit.
- **W10M comparison:** the W10M ARM32 `qcsmmu8994.sys` contains the **identical MMU1 GUID and variant-5 table** and evaluates the same
  `XPUE`/`CTXI`/`OFFI`/`S2CB` methods. On Windows 10 Mobile the same direct programming of MMU1 page 2 therefore ran fine. **The SMMU
  logic is not the difference; the hardware state at the moment of access is.**
- **ISP side:** the 0x232007 handler (`FUN_1400070c0`) calls `FUN_140008698` for components 0, 2 and 3. That helper is
  reference-counted, and only the 0→1 transition calls **`PoFxActivateComponent(handle, comp, 1)`** (blocking). Our driver takes
  that first reference at boot and holds it until D0Exit. So AVS's own activation only bumps the count and returns at once. The
  completion status is always success.

### Updated assessment

- `[H1']` (leading): at the instant of `ActivateVcm` the VFE domain (VDD_CAMSS_VFE / VFE AHB/AXI), or a clock that MMU1's register
  path needs, was not on, even though the component was "active". For example, the device may have left D0 while a reference was held, or the
  activation taken at boot no longer reflected the hardware state minutes later.
- The ISPIF (0xFDA0A000) was readable in every sample, but it sits behind `ispif_ahb`/`top_ahb`/`camss_ahb`, not behind the VFE domain.
  **MMU1 was never read by us**, so we do not know whether it is readable even with every sampled clock on.

## 7. ROOT CAUSE: the faulting SMMU is MMU6, which only the WOA AVS enables (2026-12-01) `[V]` + `[HW]`

- **v0.4.13 Camera run** `[HW]` (`testing/logs/crash-2026-11-30-v0413-camera/`):
  - The same freeze and reboot happened (Kernel-Power 41, 6008). The minidump came out 0 bytes.
  - The flushed records survived. The last AVS call was **seq 179, cmd 0x16, status 0, at 183.185 s**, with the sensor still open (`MuxHeld` 1, no close).
  - **At that call and the 12 before it, every VFE-domain item was on:** top_ahb, camss_ahb, vfe_ahb, vfe_axi and vfe0 on, `vfe_gdsc` powered.
  - So the VFE domain did **not** drop before the crash. H1' as stated (VFE domain off) is refuted.
- **Which `SetState` crashed** `[V]`: the crash return address `qccamavs8994+0x1f56b4` follows `blr x8` at 0x1401F56B0, the **third**
  call in `ActivateVcm` (interface at `+0x3E8`/`+0x408`). That call is made only when `VcmManager+0x28 == 0xCF` (MSM8994).
- **Which SMMU that is** `[V]`: `FUN_1401f52a8` acquires the interfaces by instance GUID:
  - slot `+0x30` = **MMU1** `c00de5a5…` (0xFDA44000, VFE);
  - slot `+0x208` = **MMU5** `bf8f998b…` (0xFDA84000);
  - slot `+0x3E0` = **MMU6** `ad65697c…` (**0xFD864000**), only for 0xCF.

  **The faulting SMMU was MMU6, not MMU1.** That matches v0.4.13 reading MMU1 fine.
- **W10M never touches MMU6** `[V]`: the W10M ARM32 `qccamavs8994.arm.sys` contains only the MMU1 and MMU5 GUIDs (MMU6: 0
  occurrences). The WOA ARM64 AVS (a newer build) adds MMU6 on MSM8994. That is the WOA-only difference behind the crash.
- **MMU6 power** (`[V]` DSDT, `[H]` identification):
  - MMU6 = 0xFD864000/0xB000, IRQs 0x15A/0x15D/0x15E/0x15F.
  - No device lists MMU6 in `_DEP`, and there is no PEP package for it.
  - VFE0's resources include 0xFD878000/0x7FF and IRQ 0x15C, next to MMU6's IRQs. `[H]` MMU6 is the **face-detection (FD) SMMU**.
  - VFE0 PEP component 0, F-state 0 does `FOOTSWITCH VDD_FD 1` and then `FOOTSWITCH VDD_FD 2`. 2 means disable elsewhere in the package
    (F1 uses it for VDD_CAMSS_VFE). So the firmware pulses the FD domain and **leaves it off**.
  - VFE0's PEP components are 0 = VFE0 + FD, 1 = VFE1, 2 = CPP (VDD_CAMSS_CPP, cpp/cpp_axi/cpp_ahb/micro_ahb clocks).
- **Conclusion:**
  - The WOA AVS reprograms an SMMU (MMU6, very likely FD) whose power domain this Lumia firmware keeps off, so the first MMU6 register access aborts.
  - W10M works because its AVS never enables MMU6.
  - Our driver and the earlier chain (mux, ISPIF, chromatix) are not involved.

## 9. MMU6/FD RE (2026-12-01) `[V]`

- **The firmware never clocks FD.**
  - The only FD items in the DSDT and SSDT are the two `VDD_FD` footswitch entries in VFE0 component 0, F-state 0: on (1), then off (2).
  - The PEP clock set used by camera devices has 40 `camss_*` clocks (VFE, CPP, JPEG, CSI, CCI, MCLK, micro-AHB) and **no `camss_fd_*` clock**.
  - On this Lumia firmware the FD block, and with it MMU6, is never powered for use. That is consistent with the W10M stack never touching FD.
- **AVS cannot be told to skip MMU6.**
  - The type comes from the VcmManager constructor `FUN_14001c7c8`: `+0x28 = DAT_1401bcbc0`, filled by `FUN_14001ca20`.
  - `FUN_14001ca20` maps **TLMM 0xFD510000 + 0x2028** (hardware revision; part number = bits [27:12]) and **0xFD480000 + 0x28000** (SoC version) and looks the part number up in a built-in table.
  - On this phone the result is always 0xCF, so MMU6 is always used. There is no registry or ACPI switch.
- **Failing or disabling MMU6 would not help.**
  - In `FUN_1401f52a8` the third `AcquireInterface` result is ignored.
  - A failed `IRP_MN_QUERY_INTERFACE` inside `AcquireInterface` clears **all three** slots.
  - `VcmManager::Initialize` (`FUN_1401f5050`) then calls the slot function pointers (`+0x60`, `+0x238`, `+0x410` = `SmmuGetContextBankConfig`), and `ActivateVcm` calls `+0x408`.
  - With an empty or failed MMU6 slot that is a NULL call, i.e. another crash. Disabling `ACPI\QCOM2400\6` is therefore not a fix.
- **What MMU6 needs** `[S, recalled; to be verified on hardware]`: Linux `mmcc-msm8994.c` places `fd_gdsc` GDSCR at 0x3B64, `fd_core_clk` 0x3B68,
  `fd_core_uar_clk` 0x3B6C, `fd_axi_clk` 0x3B70, `fd_ahb_clk` 0x3B74 (branch CBCRs) and `fd_core_clk_src` CMD_RCGR at 0x3B00. These are
  page offsets 0xB64–0xB74 of the MMCC page 0xFD8C3000 that we already map and read, and **none of them has been read yet**.
  `VDD_FD` in the PEP package `[H]` = `fd_gdsc`.

### Fix path

1. **v0.4.14, read-only:**
   - Add `fd_gdsc` (0xB64) and `fd_core`/`fd_core_uar`/`fd_axi`/`fd_ahb` (0xB68–0xB74) to the boot baseline and to the per-AVS-call snapshot.
   - Validate that they read like a GDSCR and CBCRs (CBCR: bit 31 CLK_OFF, bit 0 enable; GDSCR: bit 31 PWR_ON, bit 0 SW_COLLAPSE).
   - Prediction: `fd_gdsc` collapsed and the FD clocks off at boot and at every AVS call.
2. **v0.4.15, write (approval):**
   - At our sensor open (cmd 0x00, before AVS's `ActivateVcm`), un-collapse `fd_gdsc` and wait for PWR_ON, then set CLK_ENABLE on `fd_ahb` and `fd_axi` (and `fd_core` if needed).
   - Restore the originals at close and in D0Exit, as in the v0.4.9 CSI1 test.
   - Risk: PEP transitions of VFE0 component 0 also drive `VDD_FD`. Our boot-time ISP activation holds that component active, so no re-entry is expected during a session.

## 10. v0.4.14 read-only FD check `[HW]` (2026-12-01)

| Register (MMCC) | Raw | Meaning |
|---|---|---|
| `fd_gdsc` 0x3B64 | 0x00282001 | GDSCR (same 0x282000 config fields as `vfe_gdsc` 0xA0282000): **PWR_ON = 0, SW_COLLAPSE = 1 → collapsed** |
| `fd_core` 0x3B68 | 0x80000FF0 | CBCR, CLK_OFF, EN = 0 |
| `fd_core_uar` 0x3B6C | 0x80000FF0 | CBCR, CLK_OFF, EN = 0 |
| `fd_axi` 0x3B70 | 0x80000FF0 | CBCR, CLK_OFF, EN = 0 |
| `fd_ahb` 0x3B74 | 0x80008000 | CBCR, CLK_OFF, EN = 0 |
| FD RCG CMD 0x3B00 | 0x80000000 | ROOT_OFF |

Identical at the boot baseline and at all 7 AVS detection calls. The VFE domain was on throughout. **MMU6's FD power domain is collapsed and
unclocked, which confirms the root cause.** The register shape validates the recalled offsets.

**Proposed v0.4.15 fix (hardware write, approval needed):**
- At the first AVS sensor open (cmd 0x00, before `ActivateVcm`), clear `fd_gdsc` SW_COLLAPSE and poll PWR_ON (bounded).
- Then set CLK_ENABLE on `fd_ahb`, `fd_axi`, `fd_core` and `fd_core_uar`, and confirm CLK_OFF clears.
- Record every before/after value.
- **Leave FD powered until reboot.** Restoring it at close or D0Exit could collapse the domain while the SMMU driver still has MMU6 enabled, and a later MMU6 access, such as `SetState(0)` or a TLB invalidate, would then abort.
- The probe is one-shot armed, so the next normal boot starts with FD off again.

## 11. FIXED by v0.4.15 `[HW]` (2026-12-01)

- At the first AVS sensor open the driver un-collapsed `fd_gdsc` (0x00282001 → 0xA0282000, PWR_ON after 1 ms) and enabled `fd_ahb`/`fd_axi`/`fd_core`/`fd_core_uar`
  (all running).
- The Camera app then ran three attempts with **no crash**. `VcmManager::ActivateVcm` succeeded in each (MMU6 now reachable), and the preview pin reached
  ACQUIRE → PAUSE. `DeactivateVcm` was clean.
- Init now stops at `StartVideo`/`OnConfigureVideo` (sensor video configuration, our canned 0x14). See `DEVELOPMENT_TRACKER.md`.

## 8. Next steps (after the root cause)

1. **Confirm the FD domain state, read-only:**
   - Add the FD GDSC and FD clock CBCRs to the sampled MMCC set. Offsets are `[S]` Linux mmcc-msm8994; they must read as valid CBCR/GDSCR on hardware before being trusted.
   - Prediction: `fd_gdsc` not powered at boot and at every AVS call.
2. **Fix candidate (hardware write, approval needed):** before AVS's `ActivateVcm` (at our sensor open, cmd 0x00), power the FD
   domain (enable the FD GDSC, then the FD AHB/core clocks), and restore at close/D0Exit, in the style of the v0.4.9 CSI1 test.
   That makes MMU6's registers reachable.
3. **Alternatives to examine first (RE, no risk):**
   - where `VcmManager+0x28` (the 0xCF type) comes from;
   - whether the AVS has a supported switch that skips MMU6;
   - what the ARM64 AVS expects MMU6/FD to be used for.

## 5. Next steps

1. **RE: done** (section 6). It ruled out XPU and SMMU-logic differences and narrowed the cause to the hardware state at the access.
   **Proposed v0.4.13 diagnostic (needs approval; phone changes):**
   - **Boot-time read-only MMU1 probe** on the armed boot. Read MMU1 GR0 `IDR0` (0xFDA44020) and page 2 +0x0 (0xFDA46000) once, only
     when `top_ahb`, `camss_ahb`, `vfe_ahb` and `vfe_axi` are CLK_OFF-clear and `vfe_gdsc` is powered.
     - Reads OK: MMU1 is accessible with the VFE domain on, so the crash came from that domain or clock being off at `ActivateVcm` time.
     - Abort: something beyond these clocks gates MMU1. The probe is one-shot, so the phone reboots clean.
   - **VFE-domain samples that survive a crash:** the existing per-sample MMCC read plus a sample on every AVS call, with `ZwFlushKey`
     after every flush. The last sample before the next crash then shows the VFE state milliseconds before `ActivateVcm`.
   **v0.4.13 BUILT 2026-12-01** with exactly the probe above, plus flushed telemetry (see `DEVELOPMENT_TRACKER.md`).
   **Result `[HW]`, 2026-12-01:** stage 3, both reads returned, clean boot. IDR0 = 0x78034404 (valid SMMUv2: SMS, S1/S2/NTS,
   4 SMR groups). Page 2 +0x0 = 0x8. Gate: all four VFE-domain clocks on, `vfe_gdsc` powered. **MMU1, page 2 included, is
   readable with the VFE domain on.** H1' (domain/clock off at `ActivateVcm`) is now the leading explanation. The alternative is a
   refused page-2 table write.
2. **Make the next crash readable (phone changes; each needs approval):**
   - **Driver side:** `ZwFlushKey` after every telemetry flush, and an MMCC (VFE clock/GDSC) sample on every AVS call, so the last pre-crash state reaches disk.
   - **ETW:** `logman … -ft 1` (1 s flush timer).
   - **Phone dump setting:** `CrashDumpEnabled = 2` (kernel memory dump), so the SMMU context, our call log and the ETW buffers can be read from memory.
3. Do **not** re-arm the v0.4.12 probe for another Camera-app run until one of the above changes the outcome: it is expected to crash the same way.
