/*
 * v0.4.11 CSI clock-mux configuration at AVS sensor open/close, mirroring the Windows 10
 * Mobile rear sensor (reverse-engineering/reports/CSI_CLOCK_MUX_CONFIG.md).
 *
 * Evidence:
 *  [V W10M qccamrearsensor_primarySMIApp8994.arm.sys]
 *     open  (cmd 0x00, FUN_00402e0c): Invoke 0x23201B, then SensorDeviceActivate FUN_0041c954
 *           = Invoke 0x232027 {ULONG csid 0, ULONG mask 0} (8 bytes), before the camera core's
 *           VFE::Initialize runs the ISPIF reset.
 *     close (cmd 0x01, FUN_00402f60): SensorDeviceDeactivate FUN_0041caac = Invoke 0x23202B
 *           {ULONG 0} (4 bytes), then 0x23201F.
 *  [V ARM64 qccamplatform8994 FUN_140002260 / FUN_140009500 / FUN_1400093e8] 0x232027 with
 *     (byte)In[0] = 0 sets every CSI clock-mux select to CSID0 and every enable bit (CAMSS top
 *     +0x20..+0x47); 0x23202B with no other CSID owning a resource clears every enable bit.
 *     No lock and no wait in either handler.
 *  [HW v0.4.9 AvsLog] AVS issues every sensor command (0x00 and 0x01 included) at PASSIVE_LEVEL.
 *  [HW v0.4.4/v0.4.5 timing] AVS's first open precedes ISPIF_CMD_ID_RESET by ~45 ms; its close
 *     comes after the reset.
 *
 * This file writes no register: the platform driver performs the mux writes itself, the
 * same calls our detection sweep has issued on every boot since v0.2.x. The only reads are
 * the read-only mux snapshots (ispifprobe.c). Rear node, armed probe only.
 */
#include "lumia_sensor.h"

static
ULONG
LumiaCsiMuxNowMs(
    _In_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    LARGE_INTEGER now = KeQueryPerformanceCounter(NULL);

    if (Context->AvsPerfFrequency.QuadPart <= 0) {
        return 0;
    }
    return (ULONG)(((now.QuadPart - Context->AvsTimeBase.QuadPart) * 1000) /
                   Context->AvsPerfFrequency.QuadPart);
}

/* Caller holds MuxLock and MuxHeld is TRUE. W10M close order: release, then deactivate. */
static
VOID
LumiaCsiMuxSendRelease(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PAGED_CODE();

    Context->MuxReleaseStatus = (ULONG)LumiaSensorPlatformCommand(
        Context, LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_RELEASE, LUMIA_CSI_MUX_REAR_CSID, TRUE);
    Context->MuxDeactivateStatus = (ULONG)LumiaSensorPlatformCommand(
        Context, LUMIA_CAMERA_COMMAND_DEVICE_DEACTIVATE, 0, FALSE);
    Context->MuxHeld = FALSE;
}

_Use_decl_annotations_
NTSTATUS
LumiaCsiMuxInitialize(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    WDF_OBJECT_ATTRIBUTES attributes;

    PAGED_CODE();

    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    attributes.ParentObject = Context->Device;
    return WdfWaitLockCreate(&attributes, &Context->MuxLock);
}

_Use_decl_annotations_
VOID
LumiaCsiMuxOnOpen(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    BOOLEAN first;

    if (KeGetCurrentIrql() != PASSIVE_LEVEL || Context->MuxLock == NULL) {
        ++Context->MuxSkipped;      /* diagnostic only; not expected (AVS calls at PASSIVE) */
        return;
    }
    if (Context->Role != LumiaSensorRear || !Context->AvsProbeActive) {
        return;
    }

    WdfWaitLockAcquire(Context->MuxLock, NULL);
    if (Context->MuxShutdown || !Context->PlatformReady) {
        ++Context->MuxSkipped;
    } else if (Context->MuxHeld) {
        ++Context->MuxOpenNested;   /* balanced like W10M: one config per open/close pair */
    } else {
        first = (Context->MuxOpenCount == 0);
        if (first) {
            LumiaCamssMuxSnapshot(Context, Context->MuxBeforeOpen);
        }
        Context->MuxActivateStatus = (ULONG)LumiaSensorPlatformCommand(
            Context, LUMIA_CAMERA_COMMAND_DEVICE_ACTIVATE, 0, FALSE);
        Context->MuxConfigStatus = (ULONG)LumiaSensorCsiClkMuxConfig(
            Context, LUMIA_CSI_MUX_REAR_CSID, LUMIA_CSI_MUX_OPEN_MASK);
        Context->MuxHeld = TRUE;
        ++Context->MuxOpenCount;
        Context->MuxOpenMs = LumiaCsiMuxNowMs(Context);
        if (first) {
            LumiaCamssMuxSnapshot(Context, Context->MuxAfterOpen);
        }
    }
    WdfWaitLockRelease(Context->MuxLock);
}

_Use_decl_annotations_
VOID
LumiaCsiMuxOnClose(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    if (KeGetCurrentIrql() != PASSIVE_LEVEL || Context->MuxLock == NULL) {
        ++Context->MuxSkipped;      /* diagnostic only; not expected (AVS calls at PASSIVE) */
        return;
    }
    if (Context->Role != LumiaSensorRear) {
        return;
    }

    WdfWaitLockAcquire(Context->MuxLock, NULL);
    if (!Context->MuxHeld) {
        ++Context->MuxCloseUnmatched;
    } else {
        LumiaCsiMuxSendRelease(Context);
        ++Context->MuxCloseCount;
        if (Context->MuxCloseCount == 1) {
            LumiaCamssMuxSnapshot(Context, Context->MuxAfterClose);
        }
    }
    WdfWaitLockRelease(Context->MuxLock);
}

_Use_decl_annotations_
VOID
LumiaCsiMuxRelease(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PAGED_CODE();

    if (Context->MuxLock == NULL) {    /* rear node only (driver.c) */
        return;
    }
    WdfWaitLockAcquire(Context->MuxLock, NULL);
    Context->MuxShutdown = TRUE;
    if (Context->MuxHeld) {
        LumiaCsiMuxSendRelease(Context);
    }
    WdfWaitLockRelease(Context->MuxLock);
}
