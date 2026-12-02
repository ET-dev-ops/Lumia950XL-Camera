# ISP global-mutex leak (bugcheck 0x1 APC_INDEX_MISMATCH): root cause

Date: 2026-12-02. Follows `VFE_PEP_FIX_SPEC.md` §10 (first armed test with the ACPI override).

Labels: `[V]` verified (binary, dump). `[HW]` observed on the phone. `[H]` hypothesis. `[S]` proposed change.

## 1. Summary

With the ACPI override, the PEP accepts VFE0 and the VFE bandwidth vote succeeds. `DAL_vfe_start` then continues, for the first time, into a **debug register dump that is broken in the WOA ARM64 ISP build**. The dump truncates the 64-bit VFE register pointer to 32 bits and dereferences it, which raises an access violation.

That happens while the ISP holds its global command mutex. An `__try/__except` inside `qccamavs8994` catches the exception and unwinds past the ISP's release. The frame-server thread then returns to user mode still owning a KMUTEX, so the kernel raises **0x1 APC_INDEX_MISMATCH**.

## 2. Evidence chain

| Step | Finding | Source |
|---|---|---|
| Crash | 0x1 at `nt!KiSystemServiceExit`, syscall 7 (`NtDeviceIoControlFile`), `svchost.exe` (frame server). `KernelApcDisable` = −1. | `analyze.txt` `[V]` |
| Leaked object | The thread's `MutantListHead` holds one KMUTEX, `0xffffbd8a80476b58`: `OwnerThread` = this thread, `ApcDisable` 1. | `analyze2/3.txt` `[V]` |
| Its owner | A 0x440-byte `qcv0` pool block (`qcv0` = ISP `WdfDriverCreate` `DriverPoolTag`, `FUN_140086000`). The vtable is `Wdf01000!FxIoQueue`; the context type is `qccamisp8994+0x51138` = `QUEUE_CONTEXT`. The mutex is at context+8 = the ISP global command mutex (`DAT_140072510`+8, acquired by `FUN_1400757a8` "ACQUIRE_GLOBAL_MUTEX"). | `analyze4.txt`, ISP decompile `[V]` |
| Normal paths balanced | `CameraLockPaths.java` (path-sensitive, resolves phi arguments, callee summaries) finds the only AVS entry `FUN_140005ff0` (the single function `GETFNTABLE` returns) and `FUN_1400050d8` lock-balanced on **every** return path. | `reports/ghidra/targeted/qccamisp8994.arm64.sys/mutexleak/lock-paths.txt` `[V]` |
| Exception | The thread's stack residue holds `nt!KiDispatchException`, `RtlDispatchException`, `RtlpExecuteHandlerForException`, `_C_specific_handler`, `RtlUnwindEx`, `_C_ExecuteExceptionFilter`, with `qccamavs8994+0x1eabbc/0x1eadc0` as the handler frames. | `stack-residue.txt` `[V]` |
| Faulting instruction | An exception record on the stack: `c0000005` at **`qccamisp8994+0x311a8`**. Another record says "Attempt to read from address **0000000080000400**". | `exr-search.txt`, `exr-decode.txt` `[V]` |
| Code | `qccamisp8994+0x31178` (`FUN_140031178`): `ldr x19,[x20,#0xC0]` (64-bit VFE register base) … `uxtw x8,w19` … **`ldr w4,[x8]`** in a loop from base to base+0xB90 that logs `"DUALISP VFE%d - 0x%x = 0x%x"`. Decompiled: `*(uint *)(uVar2 & 0xffffffff)`. | `mutexleak/140031178_FUN_140031178.c` `[V]` |
| Why now | `DAL_vfe_start` (`FUN_14007b048`) calls it at `0x14007b428` when the PIX interface is used (`bVar5`, path-mask bit 0x1). That is **after** the bandwidth request (`FUN_140032580`) succeeds and **before** `FUN_14002ebb8` writes 1 to VFE register +0x3A8. Before the override, VFE start failed at the bandwidth request and never got here. | `mutexleak/14007b048_*.c/.asm.txt` `[V]` |
| Other caller | `FUN_140081728` (warm-start snapshot capture) calls the same dump at `0x140081998`, also right after a successful bandwidth request. | `mutexleak/140081728_*.c` `[V]` |

On W10M (ARM32) the cast was harmless because pointers are 32-bit; this is an ARM64 porting bug in the WOA ISP build. The faulting address is a user-mode VA in the calling process (the low half of the mapped register address). It is normally unmapped, so the read faults.

