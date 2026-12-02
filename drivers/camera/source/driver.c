/*
 * Independent Lumia 950 XL camera driver - Stage 1 AVStream foundation.
 *
 * This stage provides WDM/AVStream device lifecycle handling and read-only
 * resource discovery. It does not expose a capture filter or access camera
 * hardware. Those features require verified sensor, ISP, power, and firmware
 * interfaces.
 */
#include "lumia_camera.h"

static const KSDEVICE_DISPATCH g_LumiaCameraDeviceDispatch = {
    LumiaCameraAddDevice,       /* Add */
    LumiaCameraStartDevice,     /* Start */
    NULL,                       /* PostStart */
    NULL,                       /* QueryStop */
    NULL,                       /* CancelStop */
    LumiaCameraStopDevice,      /* Stop */
    NULL,                       /* QueryRemove */
    NULL,                       /* CancelRemove */
    LumiaCameraRemoveDevice,    /* Remove */
    NULL,                       /* QueryCapabilities */
    LumiaCameraSurpriseRemoval, /* SurpriseRemoval */
    NULL,                       /* QueryPower */
    LumiaCameraSetPower,        /* SetPower */
    NULL                        /* QueryInterface */
};

/*
 * No capture filter is registered in Stage 1. Registering a nonfunctional
 * filter would make applications believe that image capture is available.
 */
static const KSDEVICE_DESCRIPTOR g_LumiaCameraDeviceDescriptor = {
    &g_LumiaCameraDeviceDispatch,
    0,
    NULL,
    KSDEVICE_DESCRIPTOR_VERSION_2,
    0
};

_Use_decl_annotations_
NTSTATUS
DriverEntry(
    PDRIVER_OBJECT DriverObject,
    PUNICODE_STRING RegistryPath
    )
{
    NTSTATUS status;

    PAGED_CODE();

    DbgPrintEx(
        DPFLTR_IHVDRIVER_ID,
        DPFLTR_INFO_LEVEL,
        LUMIA_CAMERA_LOG_PREFIX "DriverEntry (Stage 1; no capture filter)\n");

    status = KsInitializeDriver(
        DriverObject,
        RegistryPath,
        &g_LumiaCameraDeviceDescriptor);

    if (!NT_SUCCESS(status)) {
        DbgPrintEx(
            DPFLTR_IHVDRIVER_ID,
            DPFLTR_ERROR_LEVEL,
            LUMIA_CAMERA_LOG_PREFIX "KsInitializeDriver failed: 0x%08X\n",
            status);
    }

    return status;
}
