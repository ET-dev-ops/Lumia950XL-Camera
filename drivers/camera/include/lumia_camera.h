/*
 * Independent Lumia 950 XL camera driver - Stage 1 foundation.
 *
 * This header deliberately contains no inferred register addresses or IOCTLs.
 * Hardware definitions may be added only after they are supported by binary,
 * firmware, or device-tree evidence.
 */
#pragma once

#include <wdm.h>
#include <windef.h>
#include <unknown.h>
#include <ks.h>

#define LUMIA_CAMERA_POOL_TAG 'CmuL'
#define LUMIA_CAMERA_LOG_PREFIX "Lumia950XLCamera: "

typedef struct _LUMIA_CAMERA_DEVICE_CONTEXT {
    BOOLEAN Started;
    BOOLEAN SurpriseRemoved;
    DEVICE_POWER_STATE CurrentPowerState;
    ULONG MemoryResourceCount;
    ULONG InterruptResourceCount;
    ULONG ConnectionResourceCount;
} LUMIA_CAMERA_DEVICE_CONTEXT, *PLUMIA_CAMERA_DEVICE_CONTEXT;

DRIVER_INITIALIZE DriverEntry;

_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaCameraAddDevice(
    _In_ PKSDEVICE Device
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaCameraStartDevice(
    _In_ PKSDEVICE Device,
    _In_ PIRP Irp,
    _In_opt_ PCM_RESOURCE_LIST TranslatedResourceList,
    _In_opt_ PCM_RESOURCE_LIST UntranslatedResourceList
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
void
LumiaCameraStopDevice(
    _In_ PKSDEVICE Device,
    _In_ PIRP Irp
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
void
LumiaCameraRemoveDevice(
    _In_ PKSDEVICE Device,
    _In_ PIRP Irp
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
void
LumiaCameraSurpriseRemoval(
    _In_ PKSDEVICE Device,
    _In_ PIRP Irp
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
void
LumiaCameraSetPower(
    _In_ PKSDEVICE Device,
    _In_ PIRP Irp,
    _In_ DEVICE_POWER_STATE To,
    _In_ DEVICE_POWER_STATE From
    );