## 3. Other findings

- **Truncated-pointer scan** (`reverse-engineering/tools/acpi-pep/a64trunc.py`, heuristic):
  - flagged 3 sites: `0x1400311a8` (the dump, **true positive**), `0x14002e0f4` (`FUN_14002e0d0`) and `0x140018fc8` (`FUN_140018570`);
  - the last two are **false positives**, because the register is reloaded as a full 64-bit pointer before use;
  - this covers only that pattern, not every possible ARM64 porting bug.
- **Lock-path checker, worker-thread paths:** `FUN_140002328` (WNR denoise/buffer step) and `FUN_1400036e8` (`OnIspNotification`) each have paths that return with the global mutex still held (+1).
  - They run on the ISP's own system worker thread (`FUN_140075868`, started by `FUN_1400759c0`), not on the frame-server thread, so they are **not** this crash.
  - If real, they would show up later as a deadlock (the next command blocks in `ACQUIRE_GLOBAL_MUTEX`) or a held-mutex bugcheck when the worker exits. `FUN_1400036e8` hit the checker's state limit, so it needs manual review if it becomes relevant. `[H]`

## 4. Fix options `[S]` (none applied)

| Option | Change | Notes |
|---|---|---|
| **A. Neutralise the debug dump (recommended)** | `qccamisp8994.arm64.sys` file offset **0x30578** (VA 0x140031178): `f3 53 be a9` (`stp x19,x20,[sp,#-0x20]!`) → **`c0 03 5f d6` (`ret`)**. One 4-byte change covers both callers. | The function is a void logging loop; reading VFE registers to log them has no functional role. |
| B. NOP both calls | `0x67a28` (`bl`, `54 d7 fe 97`) and `0x6df98` (`bl`, `f8 bd fe 97`) → `1f 20 03 d5` (`nop`). | Same effect, but two changes. |
| C. Repair the loop | Make it use the 64-bit base. | More bytes changed, no benefit. |

