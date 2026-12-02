/*
 * v0.4.3 ISP clock activation test (rear node, AVS probe armed only).
 *
 * Evidence (see CAMERA_ROADMAP.md, reverse-engineering/reports/AVS_VFE_INIT_REQUIREMENTS.md):
 *  [HW] AVStream OnInitialize fails because qccamisp8994's ISPIF_CMD_ID_RESET times out
 *       waiting for the ISPIF reset-done signal (CameraWaitOnSignal 0xC).
 *  [HW] Holding the camera-platform power (v0.4.2) did not change that.
 *  [V]  qccamisp8994 FUN_1400070c0: internal IOCTL 0x232007 = IOCTL_KMD_ISP_ACTIVATE_CLOCKS
 *       -> PoFx DeviceActivate of ISP components 0 (VFE0), 2 (CPP), 3 (FD);
 *       0x23200B = IOCTL_KMD_ISP_DEACTIVATE_CLOCKS (same components, ref-counted).
 *       The handler needs only a file object of the ISP device; no buffers.
 *  [V]  qccamavs8994 VcmManager::ActivateIspClocks (FUN_1401f5d98) sends exactly this
 *       request (IoBuildDeviceIoControlRequest, internal, no buffers), but only AFTER
 *       OnInitialize succeeded - i.e. after the ISPIF reset.
 *  [H]  Hypothesis under test: the ISPIF reset needs the VFE0 component active.
 *
 * We open the ISP's "NonExclusive" interface, whose FileCreate only counts the open
 * (it does not create a session), and send the same request once, earlier.
 */
#include "lumia_sensor.h"

/* qccamisp8994 "NonExclusive" interface {10421065-B92D-4993-8FD7-9A98AADCF996}
 * (rdata 0x1400433F0 bytes 65 10 42 10 2d b9 93 49 8f d7 9a 98 aa dc f9 96, verified). */
static const GUID LumiaIspNonExclusiveGuid =
    { 0x10421065, 0xB92D, 0x4993, { 0x8F, 0xD7, 0x9A, 0x98, 0xAA, 0xDC, 0xF9, 0x96 } };

static
NTSTATUS
LumiaIspSendClockIoctl(
    _In_ WDFIOTARGET Target,
    _In_ ULONG IoControlCode
    )
{
    WDF_REQUEST_SEND_OPTIONS options;

    WDF_REQUEST_SEND_OPTIONS_INIT(&options, WDF_REQUEST_SEND_OPTION_TIMEOUT);
    WDF_REQUEST_SEND_OPTIONS_SET_TIMEOUT(&options, WDF_REL_TIMEOUT_IN_SEC(2));
    return WdfIoTargetSendInternalIoctlSynchronously(
        Target, NULL, IoControlCode, NULL, NULL, &options, NULL);
}

_Use_decl_annotations_
VOID
LumiaIspClockActivate(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    ULONG Trigger
    )
{
    PWSTR links = NULL;
    UNICODE_STRING linkName;
    WDF_IO_TARGET_OPEN_PARAMS openParams;
    NTSTATUS status;

    if (KeGetCurrentIrql() != PASSIVE_LEVEL) {
        return;     /* retried from the next PASSIVE caller */
    }
    if (Context->Role != LumiaSensorRear || !Context->AvsProbeActive) {
        return;
    }
    {
        BOOLEAN already;
        WdfSpinLockAcquire(Context->AvsLock);
        already = Context->IspClockAttempted != 0;
        Context->IspClockAttempted = 1;
        WdfSpinLockRelease(Context->AvsLock);
        if (already) {
            return; /* one attempt per D0 */
        }
    }

    Context->IspClockTrigger = Trigger;
    if (Context->AvsPerfFrequency.QuadPart > 0) {
        LARGE_INTEGER now = KeQueryPerformanceCounter(NULL);
        Context->IspClockMs = (ULONG)(((now.QuadPart - Context->AvsTimeBase.QuadPart) * 1000) /
                                      Context->AvsPerfFrequency.QuadPart);
    }

    Context->IspClockStage = 1;
    status = IoGetDeviceInterfaces(&LumiaIspNonExclusiveGuid, NULL, 0, &links);
    if (!NT_SUCCESS(status) || links == NULL || links[0] == L'\0') {
        if (NT_SUCCESS(status)) {
            status = STATUS_OBJECT_NAME_NOT_FOUND;
        }
        goto Exit;
    }
    RtlInitUnicodeString(&linkName, links);

    Context->IspClockStage = 2;
    status = WdfIoTargetCreate(Context->Device, WDF_NO_OBJECT_ATTRIBUTES, &Context->IspTarget);
    if (!NT_SUCCESS(status)) {
        Context->IspTarget = NULL;
        goto Exit;
    }

    Context->IspClockStage = 3;
    WDF_IO_TARGET_OPEN_PARAMS_INIT_OPEN_BY_NAME(
        &openParams, &linkName, GENERIC_READ | GENERIC_WRITE);
    status = WdfIoTargetOpen(Context->IspTarget, &openParams);
    if (!NT_SUCCESS(status)) {
        goto Exit;
    }

    Context->IspClockStage = 4;
    status = LumiaIspSendClockIoctl(Context->IspTarget, LUMIA_ISP_IOCTL_ACTIVATE_CLOCKS);
    if (NT_SUCCESS(status)) {
        Context->IspClockStage = 5;
        Context->IspClockActive = TRUE;
        LUMIA_SENSOR_LOG(DPFLTR_INFO_LEVEL, "ISP clocks activated (trigger %lu)\n", Trigger);
    }

Exit:
    Context->IspClockStatus = status;
    if (!Context->IspClockActive && Context->IspTarget != NULL) {
        WdfIoTargetClose(Context->IspTarget);
        WdfObjectDelete(Context->IspTarget);
        Context->IspTarget = NULL;
    }
    if (links != NULL) {
        ExFreePoolWithTag(links, 0);
    }
}

_Use_decl_annotations_
VOID
LumiaIspClockRelease(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PAGED_CODE();

    if (Context->IspClockActive && Context->IspTarget != NULL) {
        Context->IspClockReleaseStatus =
            LumiaIspSendClockIoctl(Context->IspTarget, LUMIA_ISP_IOCTL_DEACTIVATE_CLOCKS);
        Context->IspClockActive = FALSE;
    }
    if (Context->IspTarget != NULL) {
        WdfIoTargetClose(Context->IspTarget);
        WdfObjectDelete(Context->IspTarget);
        Context->IspTarget = NULL;
    }
    /* v0.4.4: AvsLock exists only on the rear node (driver.c); D0Exit runs on all three. */
    if (Context->AvsLock != NULL) {
        WdfSpinLockAcquire(Context->AvsLock);
        Context->IspClockAttempted = 0;
        WdfSpinLockRelease(Context->AvsLock);
    }
}
