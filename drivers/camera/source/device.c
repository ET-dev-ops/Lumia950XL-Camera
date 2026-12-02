/* Device lifecycle and resource discovery for the Stage 1 AVStream driver. */
#include "lumia_camera.h"

static
void
LumiaCameraInspectResources(
    _Inout_ PLUMIA_CAMERA_DEVICE_CONTEXT Context,
    _In_opt_ PCM_RESOURCE_LIST ResourceList,
    _In_ BOOLEAN Translated
    )
{
    ULONG listIndex;

    if (ResourceList == NULL) {
        DbgPrintEx(
            DPFLTR_IHVDRIVER_ID,
            DPFLTR_WARNING_LEVEL,
            LUMIA_CAMERA_LOG_PREFIX "%s resource list is absent\n",
            Translated ? "Translated" : "Raw");
        return;
    }

    if (ResourceList->Count != 1) {
        DbgPrintEx(
            DPFLTR_IHVDRIVER_ID,
            DPFLTR_WARNING_LEVEL,
            LUMIA_CAMERA_LOG_PREFIX "%s resource list has unexpected count %lu\n",
            Translated ? "Translated" : "Raw",
            ResourceList->Count);
        return;
    }

    for (listIndex = 0;
         listIndex < ResourceList->List[0].PartialResourceList.Count;
         ++listIndex) {
        const CM_PARTIAL_RESOURCE_DESCRIPTOR *descriptor =
            &ResourceList->List[0].PartialResourceList.PartialDescriptors[listIndex];

        switch (descriptor->Type) {
        case CmResourceTypeMemory:
        case CmResourceTypeMemoryLarge:
            ++Context->MemoryResourceCount;
            DbgPrintEx(
                DPFLTR_IHVDRIVER_ID,
                DPFLTR_INFO_LEVEL,
                LUMIA_CAMERA_LOG_PREFIX "%s memory resource: start=0x%I64X length=0x%X (not mapped)\n",
                Translated ? "Translated" : "Raw",
                descriptor->u.Memory.Start.QuadPart,
                descriptor->u.Memory.Length);
            break;

        case CmResourceTypeInterrupt:
            ++Context->InterruptResourceCount;
            DbgPrintEx(
                DPFLTR_IHVDRIVER_ID,
                DPFLTR_INFO_LEVEL,
                LUMIA_CAMERA_LOG_PREFIX "%s interrupt resource: vector=%lu affinity=0x%IX\n",
                Translated ? "Translated" : "Raw",
                descriptor->u.Interrupt.Vector,
                descriptor->u.Interrupt.Affinity);
            break;

        case CmResourceTypeConnection:
            ++Context->ConnectionResourceCount;
            DbgPrintEx(
                DPFLTR_IHVDRIVER_ID,
                DPFLTR_INFO_LEVEL,
                LUMIA_CAMERA_LOG_PREFIX "%s connection resource: class=0x%X type=0x%X (not accessed)\n",
                Translated ? "Translated" : "Raw",
                descriptor->u.Connection.Class,
                descriptor->u.Connection.Type);
            break;

        default:
            DbgPrintEx(
                DPFLTR_IHVDRIVER_ID,
                DPFLTR_INFO_LEVEL,
                LUMIA_CAMERA_LOG_PREFIX "%s resource type=%u\n",
                Translated ? "Translated" : "Raw",
                descriptor->Type);
            break;
        }
    }
}

_Use_decl_annotations_
NTSTATUS
LumiaCameraAddDevice(
    PKSDEVICE Device
    )
{
    PLUMIA_CAMERA_DEVICE_CONTEXT context;

    PAGED_CODE();

    context = ExAllocatePoolZero(
        NonPagedPoolNx,
        sizeof(*context),
        LUMIA_CAMERA_POOL_TAG);
    if (context == NULL) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    context->CurrentPowerState = PowerDeviceD0;
    Device->Context = context;

    DbgPrintEx(
        DPFLTR_IHVDRIVER_ID,
        DPFLTR_INFO_LEVEL,
        LUMIA_CAMERA_LOG_PREFIX "AddDevice: FDO=%p PDO=%p\n",
        Device->FunctionalDeviceObject,
        Device->PhysicalDeviceObject);

    return STATUS_SUCCESS;
}