**What A involves:**
- Source binary: SHA-256 `22E94641…0C14FAB4` (WOA.Deployer `HARDWARE.CAMERA.MMO_8994`, identical to the phone's DriverStore copy).
- It has no embedded Authenticode signature (empty security directory) and is catalog-signed. The patched file needs:
  - the PE checksum recomputed;
  - a new catalog (`Inf2Cat` on the unchanged ISP INF with a bumped DriverVer), signed with the workspace test certificate (test signing is on);
  - installation over the existing ISP driver. **This replaces a system driver and needs explicit approval.**
- The patched binary is a modified Qualcomm file and must not be redistributed.

**Expected effect:**
- The armed test gets past `DAL_vfe_start`'s dump, and `FUN_14002ebb8` starts the VFE.
- The VFE will then wait for frames that our sensor driver does not produce yet (no sensor streaming), so the next failure is likely a start/SOF timeout or a later error path. `[H]`
- Any later exception while the ISP holds its mutex would leak it the same way. The same crash signature would then point at a new fault, findable the same way: search the dump for exception records.

## 5. Reproducing the analysis

- **Dump commands** (kd command files in `testing/logs/crash-2026-12-02-acpi-override/`): `pep-walk.kd`, `exr-search.kd`, `exr-decode.kd`, plus `kd -z MEMORY.DMP -c "!thread @$thread; dt nt!_KTHREAD @$thread MutantListHead; dt nt!_KMUTANT <addr>; !pool <addr> 2; dps <block>"`.
- **Ghidra (read-only):**

  ```
  CameraLockPaths.java OUT 0x1400757a8 0x140072510
  CameraDecompileContaining.java OUT 0x14007b428 0x140081998
  CameraDefineDecompile.java OUT 0x140031178
  ```

## 6. Build status (2026-12-02): option A built and test-signed on the PC, not deployed

- **Build:** `drivers/camera/build-isp-patch.ps1` → `drivers/camera/tools/gen_isp_patch.py`, then stampinf, Inf2Cat (10_GE_ARM64), signtool (workspace test certificate), `drivers/camera/tests/verify_isp_patch.py`.
- **Generator asserts:**
  - the source `.sys` and `.inf` hashes;
  - the SHA-256 of the dump function's 0x70 bytes;
  - the prologue and the faulting `ldr w4,[x8]`;
  - that both call sites BL the function;
  - that the source PE checksum verifies with its algorithm;
  - that there is no embedded signature in the source.
- **Output:** `drivers/camera/build/isp-patch/package/` (modified Qualcomm binary: test use only, never redistribute).
  - `arm64/qccamisp8994.sys`: SHA-256 `FAB7496CC2BB242EC9D68CDEDA3F267D43CEB47E21ECE17777B511850FD81D5E` (signed). The unsigned patch is `E388C769…3A008`.
  - Against the original only 6 bytes differ: `0x30578–0x3057B` (`f3 53 be a9` → `c0 03 5f d6`) and the PE checksum (`0x0007C251` → `0x00079EBF`, valid).
  - Signing only appended a 1,632-byte certificate table and updated the security directory and checksum (`0x00074EFD`, valid).
  - `qccamisp8994.inf`: the original, except `DriverVer = 12/01/2026,1.0.1067.1`. A 12/02 date was rejected by Inf2Cat as "postdated" against UTC.
  - `qccamisp8994.arm64.cat`: new. `signtool verify /pa /c` reports "File is signed in catalog"; the chain stops at the untrusted test root on the PC, which is expected.
  - Also staged: `Lumia950XLCamera-Test.cer`, `manifest.json`, `Check-IspPatch.ps1` (read-only), `Install-IspPatch.ps1`, `Rollback-IspPatch.ps1`, and a README with offline recovery. All scripts parse in Windows PowerShell 5.1.
- **Install plan (needs approval):**
  - copy to `C:\Data\Lumia950XLSensor-Stage2\isp-patch`;
  - `Check-IspPatch.ps1` (expect ORIGINAL);
  - `Install-IspPatch.ps1` (checks: original loaded, test certificate trusted, rollback record written; then `pnputil /add-driver` and `devcon updateni ACPI\QCOM2432`);
  - reboot, then `Check-IspPatch.ps1` (expect PATCHED);
  - armed camera test.

## 7. Deployed and tested (2026-12-02) `[HW]`

Evidence: `testing/logs/camtrace-2026-12-02-isp-patch/` (`camtrace-live25.etl` / `decoded-live25.txt`, `avs-probe-dump-isp-patch.log` / `decoded-probe25.txt`, `mediacapture-test-isp-patch.log`).

**Install:**
- Package staged (all files verified by SHA-256). `Check-IspPatch.ps1` reported ORIGINAL (`22E94641…`).
- `Install-IspPatch.ps1`: rollback record written; `pnputil` added `oem205.inf`; `devcon updateni` installed it on `ACPI\QCOM2432` (exit 1 = reboot required).
- After the reboot `Check-IspPatch.ps1` reports **PATCHED** (`FAB7496C…`, `qccamisp8994.inf_arm64_993d69ad05ab3d8f`). The ISP, sensor and AVStream devices are running. The ACPI override is still active. No new crash.

**Armed MediaCapture test: no crash.**
- `StartRecordToStreamAsync OK - recording`, then `recorded 0 bytes in 10 s`, `RESULT RECORDED-NO-DATA`.
- `VFE_BW transitioning to state a` with **no bandwidth failure**.
- VFE start continues: modules, bus and UB are programmed, AVS reports `VFE current state: 3`.
- AVS sends `VFE_CMD_ID_START_CAPTURE_ACK_REQUEST` (0x108). `VFE0: CameraWaitOnSignal() failed. Error code = 12` after about 2.0 s (timeout), so `OnStartVideo` fails with result 12 and `WPB_VIDEO` does not start.
- Clean teardown: VFE stop, then a **VFE interrupt** (`status0=0x80000000 status1=0x100`, reset IRQ), "VFE reset completed", queue resets, ISPIF `INTF_STOP`. **The VFE interrupt path works.**
- The probe shows a clean session: mux open 1 / close 1 / held 0; 525 AVS calls including the close.

**Sensor commands at RUN (probe log):**
- … `0x14`, `0x0E` (98.890 s) → **`0x02` (98.904 s, as VFE start begins)** → **`0x03` (100.915 s, right after the capture-ack timeout)** → `0x01` close (115.4 s).
- Our probe answers 0x02/0x03 with a canned OK and never streams the sensor, so no SOF reaches CAMIF and the capture-ack wait times out.

**Next blocker:** real sensor streaming on cmd 0x02 (start) and 0x03 (stop). This needs RE of the W10M sensor driver's 0x02/0x03 handlers: mode programming, stream on/off, and any CSIPHY/CSID platform calls. Reuse the existing v0.3.0 stream-test sequence only where it matches W10M evidence.
