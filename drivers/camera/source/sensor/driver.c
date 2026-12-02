/* Driver entry, KMDF device creation, and conservative control handling. */
#include "lumia_sensor.h"

/*
 * Camera platform private-interface class.
 * Verified against qccamplatform8994.arm64.sys: the platform's own
 * IoGetDeviceInterfaces() uses this exact GUID (bytes at .rdata 0x14001b708:
 * 35 ce 73 8d cf 93 95 47 8d b9 40 bb e1 30 d8 59) and then sends internal
 * IOCTL 0x002326A7 to the opened target. The previous value transposed the
 * two bytes marked below (0x30,0xE1 -> 0xE1,0x30), so enumeration matched no
 * interface on the device (PlatformQueryFlags 0x80000001, OBJECT_PATH_NOT_FOUND).
 */
static const GUID GUID_LUMIA_CAMERA_PLATFORM =
    { 0x8D73CE35, 0x93CF, 0x4795, { 0x8D, 0xB9, 0x40, 0xBB, 0xE1, 0x30, 0xD8, 0x59 } };
/*
 * Rear sensor interface class, VERIFIED (v0.4.0) in two binaries:
 *  - AVStream device table (qccamavs8994.arm64 0x14016DD68, kind 2 = sensor):
 *    c5 e1 34 5e bc c5 7f 4c b6 fc e2 44 3e 45 be 67
 *  - original rear driver DeviceAdd (qccamrearsensor_primarySMIApp8994 DAT_0043c8d0),
 *    passed to WdfDeviceCreateDeviceInterface.
 * Builds <= v0.3.0 carried a scrambled tail (...E2,0x44,0x67,0xBE,0x45,0x3E) and a front
 * GUID with a scrambled tail plus an unverified "tertiary" GUID; none matched anything,
 * which is why AVStream never opened them. The front/iris drivers share
 * {F27170B8-7B88-4F4A-B505-1D065616AADC}; they expose no interface in this build.
 */
static const GUID GUID_LUMIA_SENSOR_REAR =
    { 0x5E34E1C5, 0xC5BC, 0x4C7F, { 0xB6, 0xFC, 0xE2, 0x44, 0x3E, 0x45, 0xBE, 0x67 } };

const GUID *LumiaSensorPlatformGuid = &GUID_LUMIA_CAMERA_PLATFORM;