_Use_decl_annotations_
NTSTATUS
LumiaCameraStartDevice(
    PKSDEVICE Device,
    PIRP Irp,
    PCM_RESOURCE_LIST TranslatedResourceList,
    PCM_RESOURCE_LIST UntranslatedResourceList
    )
{
    PLUMIA_CAMERA_DEVICE_CONTEXT context;

    PAGED_CODE();
    UNREFERENCED_PARAMETER(Irp);

    context = Device->Context;
    if (context == NULL) {
        return STATUS_DEVICE_NOT_READY;
    }

    /* Only inspect descriptors. No resource is mapped or programmed. */
    LumiaCameraInspectResources(context, UntranslatedResourceList, FALSE);
    LumiaCameraInspectResources(context, TranslatedResourceList, TRUE);

    context->Started = TRUE;
    context->SurpriseRemoved = FALSE;

    DbgPrintEx(
        DPFLTR_IHVDRIVER_ID,
        DPFLTR_INFO_LEVEL,
        LUMIA_CAMERA_LOG_PREFIX
        "StartDevice complete: memory=%lu interrupt=%lu connection=%lu; capture unavailable\n",
        context->MemoryResourceCount,
        context->InterruptResourceCount,
        context->ConnectionResourceCount);

    return STATUS_SUCCESS;
}

_Use_decl_annotations_
void
LumiaCameraStopDevice(
    PKSDEVICE Device,
    PIRP Irp
    )
{
    PLUMIA_CAMERA_DEVICE_CONTEXT context = Device->Context;

    PAGED_CODE();
    UNREFERENCED_PARAMETER(Irp);

    if (context != NULL) {
        context->Started = FALSE;
    }

    DbgPrintEx(
        DPFLTR_IHVDRIVER_ID,
        DPFLTR_INFO_LEVEL,
        LUMIA_CAMERA_LOG_PREFIX "StopDevice\n");
}

_Use_decl_annotations_
void
LumiaCameraRemoveDevice(
    PKSDEVICE Device,
    PIRP Irp
    )
{
    PLUMIA_CAMERA_DEVICE_CONTEXT context = Device->Context;

    PAGED_CODE();
    UNREFERENCED_PARAMETER(Irp);

    Device->Context = NULL;
    if (context != NULL) {
        context->Started = FALSE;
        ExFreePoolWithTag(context, LUMIA_CAMERA_POOL_TAG);
    }

    DbgPrintEx(
        DPFLTR_IHVDRIVER_ID,
        DPFLTR_INFO_LEVEL,
        LUMIA_CAMERA_LOG_PREFIX "RemoveDevice\n");
}

_Use_decl_annotations_
void
LumiaCameraSurpriseRemoval(
    PKSDEVICE Device,
    PIRP Irp
    )
{
    PLUMIA_CAMERA_DEVICE_CONTEXT context = Device->Context;

    PAGED_CODE();
    UNREFERENCED_PARAMETER(Irp);

    if (context != NULL) {
        context->Started = FALSE;
        context->SurpriseRemoved = TRUE;
    }

    DbgPrintEx(
        DPFLTR_IHVDRIVER_ID,
        DPFLTR_WARNING_LEVEL,
        LUMIA_CAMERA_LOG_PREFIX "SurpriseRemoval\n");
}

_Use_decl_annotations_
void
LumiaCameraSetPower(
    PKSDEVICE Device,
    PIRP Irp,
    DEVICE_POWER_STATE To,
    DEVICE_POWER_STATE From
    )
{
    PLUMIA_CAMERA_DEVICE_CONTEXT context = Device->Context;

    PAGED_CODE();
    UNREFERENCED_PARAMETER(Irp);

    if (context != NULL) {
        context->CurrentPowerState = To;
        if (To != PowerDeviceD0) {
            context->Started = FALSE;
        }
    }

    /* Power rails and clocks are intentionally untouched until verified. */
    DbgPrintEx(
        DPFLTR_IHVDRIVER_ID,
        DPFLTR_INFO_LEVEL,
        LUMIA_CAMERA_LOG_PREFIX "SetPower: %d -> %d (state tracking only)\n",
        From,
        To);
}
