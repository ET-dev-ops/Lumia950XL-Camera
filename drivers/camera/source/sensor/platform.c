/* Recovered Qualcomm platform private-interface and read-only CCI transport. */
#include "lumia_sensor.h"
#include <acpiioct.h>

extern const GUID *LumiaSensorPlatformGuid;

_Use_decl_annotations_
NTSTATUS
LumiaSensorForcePs0(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    ACPI_EVAL_INPUT_BUFFER_V1 input;
    UCHAR outBuffer[256];
    WDF_MEMORY_DESCRIPTOR inDesc;
    WDF_MEMORY_DESCRIPTOR outDesc;

    PAGED_CODE();

    /*
     * Evaluate this device's own ACPI _PS0 by sending IOCTL_ACPI_EVAL_METHOD down
     * our stack to acpi.sys. Per the DSDT, CAMS._PS0 writes a D0 power request to
     * \_SB.PEP0.FLD0 (the PEP), which brings up the camera device clocks (incl.
     * MCLK). This forces that request in case our WDF D0 transition does not.
     */
    RtlZeroMemory(&input, sizeof(input));
    input.Signature = ACPI_EVAL_INPUT_BUFFER_SIGNATURE;
    input.MethodName[0] = '_';
    input.MethodName[1] = 'P';
    input.MethodName[2] = 'S';
    input.MethodName[3] = '0';
    RtlZeroMemory(outBuffer, sizeof(outBuffer));

    WDF_MEMORY_DESCRIPTOR_INIT_BUFFER(&inDesc, &input, sizeof(input));
    WDF_MEMORY_DESCRIPTOR_INIT_BUFFER(&outDesc, outBuffer, sizeof(outBuffer));

    return WdfIoTargetSendIoctlSynchronously(
        WdfDeviceGetIoTarget(Context->Device),
        NULL,
        IOCTL_ACPI_EVAL_METHOD,
        &inDesc,
        &outDesc,
        NULL,
        NULL);
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorReadMclkRegisters(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PHYSICAL_ADDRESS physical;
    volatile ULONG *page;

    PAGED_CODE();

    /*
     * READ-ONLY probe. Map the MSM8994 MMCC page that holds the camss_mclk0
     * registers (documented offsets; see lumia_sensor.h) and read the CBCR +
     * RCG registers. No register is written. MmNonCached is required for device
     * memory. If the physical address is wrong or access-protected, MmMapIoSpace
     * returns a VA but the read could fault; the MMCC is non-secure (the PEP
     * programs it), so a read is expected to succeed and return the live values.
     */
    Context->MclkMapStatus = STATUS_UNSUCCESSFUL;
    Context->Mclk0Cbcr = 0xFFFFFFFF;
    Context->Mclk0CmdRcgr = 0xFFFFFFFF;
    Context->Mclk0CfgRcgr = 0xFFFFFFFF;

    physical.QuadPart = (LONGLONG)(LUMIA_MMCC_BASE_PA + LUMIA_MMCC_MCLK_PAGE_OFFSET);
    page = (volatile ULONG *)MmMapIoSpace(physical, LUMIA_MMCC_MAP_SIZE, MmNonCached);
    if (page == NULL) {
        Context->MclkMapStatus = STATUS_INSUFFICIENT_RESOURCES;
        LUMIA_SENSOR_LOG(DPFLTR_WARNING_LEVEL, "MmMapIoSpace(MMCC mclk page) failed\n");
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    Context->Mclk0CmdRcgr = page[LUMIA_MMCC_MCLK0_CMD_RCGR_OFF / sizeof(ULONG)];
    Context->Mclk0CfgRcgr = page[LUMIA_MMCC_MCLK0_CFG_RCGR_OFF / sizeof(ULONG)];
    Context->Mclk0Cbcr = page[LUMIA_MMCC_MCLK0_CBCR_OFF / sizeof(ULONG)];
    Context->CciClkCbcr = page[LUMIA_MMCC_CCI_CLK_CBCR_OFF / sizeof(ULONG)];
    Context->CciAhbCbcr = page[LUMIA_MMCC_CCI_AHB_CLK_CBCR_OFF / sizeof(ULONG)];

    MmUnmapIoSpace((PVOID)page, LUMIA_MMCC_MAP_SIZE);
    Context->MclkMapStatus = STATUS_SUCCESS;

    LUMIA_SENSOR_LOG(
        DPFLTR_INFO_LEVEL,
        "MMCC mclk0 CBCR=0x%08X (EN=%u OFF=%u); cci_clk CBCR=0x%08X (OFF=%u); cci_ahb CBCR=0x%08X (OFF=%u)\n",
        Context->Mclk0Cbcr,
        (Context->Mclk0Cbcr & LUMIA_MMCC_CBCR_ENABLE_BIT) ? 1u : 0u,
        (Context->Mclk0Cbcr & LUMIA_MMCC_CBCR_CLKOFF_BIT) ? 1u : 0u,
        Context->CciClkCbcr,
        (Context->CciClkCbcr & LUMIA_MMCC_CBCR_CLKOFF_BIT) ? 1u : 0u,
        Context->CciAhbCbcr,
        (Context->CciAhbCbcr & LUMIA_MMCC_CBCR_CLKOFF_BIT) ? 1u : 0u);
    return STATUS_SUCCESS;
}

/* GPIO13 (cam_mclk0), 17/18 (cci_i2c0), 19/20 (cci_i2c1), 21 (cci_timer0), then the
 * nine SoC GPIOs the camera platform owns (CAMP _CRS order 0x5C,0x5B,0x66,0x6A,0x68,
 * 0x69,0x0C,0x08; 0x15 = GPIO21 already listed). Order must match sensor.c names. */
const ULONG g_LumiaTlmmPins[LUMIA_TLMM_PIN_COUNT] = {
    13, 17, 18, 19, 20, 21, 92, 91, 102, 106, 104, 105, 12, 8
};

_Use_decl_annotations_
NTSTATUS
LumiaSensorReadTlmm(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PHYSICAL_ADDRESS physical;
    volatile ULONG *page;
    ULONG index;
    ULONG sample;
    ULONG ones13 = 0;
    ULONG ones17 = 0;
    ULONG ones18 = 0;

    PAGED_CODE();

    /*
     * READ-ONLY. GPIO_CFG/GPIO_IN_OUT reads have no side effects. The same range
     * is mapped (non-cached) by the inbox GPIO driver, so a non-secure read is
     * expected to succeed. Nothing is written through this mapping.
     */
    Context->TlmmMapStatus = STATUS_UNSUCCESSFUL;
    for (index = 0; index < LUMIA_TLMM_PIN_COUNT; ++index) {
        Context->TlmmCfg[index] = 0xFFFFFFFF;
        Context->TlmmIo[index] = 0xFFFFFFFF;
    }
    Context->Mclk13Ones = 0xFFFFFFFF;
    Context->Sda17Ones = 0xFFFFFFFF;
    Context->Scl18Ones = 0xFFFFFFFF;

    physical.QuadPart = (LONGLONG)(LUMIA_TLMM_BASE_PA + LUMIA_TLMM_CFG_PAGE_OFFSET);
    page = (volatile ULONG *)MmMapIoSpace(physical, LUMIA_TLMM_MAP_SIZE, MmNonCached);
    if (page == NULL) {
        Context->TlmmMapStatus = STATUS_INSUFFICIENT_RESOURCES;
        LUMIA_SENSOR_LOG(DPFLTR_WARNING_LEVEL, "MmMapIoSpace(TLMM cfg page) failed\n");
        return STATUS_INSUFFICIENT_RESOURCES;
    }

    for (index = 0; index < LUMIA_TLMM_PIN_COUNT; ++index) {
        ULONG offset = 0x10 * g_LumiaTlmmPins[index];
        Context->TlmmCfg[index] = page[offset / sizeof(ULONG)];
        Context->TlmmIo[index] = page[(offset + 4) / sizeof(ULONG)];
    }

    /*
     * Physical evidence: sample the pad input bits back-to-back. A 9.6 MHz MCLK on
     * GPIO13 should give a mix of 0s and 1s; a static pad gives 0 or 256. An idle
     * I2C bus with powered pull-ups reads SDA/SCL = 1 (256/256).
     */
    for (sample = 0; sample < LUMIA_TLMM_SAMPLE_COUNT; ++sample) {
        ones13 += page[(0x10 * 13 + 4) / sizeof(ULONG)] & 1;
        ones17 += page[(0x10 * 17 + 4) / sizeof(ULONG)] & 1;
        ones18 += page[(0x10 * 18 + 4) / sizeof(ULONG)] & 1;
    }
    Context->Mclk13Ones = ones13;
    Context->Sda17Ones = ones17;
    Context->Scl18Ones = ones18;

    MmUnmapIoSpace((PVOID)page, LUMIA_TLMM_MAP_SIZE);
    Context->TlmmMapStatus = STATUS_SUCCESS;

    LUMIA_SENSOR_LOG(
        DPFLTR_INFO_LEVEL,
        "TLMM: GPIO13 cfg=0x%X func=%u | GPIO17 func=%u GPIO18 func=%u | ones/256 mclk13=%u sda17=%u scl18=%u\n",
        Context->TlmmCfg[0],
        (Context->TlmmCfg[0] >> 2) & 0xF,
        (Context->TlmmCfg[1] >> 2) & 0xF,
        (Context->TlmmCfg[2] >> 2) & 0xF,
        ones13,
        ones17,
        ones18);
    return STATUS_SUCCESS;
}

static
void
LumiaSensorDeleteTarget(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    if (Context->PlatformTarget != NULL) {
        WdfIoTargetClose(Context->PlatformTarget);
        WdfObjectDelete(Context->PlatformTarget);
        Context->PlatformTarget = NULL;
    }
    RtlZeroMemory(&Context->PlatformInterface, sizeof(Context->PlatformInterface));
    Context->PlatformReady = FALSE;
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorAcquirePlatform(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PWSTR links = NULL;
    UNICODE_STRING linkName;
    WDF_IO_TARGET_OPEN_PARAMS openParams;
    WDF_REQUEST_SEND_OPTIONS sendOptions;
    WDF_OBJECT_ATTRIBUTES attributes;
    WDFREQUEST request = NULL;
    WDFMEMORY outputMemory = NULL;
    PLUMIA_PLATFORM_PRIVATE_INTERFACE interfaceData;
    NTSTATUS status;
    BOOLEAN sent;

    PAGED_CODE();

    Context->PlatformStatus = STATUS_DEVICE_NOT_READY;
    Context->PlatformStage = 0;
    if (Context->PlatformReady) {
        Context->PlatformStatus = STATUS_SUCCESS;
        return STATUS_SUCCESS;
    }
    if (Context->PlatformTarget != NULL) {
        return STATUS_DEVICE_BUSY;
    }

    Context->PlatformStage = 1;
    Context->PlatformQueryFlags = 0;
    status = IoGetDeviceInterfaces(
        LumiaSensorPlatformGuid,
        NULL,
        0,
        &links);
    if (!NT_SUCCESS(status) || links == NULL || links[0] == L'\0') {
        /* Determine whether the GUID exists but is disabled/not started. */
        if (links != NULL) {
            ExFreePoolWithTag(links, 0);
            links = NULL;
        }
        Context->PlatformQueryFlags = DEVICE_INTERFACE_INCLUDE_NONACTIVE;
        status = IoGetDeviceInterfaces(
            LumiaSensorPlatformGuid,
            NULL,
            DEVICE_INTERFACE_INCLUDE_NONACTIVE,
            &links);
    }
    if (!NT_SUCCESS(status) || links == NULL || links[0] == L'\0') {
        LUMIA_SENSOR_LOG(
            DPFLTR_WARNING_LEVEL,
            "Camera platform enumeration failed: 0x%08X flags=0x%X; using verified interface path\n",
            status,
            Context->PlatformQueryFlags);
        if (links != NULL) {
            ExFreePoolWithTag(links, 0);
            links = NULL;
        }
        /*
         * Last-resort fallback only. The correct symbolic link comes from the
         * IoGetDeviceInterfaces() enumeration above (now that the class GUID is
         * correct). This literal assumes QCOM245E#1b registers the interface,
         * which the device disproved (STATUS_OBJECT_PATH_NOT_FOUND) -- the real
         * registrant may differ, so this path is a guess, not verified evidence.
         */
        RtlInitUnicodeString(
            &linkName,
            L"\\??\\ACPI#QCOM245E#1b#{8d73ce35-93cf-4795-8db9-40bbe130d859}");
        Context->PlatformQueryFlags |= 0x80000000;
    }
    else {
        if (Context->PlatformQueryFlags != 0) {
            LUMIA_SENSOR_LOG(
                DPFLTR_WARNING_LEVEL,
                "Platform interface was found only with DEVICE_INTERFACE_INCLUDE_NONACTIVE\n");
        }
        RtlInitUnicodeString(&linkName, links);
    }

    Context->PlatformStage = 2;
    status = WdfIoTargetCreate(Context->Device, NULL, &Context->PlatformTarget);
    if (!NT_SUCCESS(status)) {
        goto Exit;
    }

    Context->PlatformStage = 3;
    WDF_IO_TARGET_OPEN_PARAMS_INIT_OPEN_BY_NAME(
        &openParams,
        &linkName,
        FILE_READ_ACCESS | FILE_WRITE_ACCESS);
    status = WdfIoTargetOpen(Context->PlatformTarget, &openParams);
    if (!NT_SUCCESS(status)) {
        LUMIA_SENSOR_LOG(DPFLTR_WARNING_LEVEL, "Platform open failed: 0x%08X\n", status);
        goto Exit;
    }

    Context->PlatformStage = 4;
    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    attributes.ParentObject = Context->Device;
    status = WdfRequestCreate(&attributes, Context->PlatformTarget, &request);
    if (!NT_SUCCESS(status)) {
        goto Exit;
    }

    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    attributes.ParentObject = request;
    status = WdfMemoryCreate(
        &attributes,
        NonPagedPoolNx,
        LUMIA_SENSOR_POOL_TAG,
        sizeof(*interfaceData),
        &outputMemory,
        NULL);
    if (!NT_SUCCESS(status)) {
        goto Exit;
    }

    interfaceData = WdfMemoryGetBuffer(outputMemory, NULL);
    RtlZeroMemory(interfaceData, sizeof(*interfaceData));

    Context->PlatformStage = 5;
    status = WdfIoTargetFormatRequestForInternalIoctl(
        Context->PlatformTarget,
        request,
        LUMIA_IOCTL_CAMERA_PLATFORM_GET_PRIVATE_INTERFACE,
        NULL,
        NULL,
        outputMemory,
        NULL);
    if (!NT_SUCCESS(status)) {
        goto Exit;
    }

    WDF_REQUEST_SEND_OPTIONS_INIT(&sendOptions, 0);
    WDF_REQUEST_SEND_OPTIONS_SET_TIMEOUT(
        &sendOptions,
        WDF_REL_TIMEOUT_IN_MS(1000));

    Context->PlatformStage = 6;
    sent = WdfRequestSend(request, Context->PlatformTarget, &sendOptions);
    status = WdfRequestGetStatus(request);
    if (!sent || !NT_SUCCESS(status)) {
        if (NT_SUCCESS(status)) {
            status = STATUS_UNSUCCESSFUL;
        }
        LUMIA_SENSOR_LOG(
            DPFLTR_WARNING_LEVEL,
            "GET_PVT_INTF failed/timeout: sent=%d status=0x%08X\n",
            sent,
            status);
        goto Exit;
    }
    /*
     * The original provider completes with status only and does not set an
     * explicit byte count. The caller supplied the full 56-byte buffer, so
     * validate the returned callback instead of requiring IoStatus.Information.
     */
    if (interfaceData->Invoke == NULL || interfaceData->Context == NULL) {
        LUMIA_SENSOR_LOG(DPFLTR_WARNING_LEVEL, "GET_PVT_INTF returned no callback/context\n");
        status = STATUS_INVALID_DEVICE_STATE;
        goto Exit;
    }

    Context->PlatformInterface = *interfaceData;
    Context->PlatformReady = TRUE;
    Context->PlatformStatus = STATUS_SUCCESS;
    Context->PlatformStage = 7;
    LUMIA_SENSOR_LOG(DPFLTR_INFO_LEVEL, "Recovered platform CCI callback acquired\n");
    status = STATUS_SUCCESS;

Exit:
    if (request != NULL) {
        WdfObjectDelete(request); /* Also deletes the child output memory. */
    }
    if (links != NULL) {
        ExFreePoolWithTag(links, 0);
    }
    if (!NT_SUCCESS(status)) {
        Context->PlatformStatus = status;
        LUMIA_SENSOR_LOG(
            DPFLTR_WARNING_LEVEL,
            "Platform acquisition failed at stage %lu: 0x%08X\n",
            Context->PlatformStage,
            status);
        LumiaSensorDeleteTarget(Context);
    }
    return status;
}

_Use_decl_annotations_
void
LumiaSensorReleasePlatform(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PAGED_CODE();
    LumiaSensorDeleteTarget(Context);
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorCciRead(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    UCHAR SlaveAddress,
    USHORT RegisterAddress,
    ULONG RegisterFlags,
    USHORT DataLength,
    UCHAR *Data
    )
{
    PLUMIA_CCI_REQUEST request;
    UCHAR *dataBuffer;
    NTSTATUS status = STATUS_UNSUCCESSFUL;
    ULONG attempt;

    PAGED_CODE();

    Context->LastCciAddress = SlaveAddress;
    Context->LastCciRegister = RegisterAddress;
    Context->LastCciStatus = STATUS_DEVICE_NOT_READY;
    Context->CciAttempts = 0;
    if (!Context->PlatformReady || Context->PlatformInterface.Invoke == NULL) {
        return STATUS_DEVICE_NOT_READY;
    }
    if (Data == NULL || (DataLength != 1 && DataLength != 2)) {
        return STATUS_INVALID_PARAMETER;
    }
    if (RegisterFlags != LUMIA_CAMERA_CCI_FLAG_8_BIT_REGISTER &&
        RegisterFlags != LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER) {
        return STATUS_INVALID_PARAMETER;
    }

    request = ExAllocatePoolZero(
        NonPagedPoolNx,
        sizeof(*request) + DataLength,
        LUMIA_SENSOR_POOL_TAG);
    if (request == NULL) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    dataBuffer = (PUCHAR)(request + 1);

    request->FrequencyKhz = LUMIA_CAMERA_CCI_FREQUENCY_KHZ;
    request->SlaveAddress = SlaveAddress;
    request->Flags = RegisterFlags;
    request->DataBuffer = dataBuffer;
    request->RegisterAddress = RegisterAddress;
    request->DataLength = DataLength;
    /* CameraIndex selects the platform CCI context (0 -> DAT_140023c80, 1 ->
     * DAT_140023c68). The original rear driver uses 0 (DAT_008390ac = 0). */
    request->CameraIndex = Context->UseCciIndexOverride
        ? Context->CciIndexOverride
        : (USHORT)((Context->Role == LumiaSensorRear) ? 0 : 1);

    for (attempt = 0;
         attempt < (Context->CciSingleShot ? 1u : (ULONG)LUMIA_CAMERA_CCI_RETRY_COUNT);
         ++attempt) {
        ULONG cciStatus;

        ++Context->CciAttempts;
        /*
         * The provider's Invoke returns a Qualcomm CCI status, NOT an NTSTATUS:
         * 0 == CCI_Status_OK, 1 == CCI GENERAL ERROR, etc. (verified in
         * qccamplatform8994.arm64.sys FUN_140002260 command 0x23200B and the
         * FUN_140007748 status map). NT_SUCCESS() must not be applied to it, or a
         * CCI error (e.g. a NAK from a cold, unpowered sensor) is misread as a
         * successful read of zeroes.
         */
        cciStatus = (ULONG)Context->PlatformInterface.Invoke(
            Context->PlatformInterface.Context,
            LUMIA_CAMERA_COMMAND_CCI_READ,
            NULL,
            0,
            request,
            sizeof(*request));
        Context->LastCciStatus = (NTSTATUS)cciStatus;
        Context->LastCciResult = request->Result;
        if (cciStatus == LUMIA_CAMERA_CCI_STATUS_OK) {
            RtlCopyMemory(Data, dataBuffer, DataLength);
            status = STATUS_SUCCESS;
            break;
        }
        status = STATUS_IO_DEVICE_ERROR;
    }

    if (!NT_SUCCESS(status)) {
        LUMIA_SENSOR_LOG(
            DPFLTR_WARNING_LEVEL,
            "CCI read failed: addr=0x%02X reg=0x%04X length=%u cci=0x%X result=0x%04X\n",
            SlaveAddress,
            RegisterAddress,
            DataLength,
            (ULONG)Context->LastCciStatus,
            Context->LastCciResult);
    }

    ExFreePoolWithTag(request, LUMIA_SENSOR_POOL_TAG);
    return status;
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorCciWrite(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    UCHAR SlaveAddress,
    USHORT RegisterAddress,
    USHORT DataLength,
    const UCHAR *Data,
    ULONG *CciStatus
    )
{
    PLUMIA_CCI_REQUEST request;
    UCHAR *dataBuffer;
    ULONG cciStatus;

    PAGED_CODE();

    *CciStatus = 0xFFFFFFFF;
    if (!Context->PlatformReady || Context->PlatformInterface.Invoke == NULL) {
        return STATUS_DEVICE_NOT_READY;
    }
    if (Data == NULL || DataLength == 0 || DataLength > LUMIA_CCI_WRITE_MAX_BYTES) {
        return STATUS_INVALID_PARAMETER;
    }

    request = ExAllocatePoolZero(
        NonPagedPoolNx,
        sizeof(*request) + DataLength,
        LUMIA_SENSOR_POOL_TAG);
    if (request == NULL) {
        return STATUS_INSUFFICIENT_RESOURCES;
    }
    dataBuffer = (PUCHAR)(request + 1);
    RtlCopyMemory(dataBuffer, Data, DataLength);

    request->FrequencyKhz = LUMIA_CAMERA_CCI_FREQUENCY_KHZ;
    request->SlaveAddress = SlaveAddress;
    request->Flags = LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER;
    request->DataBuffer = dataBuffer;
    request->RegisterAddress = RegisterAddress;
    request->DataLength = DataLength;
    request->CameraIndex = Context->UseCciIndexOverride
        ? Context->CciIndexOverride
        : (USHORT)((Context->Role == LumiaSensorRear) ? 0 : 1);

    /* Single attempt: the caller aborts the sequence on the first failure. The write
     * request travels in the INPUT buffer (verified; see the write command in lumia_sensor.h). */
    cciStatus = (ULONG)Context->PlatformInterface.Invoke(
        Context->PlatformInterface.Context,
        LUMIA_CAMERA_COMMAND_CCI_WRITE,
        request,
        sizeof(*request),
        NULL,
        0);
    *CciStatus = cciStatus;
    ExFreePoolWithTag(request, LUMIA_SENSOR_POOL_TAG);

    if (cciStatus != LUMIA_CAMERA_CCI_STATUS_OK) {
        LUMIA_SENSOR_LOG(
            DPFLTR_WARNING_LEVEL,
            "CCI write failed: addr=0x%02X reg=0x%04X length=%u cci=0x%X\n",
            SlaveAddress,
            RegisterAddress,
            DataLength,
            cciStatus);
        return STATUS_IO_DEVICE_ERROR;
    }
    return STATUS_SUCCESS;
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorPlatformCommand(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    ULONG Command,
    ULONG Argument,
    BOOLEAN HasArgument
    )
{
    ULONG argument = Argument;

    PAGED_CODE();

    if (!Context->PlatformReady || Context->PlatformInterface.Invoke == NULL) {
        return STATUS_DEVICE_NOT_READY;
    }

    /*
     * Recovered command ABI (qccamplatform8994.arm64.sys FUN_140002260):
     * 0x23201B/0x23201F (DeviceActivate/Deactivate) take no buffers;
     * 0x232027/0x23202B (CSI clock-mux config/release, v0.4.11 correction) read the CSID
     * from (byte)InputBuffer[0]. The callback return is a platform/CCI status (0 == success),
     * recorded for diagnostics only.
     */
    return Context->PlatformInterface.Invoke(
        Context->PlatformInterface.Context,
        Command,
        HasArgument ? &argument : NULL,
        HasArgument ? sizeof(argument) : 0,
        NULL,
        0);
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorCsiClkMuxConfig(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    ULONG Csid,
    ULONG Mask
    )
{
    /*
     * v0.4.11: exactly the W10M rear sensor's SensorDeviceActivate send
     * (qccamrearsensor_primarySMIApp8994.arm.sys FUN_0041c954): Invoke 0x232027 with the
     * 8-byte input {ULONG csid, ULONG mask}, no output. The ARM64 platform reads only
     * (byte)input[0]; the ARM32 platform also honours the mask (0 = the CSID's own list).
     */
    ULONG input[2];

    PAGED_CODE();

    if (!Context->PlatformReady || Context->PlatformInterface.Invoke == NULL) {
        return STATUS_DEVICE_NOT_READY;
    }
    input[0] = Csid;
    input[1] = Mask;
    return Context->PlatformInterface.Invoke(
        Context->PlatformInterface.Context,
        LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_CONFIG,
        input,
        sizeof(input),
        NULL,
        0);
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorCciOpen(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    ULONG Id0,
    ULONG Id1
    )
{
    ULONG ids[2];

    PAGED_CODE();

    if (!Context->PlatformReady || Context->PlatformInterface.Invoke == NULL) {
        return STATUS_DEVICE_NOT_READY;
    }

    /* Dispatcher case 0x232003 reads ids[0] and ids[1] from the input buffer. */
    ids[0] = Id0;
    ids[1] = Id1;
    return Context->PlatformInterface.Invoke(
        Context->PlatformInterface.Context,
        LUMIA_CAMERA_COMMAND_CCI_OPEN,
        ids,
        sizeof(ids),
        NULL,
        0);
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorGpioWrite(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    ULONG Index,
    UCHAR Value
    )
{
    /* Matches the recovered 0x232017 input: ULONG index at 0, UCHAR value at 4. */
    struct {
        ULONG Index;
        UCHAR Value;
        UCHAR Pad[3];
    } input;

    PAGED_CODE();

    if (!Context->PlatformReady || Context->PlatformInterface.Invoke == NULL) {
        return STATUS_DEVICE_NOT_READY;
    }

    input.Index = Index;
    input.Value = Value;
    input.Pad[0] = 0;
    input.Pad[1] = 0;
    input.Pad[2] = 0;

    return Context->PlatformInterface.Invoke(
        Context->PlatformInterface.Context,
        LUMIA_CAMERA_COMMAND_GPIO_WRITE,
        &input,
        sizeof(input),
        NULL,
        0);
}