_Use_decl_annotations_
NTSTATUS
DriverEntry(
    PDRIVER_OBJECT DriverObject,
    PUNICODE_STRING RegistryPath
    )
{
    WDF_DRIVER_CONFIG config;
    NTSTATUS status;

    PAGED_CODE();
    WDF_DRIVER_CONFIG_INIT(&config, LumiaSensorEvtDeviceAdd);

    LUMIA_SENSOR_LOG(DPFLTR_INFO_LEVEL, "DriverEntry; read-only SMIA detection, no capture\n");
    status = WdfDriverCreate(DriverObject, RegistryPath, NULL, &config, NULL);
    if (!NT_SUCCESS(status)) {
        LUMIA_SENSOR_LOG(DPFLTR_ERROR_LEVEL, "WdfDriverCreate failed: 0x%08X\n", status);
    }
    return status;
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorEvtDeviceAdd(
    WDFDRIVER Driver,
    PWDFDEVICE_INIT DeviceInit
    )
{
    WDFDEVICE device;
    WDF_OBJECT_ATTRIBUTES attributes;
    WDF_PNPPOWER_EVENT_CALLBACKS pnpCallbacks;
    WDF_IO_QUEUE_CONFIG queueConfig;
    PLUMIA_SENSOR_DEVICE_CONTEXT context;
    NTSTATUS status;

    PAGED_CODE();
    UNREFERENCED_PARAMETER(Driver);

    WDF_PNPPOWER_EVENT_CALLBACKS_INIT(&pnpCallbacks);
    pnpCallbacks.EvtDevicePrepareHardware = LumiaSensorEvtPrepareHardware;
    pnpCallbacks.EvtDeviceReleaseHardware = LumiaSensorEvtReleaseHardware;
    pnpCallbacks.EvtDeviceD0Entry = LumiaSensorEvtD0Entry;
    pnpCallbacks.EvtDeviceD0Exit = LumiaSensorEvtD0Exit;
    WdfDeviceInitSetPnpPowerEventCallbacks(DeviceInit, &pnpCallbacks);

    WDF_OBJECT_ATTRIBUTES_INIT_CONTEXT_TYPE(&attributes, LUMIA_SENSOR_DEVICE_CONTEXT);
    status = WdfDeviceCreate(&DeviceInit, &attributes, &device);
    if (!NT_SUCCESS(status)) {
        LUMIA_SENSOR_LOG(DPFLTR_ERROR_LEVEL, "WdfDeviceCreate failed: 0x%08X\n", status);
        return status;
    }

    context = LumiaSensorGetContext(device);
    RtlZeroMemory(context, sizeof(*context));
    context->Device = device;
    context->Role = LumiaSensorGetRole(device);

    switch (context->Role) {
    case LumiaSensorRear:
        context->SensorInterfaceGuid = &GUID_LUMIA_SENSOR_REAR;
        status = LumiaAvsProbeInitialize(context);
        if (!NT_SUCCESS(status)) {
            LUMIA_SENSOR_LOG(DPFLTR_ERROR_LEVEL, "AVS probe init failed: 0x%08X\n", status);
            return status;
        }
        break;
    case LumiaSensorFront:
    case LumiaSensorTertiary:
        context->SensorInterfaceGuid = NULL;   /* no AVStream interface in this build */
        break;
    default:
        LUMIA_SENSOR_LOG(DPFLTR_ERROR_LEVEL, "No supported camera hardware ID found\n");
        return STATUS_NOT_SUPPORTED;
    }

    WDF_IO_QUEUE_CONFIG_INIT_DEFAULT_QUEUE(
        &queueConfig,
        WdfIoQueueDispatchSequential);
    queueConfig.EvtIoInternalDeviceControl = LumiaSensorEvtInternalIoControl;
    status = WdfIoQueueCreate(device, &queueConfig, NULL, NULL);
    if (!NT_SUCCESS(status)) {
        LUMIA_SENSOR_LOG(DPFLTR_ERROR_LEVEL, "WdfIoQueueCreate failed: 0x%08X\n", status);
        return status;
    }

    if (context->SensorInterfaceGuid != NULL) {
        status = WdfDeviceCreateDeviceInterface(
            device,
            context->SensorInterfaceGuid,
            NULL);
        if (!NT_SUCCESS(status)) {
            LUMIA_SENSOR_LOG(DPFLTR_ERROR_LEVEL, "CreateDeviceInterface failed: 0x%08X\n", status);
            return status;
        }

        /* Disabled until D0Entry consumes a one-shot AvsProbeArmed flag. */
        context->InterfaceCreated = TRUE;
        WdfDeviceSetDeviceInterfaceState(
            device,
            context->SensorInterfaceGuid,
            NULL,
            FALSE);
    }

    LUMIA_SENSOR_LOG(
        DPFLTR_INFO_LEVEL,
        "AddDevice: role=%d; sensor interface initially disabled\n",
        context->Role);
    return STATUS_SUCCESS;
}

_Use_decl_annotations_
VOID
LumiaSensorEvtInternalIoControl(
    WDFQUEUE Queue,
    WDFREQUEST Request,
    size_t OutputBufferLength,
    size_t InputBufferLength,
    ULONG IoControlCode
    )
{
    NTSTATUS status = STATUS_NOT_IMPLEMENTED;
    PLUMIA_SENSOR_DEVICE_CONTEXT context = LumiaSensorGetContext(WdfIoQueueGetDevice(Queue));

    UNREFERENCED_PARAMETER(InputBufferLength);

    /*
     * v0.4.0: GETFNTABLE (function 0x9AA) is answered only by the armed rear probe,
     * with the layout verified against the ARM64 caller (8-byte handle pointer).
     */
    if (LumiaAvsProbeHandleIoctl(context, Request, OutputBufferLength, IoControlCode)) {
        return;
    }

    LUMIA_SENSOR_LOG(
        DPFLTR_WARNING_LEVEL,
        "Rejecting internal IOCTL 0x%08X; private response ABI not implemented\n",
        IoControlCode);
    WdfRequestComplete(Request, status);
}
