/* PnP lifecycle and read-only SMIA/SMIA++ sensor detection. */
#include "lumia_sensor.h"
#include <limits.h>

typedef struct _LUMIA_SENSOR_SCAN_ENTRY {
    UCHAR SlaveAddress;
    USHORT RegisterAddress;
    ULONG RegisterFlags;
    USHORT DataLength;
} LUMIA_SENSOR_SCAN_ENTRY;

/*
 * v0.2.18.0: with the MCLK confirmed running (v0.2.17 read camss_mclk0 CBCR=0x1),
 * the remaining blocker is the sensor not ACKing on I2C. The real rear sensor
 * (qccamrearsensor_primarySMIApp8994, verified model ID 0x0298 in that binary)
 * stores its I2C slave address in config we could not statically pin, so scan the
 * SMIA model-ID register (0x0000, 16-bit) across the plausible 8-bit write
 * addresses (r/w bit = 0), plus a couple of 7-bit-convention values in case the
 * platform CCI expects 7-bit. Any non-zero model ID = a live sensor. Expected 0x0298.
 */
#define LUMIA_SENSOR_EXPECTED_REAR_MODEL_ID 0x0298
static const LUMIA_SENSOR_SCAN_ENTRY g_RearFrontScan[] = {
    { 0x20, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0x34, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0x40, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0x6C, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0x6E, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0x78, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0x7A, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0xA0, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0x10, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0x1A, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0x36, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0x3C, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
};

static const LUMIA_SENSOR_SCAN_ENTRY g_TertiaryScan[] = {
    { 0x6C, 0x0000, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2 },
    { 0x78, 0x00F0, LUMIA_CAMERA_CCI_FLAG_8_BIT_REGISTER, 1 },
    { 0x20, 0x0003, LUMIA_CAMERA_CCI_FLAG_8_BIT_REGISTER, 1 },
};

static
BOOLEAN
LumiaSensorWideBufferContainsToken(
    _In_reads_bytes_(BufferLength) const WCHAR *Buffer,
    _In_ ULONG BufferLength,
    _In_ const char *Token
    )
{
    ULONG tokenLength = (ULONG)strlen(Token);
    ULONG offset;
    ULONG index;

    if (BufferLength < sizeof(WCHAR)) {
        return FALSE;
    }
    for (offset = 0;
         offset + tokenLength * sizeof(WCHAR) <= BufferLength;
         offset += sizeof(WCHAR)) {
        const WCHAR *candidate = (const WCHAR *)((const UCHAR *)Buffer + offset);
        for (index = 0; index < tokenLength; ++index) {
            WCHAR actual = candidate[index];
            UCHAR expected = (UCHAR)Token[index];
            if (actual >= L'a' && actual <= L'z') {
                actual -= L'a' - L'A';
            }
            if (expected >= 'a' && expected <= 'z') {
                expected -= 'a' - 'A';
            }
            if (actual != (WCHAR)expected) {
                break;
            }
        }
        if (index == tokenLength) {
            return TRUE;
        }
    }
    return FALSE;
}

_Use_decl_annotations_
LUMIA_SENSOR_ROLE
LumiaSensorGetRole(
    WDFDEVICE Device
    )
{
    WDFMEMORY memory = NULL;
    PVOID buffer;
    size_t bufferLength = 0;
    NTSTATUS status;
    LUMIA_SENSOR_ROLE role = LumiaSensorUnknown;

    PAGED_CODE();

    status = WdfDeviceAllocAndQueryProperty(
        Device,
        DevicePropertyHardwareID,
        NonPagedPoolNx,
        NULL,
        &memory);
    if (!NT_SUCCESS(status)) {
        LUMIA_SENSOR_LOG(DPFLTR_ERROR_LEVEL, "Hardware ID query failed: 0x%08X\n", status);
        return role;
    }

    buffer = WdfMemoryGetBuffer(memory, &bufferLength);
    if (buffer != NULL && bufferLength <= ULONG_MAX) {
        if (LumiaSensorWideBufferContainsToken(buffer, (ULONG)bufferLength, "QCOM2434")) {
            role = LumiaSensorRear;
        }
        else if (LumiaSensorWideBufferContainsToken(buffer, (ULONG)bufferLength, "QCOM2439")) {
            role = LumiaSensorFront;
        }
        else if (LumiaSensorWideBufferContainsToken(buffer, (ULONG)bufferLength, "QCOM2436")) {
            role = LumiaSensorTertiary;
        }
    }

    WdfObjectDelete(memory);
    return role;
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorEvtPrepareHardware(
    WDFDEVICE Device,
    WDFCMRESLIST ResourcesRaw,
    WDFCMRESLIST ResourcesTranslated
    )
{
    PLUMIA_SENSOR_DEVICE_CONTEXT context = LumiaSensorGetContext(Device);
    ULONG count;
    ULONG index;

    PAGED_CODE();
    UNREFERENCED_PARAMETER(ResourcesRaw);

    context->MemoryResourceCount = 0;
    context->InterruptResourceCount = 0;
    context->ConnectionResourceCount = 0;

    count = WdfCmResourceListGetCount(ResourcesTranslated);
    for (index = 0; index < count; ++index) {
        PCM_PARTIAL_RESOURCE_DESCRIPTOR descriptor =
            WdfCmResourceListGetDescriptor(ResourcesTranslated, index);

        switch (descriptor->Type) {
        case CmResourceTypeMemory:
            /* v0.5.0: MEM[0] = CSID, MEM[1] = CSIPHY (W10M PrepareHardware FUN_0083d220 order). */
            LumiaCsiRecordResource(context, context->MemoryResourceCount, descriptor);
            ++context->MemoryResourceCount;
            LUMIA_SENSOR_LOG(
                DPFLTR_INFO_LEVEL,
                "Memory[%lu]: start=0x%I64X length=0x%X\n",
                context->MemoryResourceCount - 1,
                descriptor->u.Memory.Start.QuadPart,
                descriptor->u.Memory.Length);
            break;
        case CmResourceTypeInterrupt:
            ++context->InterruptResourceCount;
            LUMIA_SENSOR_LOG(
                DPFLTR_INFO_LEVEL,
                "Interrupt[%lu]: vector=%lu\n",
                context->InterruptResourceCount - 1,
                descriptor->u.Interrupt.Vector);
            break;
        case CmResourceTypeConnection:
            if (context->ConnectionResourceCount < LUMIA_SENSOR_MAX_CONNECTIONS) {
                ULONG ci = context->ConnectionResourceCount;
                /* Class 0x01 = GPIO (reset/XSHUTDOWN candidate); 0x02 = Serial
                 * (Type 0x01 = I2C/CCI). Recorded so the sensor's own reset GPIO,
                 * if any, is identified from its ACPI _CRS. */
                context->ConnKind[ci] =
                    ((ULONG)descriptor->u.Connection.Class << 8) |
                    descriptor->u.Connection.Type;
                context->ConnIdLow[ci] = descriptor->u.Connection.IdLowPart;
                context->ConnIdHigh[ci] = descriptor->u.Connection.IdHighPart;
            }
            ++context->ConnectionResourceCount;
            LUMIA_SENSOR_LOG(
                DPFLTR_INFO_LEVEL,
                "Connection[%lu]: class=0x%X type=0x%X\n",
                context->ConnectionResourceCount - 1,
                descriptor->u.Connection.Class,
                descriptor->u.Connection.Type);
            break;
        default:
            LUMIA_SENSOR_LOG(DPFLTR_INFO_LEVEL, "Resource type=%u\n", descriptor->Type);
            break;
        }
    }

    LUMIA_SENSOR_LOG(
        DPFLTR_INFO_LEVEL,
        "PrepareHardware: memory=%lu interrupt=%lu connection=%lu\n",
        context->MemoryResourceCount,
        context->InterruptResourceCount,
        context->ConnectionResourceCount);
    /* v0.5.0: map the CSI receiver blocks (rear only). Mapping writes nothing. */
    LumiaCsiMapResources(context);
    return STATUS_SUCCESS;
}

static
NTSTATUS
LumiaSensorReadIdentity(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ UCHAR SlaveAddress
    )
{
    UCHAR value8;
    UCHAR value16[2];
    NTSTATUS status;

    status = LumiaSensorCciRead(
        Context,
        SlaveAddress,
        0x0000,
        LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER,
        2,
        value16);
    if (!NT_SUCCESS(status)) {
        return status;
    }
    Context->Identity.ModelId = ((USHORT)value16[0] << 8) | value16[1];

    /*
     * v0.2.24 fix: SMIA++ registers are 16-bit addressed. v0.2.22/23 read these bytes
     * with 8-bit register addressing, which is why Revision/Manufacturer came back 0
     * while the 16-bit reads of 0x0000/0x0016/0x0004 worked. All reads below are
     * read-only and use the same addressing the device already ACKed.
     */
#define LUMIA_READ_IDENTITY_BYTE(Register, Field)                               \
    status = LumiaSensorCciRead(                                                \
        Context, SlaveAddress, (Register), LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, \
        1, &value8);                                                            \
    if (!NT_SUCCESS(status)) {                                                  \
        return status;                                                          \
    }                                                                           \
    Context->Identity.Field = value8

    LUMIA_READ_IDENTITY_BYTE(0x0002, Revision);
    LUMIA_READ_IDENTITY_BYTE(0x0003, Manufacturer);
    LUMIA_READ_IDENTITY_BYTE(0x0004, SmiaVersion);
    LUMIA_READ_IDENTITY_BYTE(0x0018, SensorRevision);
    LUMIA_READ_IDENTITY_BYTE(0x0019, SensorManufacturer);
    LUMIA_READ_IDENTITY_BYTE(0x001A, SensorFirmware);
    LUMIA_READ_IDENTITY_BYTE(0x0006, PixelOrder);

#undef LUMIA_READ_IDENTITY_BYTE

    status = LumiaSensorCciRead(
        Context, SlaveAddress, 0x0016, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2, value16);
    if (!NT_SUCCESS(status)) {
        return status;
    }
    Context->Identity.SensorModelId = ((USHORT)value16[0] << 8) | value16[1];

    {
        UCHAR serial[4] = { 0 };
        /* CciRead is limited to 1-2 bytes, so read the u32 as two u16 halves. */
        status = LumiaSensorCciRead(
            Context, SlaveAddress, 0x001C, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2, &serial[0]);
        if (!NT_SUCCESS(status)) {
            return status;
        }
        status = LumiaSensorCciRead(
            Context, SlaveAddress, 0x001E, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2, &serial[2]);
        if (!NT_SUCCESS(status)) {
            return status;
        }
        Context->Identity.SerialNumber =
            ((ULONG)serial[0] << 24) | ((ULONG)serial[1] << 16) |
            ((ULONG)serial[2] << 8) | serial[3];
    }

    return STATUS_SUCCESS;
}

/*
 * v0.5.4a: READ-ONLY SMIA++ static information (SENSOR_MODE_SELECTION.md Q1/Q2).
 * The register set W10M reads in cam_drv_SMIApp_read_static_information (FUN_0040f1a8): the clock
 * capabilities of FUN_0040f93c, 0x1B04 (bit0 mechanical shutter, bit1 OIS) and 0x1A00 (min RDY),
 * plus the data-format descriptors 0x00C0..0x00FF (DPCM support). W10M's u32 registers are read as
 * two u16 halves (CciRead takes 1-2 bytes). W10M reads 0x1139 only when 0x1138 == 1, 0x1A00 only
 * when 0x1B04 bit0 is set, and part of 0x1162..0x1177 only for a non-profile-0 sensor; reading them
 * always is still read-only. Comments are the W10M log strings. No write; never fails detection.
 */
typedef struct _LUMIA_STATIC_READ {
    USHORT Register;
    USHORT Length;
} LUMIA_STATIC_READ;

static const LUMIA_STATIC_READ g_StaticInfoReads[] = {
    { 0x1120, 2 }, { 0x1122, 2 },                               /* VT min/max sys clock divider */
    { 0x1124, 2 }, { 0x1126, 2 }, { 0x1128, 2 }, { 0x112A, 2 }, /* u32 VT min/max sys clock freq */
    { 0x112C, 2 }, { 0x112E, 2 }, { 0x1130, 2 }, { 0x1132, 2 }, /* u32 VT min/max pixel clock freq */
    { 0x1134, 2 }, { 0x1136, 2 },                               /* VT min/max pixel clock divider */
    { 0x1138, 1 },                                              /* 1 = "Lane based clock tree" */
    { 0x1139, 1 },                                              /* "Number of VT lanes" */
    { 0x1140, 2 }, { 0x1142, 2 },                               /* frame length min/max (lines) */
    { 0x1144, 2 }, { 0x1146, 2 },                               /* line length min/max (pixel clocks) */
    { 0x1148, 2 },                                              /* min line blank */
    { 0x114A, 2 },                                              /* min frame blank */
    { 0x1160, 2 }, { 0x1162, 2 },                               /* OP min/max sys clock divider */
    { 0x1164, 2 }, { 0x1166, 2 }, { 0x1168, 2 }, { 0x116A, 2 }, /* u32 OP min/max sys clock freq */
    { 0x116C, 2 }, { 0x116E, 2 },                               /* OP min/max pixel clock divider */
    { 0x1170, 2 }, { 0x1172, 2 }, { 0x1174, 2 }, { 0x1176, 2 }, /* u32 OP min/max pixel clock freq */
    { 0x1180, 2 }, { 0x1182, 2 }, { 0x1184, 2 }, { 0x1186, 2 }, /* min X/Y, max X/Y addr */
    { 0x1188, 2 }, { 0x118A, 2 },                               /* min output size */
    { 0x118C, 2 }, { 0x118E, 2 },                               /* max output size */
    { 0x1700, 2 }, { 0x1702, 2 },                               /* binned frame length min/max */
    { 0x1704, 2 }, { 0x1706, 2 },                               /* binned line length min/max */
    { 0x1708, 2 },                                              /* binned min line blank */
    { 0x1B04, 1 },                                              /* mechanical shutter / OIS */
    { 0x1A00, 2 },                                              /* min RDY */
};

static
UCHAR *
LumiaSensorStaticInfoSlot(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ USHORT Register,
    _In_ USHORT Length
    )
{
    if (Register >= LUMIA_STATIC_INFO_1120_BASE &&
        Register + Length <= LUMIA_STATIC_INFO_1120_BASE + LUMIA_STATIC_INFO_1120_SIZE) {
        return &Context->StaticInfo1120[Register - LUMIA_STATIC_INFO_1120_BASE];
    }
    if (Register >= LUMIA_STATIC_INFO_1700_BASE &&
        Register + Length <= LUMIA_STATIC_INFO_1700_BASE + LUMIA_STATIC_INFO_1700_SIZE) {
        return &Context->StaticInfo1700[Register - LUMIA_STATIC_INFO_1700_BASE];
    }
    if (Register >= LUMIA_STATIC_INFO_1A00_BASE &&
        Register + Length <= LUMIA_STATIC_INFO_1A00_BASE + LUMIA_STATIC_INFO_1A00_SIZE) {
        return &Context->StaticInfo1A00[Register - LUMIA_STATIC_INFO_1A00_BASE];
    }
    if (Register == 0x1B04 && Length == 1) {
        return &Context->StaticInfo1B04;
    }
    if (Register >= LUMIA_DATA_FORMAT_00C0_BASE &&
        Register + Length <= LUMIA_DATA_FORMAT_00C0_BASE + LUMIA_DATA_FORMAT_00C0_SIZE) {
        return &Context->DataFormat00C0[Register - LUMIA_DATA_FORMAT_00C0_BASE];
    }
    return NULL;
}

static
BOOLEAN
LumiaSensorStaticRead(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ UCHAR SlaveAddress,
    _In_ USHORT Register,
    _In_ USHORT Length
    )
{
    UCHAR data[2] = { 0 };
    UCHAR *slot = LumiaSensorStaticInfoSlot(Context, Register, Length);
    NTSTATUS status;

    if (slot == NULL || Length == 0 || Length > sizeof(data)) {
        return TRUE;
    }
    status = LumiaSensorCciRead(
        Context, SlaveAddress, Register, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, Length, data);
    if (!NT_SUCCESS(status)) {
        if (NT_SUCCESS(Context->StaticInfoStatus)) {
            Context->StaticInfoStatus = status;
            Context->StaticInfoFailedRegister = Register;
        }
        ++Context->StaticInfoFailCount;
        return Context->StaticInfoFailCount < LUMIA_STATIC_INFO_MAX_FAILS;
    }
    RtlCopyMemory(slot, data, Length);
    ++Context->StaticInfoReadCount;
    return TRUE;
}

static
void
LumiaSensorReadStaticInfo(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ UCHAR SlaveAddress
    )
{
    ULONG index;
    USHORT reg;

    PAGED_CODE();

    Context->StaticInfoStatus = STATUS_NOT_SUPPORTED;
    Context->StaticInfoFailedRegister = 0;
    Context->StaticInfoReadCount = 0;
    Context->StaticInfoFailCount = 0;
    RtlZeroMemory(Context->StaticInfo1120, sizeof(Context->StaticInfo1120));
    RtlZeroMemory(Context->StaticInfo1700, sizeof(Context->StaticInfo1700));
    RtlZeroMemory(Context->StaticInfo1A00, sizeof(Context->StaticInfo1A00));
    Context->StaticInfo1B04 = 0;
    RtlZeroMemory(Context->DataFormat00C0, sizeof(Context->DataFormat00C0));
    if (Context->Role != LumiaSensorRear || !Context->Identity.Detected) {
        return;
    }

    Context->StaticInfoStatus = STATUS_SUCCESS;
    for (index = 0; index < ARRAYSIZE(g_StaticInfoReads); ++index) {
        if (!LumiaSensorStaticRead(
                Context, SlaveAddress, g_StaticInfoReads[index].Register, g_StaticInfoReads[index].Length)) {
            return;
        }
    }
    /* Data-format model type 0x00C0, subtype 0x00C1, then 16-bit descriptors 0x00C2.. */
    for (reg = LUMIA_DATA_FORMAT_00C0_BASE;
         reg < LUMIA_DATA_FORMAT_00C0_BASE + LUMIA_DATA_FORMAT_00C0_SIZE;
         reg += 2) {
        if (!LumiaSensorStaticRead(Context, SlaveAddress, reg, 2)) {
            return;
        }
    }
}

/*
 * v0.5.4b Phase 1 (V054B_MODE_SWITCH_PLAN.md section 4 step 2): build the W10M mode table
 * (modes.c) from the DCC blocks and the static information just read. Computation only: no
 * register access. Rear only, and only after a complete static-info read; otherwise the table
 * stays empty, ModeTableStatus records why, and the fixed mode 4 stays in use.
 * Interim set, NOT W10M (plan section 4 step 8): RAW10 blocks only and the DPCM flag off, as if
 * the DCC had no DPCM blocks; the W10M algorithm is otherwise unchanged.
 */
static
void
LumiaSensorBuildModeTable(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    LUMIA_MODE_LIMITS limits;

    PAGED_CODE();

    RtlZeroMemory(&Context->ModeTable, sizeof(Context->ModeTable));
    Context->ModeTable.Current = LUMIA_MODE_NONE;
    if (Context->Role != LumiaSensorRear || !Context->Identity.Detected) {
        Context->ModeTableStatus = STATUS_NOT_SUPPORTED;
        return;
    }
    if (!NT_SUCCESS(Context->StaticInfoStatus)) {
        Context->ModeTableStatus = Context->StaticInfoStatus;
        return;
    }
    LumiaModesDefaultLimits(&limits);
    if (!LumiaModesLimitsFromStaticInfo(&limits,
            Context->StaticInfo1120, (ULONG)sizeof(Context->StaticInfo1120),
            Context->StaticInfo1700, (ULONG)sizeof(Context->StaticInfo1700))) {
        Context->ModeTableStatus = STATUS_INVALID_PARAMETER;
        return;
    }
    limits.Raw10Only = TRUE;        /* NOT W10M: interim RAW10-only set */
    limits.DpcmSupported = FALSE;   /* NOT W10M: as if the DCC had no DPCM blocks */
    /* Sensor info +0x168/+0x16A (descriptor +0x9A/+0x9C, used by LumiaModesConfigure): the
     * frame-format extra columns/rows read just before (frameformat.c); 0 if that read failed. */
    if (Context->FrameFormatValid == 1 && NT_SUCCESS(Context->FrameFormatStatus)) {
        limits.ExtraColumns = Context->FrameFormatSumColumns;
        limits.ExtraRows = Context->FrameFormatSumRows;
    }
    Context->ModeTableLimits = limits;   /* cmd 0x00 open rebuilds the table from these */
    Context->ModeTableStatus =
        LumiaModesBuildFromDcc(&Context->ModeTable, &limits) ? STATUS_SUCCESS : STATUS_NOT_FOUND;
}

static
ULONG
LumiaSensorStaticU16(
    _In_reads_bytes_(Size) const UCHAR *Image,
    _In_ ULONG Size,
    _In_ ULONG Offset
    )
{
    return (Offset + 1 < Size) ? (((ULONG)Image[Offset] << 8) | Image[Offset + 1]) : 0;
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorProbe(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    const LUMIA_SENSOR_SCAN_ENTRY *scan;
    ULONG scanCount;
    ULONG index;
    UCHAR data[2];
    NTSTATUS status = STATUS_NO_SUCH_DEVICE;

    PAGED_CODE();

    if (Context->Role == LumiaSensorTertiary) {
        scan = g_TertiaryScan;
        scanCount = ARRAYSIZE(g_TertiaryScan);
    }
    else {
        scan = g_RearFrontScan;
        scanCount = ARRAYSIZE(g_RearFrontScan);
    }

    RtlZeroMemory(&Context->Identity, sizeof(Context->Identity));

    /* No rail, clock, GPIO, reset, or sensor write is performed. */
    for (index = 0; index < scanCount; ++index) {
        RtlZeroMemory(data, sizeof(data));
        status = LumiaSensorCciRead(
            Context,
            scan[index].SlaveAddress,
            scan[index].RegisterAddress,
            scan[index].RegisterFlags,
            scan[index].DataLength,
            data);
        if (NT_SUCCESS(status)) {
            Context->Identity.ScanAddress = scan[index].SlaveAddress;
            Context->Identity.ScanRegister = scan[index].RegisterAddress;
            Context->Identity.ScanValue = (scan[index].DataLength == 2)
                ? ((USHORT)data[0] << 8) | data[1]
                : data[0];
            break;
        }
    }

    if (!NT_SUCCESS(status)) {
        LUMIA_SENSOR_LOG(
            DPFLTR_WARNING_LEVEL,
            "No SMIA sensor response for role=%d; interface remains disabled\n",
            Context->Role);
        return status;
    }

    status = LumiaSensorReadIdentity(Context, Context->Identity.ScanAddress);
    if (!NT_SUCCESS(status)) {
        LUMIA_SENSOR_LOG(
            DPFLTR_WARNING_LEVEL,
            "Sensor identity read failed at address 0x%02X: 0x%08X\n",
            Context->Identity.ScanAddress,
            status);
        return status;
    }

    Context->Identity.Detected = TRUE;
    /* v0.4.18: READ-ONLY SMIA++ frame-format descriptors for the CAMIF window (cmd 0x16).
     * Rear only; a failure is recorded and never fails detection. */
    LumiaFrameFormatRead(Context, Context->Identity.ScanAddress);
    /* v0.5.4a: READ-ONLY static information (W10M read_static_information register set). */
    LumiaSensorReadStaticInfo(Context, Context->Identity.ScanAddress);
    /* v0.5.4b Phase 1: the W10M mode table from those limits (computation only). */
    LumiaSensorBuildModeTable(Context);
    LUMIA_SENSOR_LOG(
        DPFLTR_INFO_LEVEL,
        "Sensor detected: role=%d addr=0x%02X model=0x%04X rev=0x%02X mfr=0x%02X smia=0x%02X sensorModel=0x%04X sensorRev=0x%02X sensorMfr=0x%02X fw=0x%02X serial=0x%08X\n",
        Context->Role,
        Context->Identity.ScanAddress,
        Context->Identity.ModelId,
        Context->Identity.Revision,
        Context->Identity.Manufacturer,
        Context->Identity.SmiaVersion,
        Context->Identity.SensorModelId,
        Context->Identity.SensorRevision,
        Context->Identity.SensorManufacturer,
        Context->Identity.SensorFirmware,
        Context->Identity.SerialNumber);
    return STATUS_SUCCESS;
}

static
void
LumiaSensorAssignDetectionValue(
    _In_ WDFKEY Key,
    _In_ PCWSTR Name,
    _In_ ULONG Value
    )
{
    UNICODE_STRING name;
    NTSTATUS status;

    RtlInitUnicodeString(&name, Name);
    status = WdfRegistryAssignULong(Key, &name, Value);
    if (!NT_SUCCESS(status)) {
        LUMIA_SENSOR_LOG(
            DPFLTR_WARNING_LEVEL,
            "Registry write %ls failed: 0x%08X\n",
            Name,
            status);
    }
}

_Use_decl_annotations_
void
LumiaSensorRecordIdentity(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    NTSTATUS ProbeStatus
    )
{
    WDFKEY deviceKey = NULL;
    WDFKEY detectionKey = NULL;
    UNICODE_STRING detectionName;
    NTSTATUS status;

    PAGED_CODE();

    status = WdfDeviceOpenRegistryKey(
        Context->Device,
        PLUGPLAY_REGKEY_DEVICE,
        KEY_WRITE,
        NULL,
        &deviceKey);
    if (!NT_SUCCESS(status)) {
        LUMIA_SENSOR_LOG(DPFLTR_WARNING_LEVEL, "Device registry open failed: 0x%08X\n", status);
        return;
    }

    RtlInitUnicodeString(&detectionName, L"Detection");
    status = WdfRegistryCreateKey(
        deviceKey,
        &detectionName,
        KEY_WRITE,
        REG_OPTION_NON_VOLATILE,
        NULL,
        NULL,
        &detectionKey);
    if (NT_SUCCESS(status)) {
        LumiaSensorAssignDetectionValue(detectionKey, L"Status", (ULONG)ProbeStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"Detected", Context->Identity.Detected);
        LumiaSensorAssignDetectionValue(detectionKey, L"Role", (ULONG)Context->Role);
        LumiaSensorAssignDetectionValue(detectionKey, L"ScanAddress", Context->Identity.ScanAddress);
        LumiaSensorAssignDetectionValue(detectionKey, L"ScanRegister", Context->Identity.ScanRegister);
        LumiaSensorAssignDetectionValue(detectionKey, L"ScanValue", Context->Identity.ScanValue);
        LumiaSensorAssignDetectionValue(detectionKey, L"ModelId", Context->Identity.ModelId);
        LumiaSensorAssignDetectionValue(detectionKey, L"Revision", Context->Identity.Revision);
        LumiaSensorAssignDetectionValue(detectionKey, L"Manufacturer", Context->Identity.Manufacturer);
        LumiaSensorAssignDetectionValue(detectionKey, L"SmiaVersion", Context->Identity.SmiaVersion);
        LumiaSensorAssignDetectionValue(detectionKey, L"SensorModelId", Context->Identity.SensorModelId);
        LumiaSensorAssignDetectionValue(detectionKey, L"SensorRevision", Context->Identity.SensorRevision);
        LumiaSensorAssignDetectionValue(detectionKey, L"SensorManufacturer", Context->Identity.SensorManufacturer);
        LumiaSensorAssignDetectionValue(detectionKey, L"SensorFirmware", Context->Identity.SensorFirmware);
        LumiaSensorAssignDetectionValue(detectionKey, L"SerialNumber", Context->Identity.SerialNumber);
        LumiaSensorAssignDetectionValue(detectionKey, L"PixelOrder", Context->Identity.PixelOrder);
        /* v0.4.18 SMIA++ frame format (read-only; frameformat.c). */
        LumiaSensorAssignDetectionValue(detectionKey, L"FrameFormatStatus", (ULONG)Context->FrameFormatStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"FrameFormatStage", Context->FrameFormatStage);
        LumiaSensorAssignDetectionValue(detectionKey, L"FrameFormatModelType", Context->FrameFormatModelType);
        LumiaSensorAssignDetectionValue(detectionKey, L"FrameFormatSubtype", Context->FrameFormatSubtype);
        LumiaSensorAssignDetectionValue(detectionKey, L"FrameFormatFailedRegister", Context->FrameFormatFailedRegister);
        LumiaSensorAssignDetectionValue(detectionKey, L"FrameFormatSums",
            ((ULONG)Context->FrameFormatSumRows << 16) | Context->FrameFormatSumColumns);
        {
            UNICODE_STRING binaryName;
            RtlInitUnicodeString(&binaryName, L"FrameFormatInfo");
            (void)WdfRegistryAssignValue(detectionKey, &binaryName, REG_BINARY,
                LUMIA_FF_INFO_SIZE, Context->FrameFormatInfo);
            RtlInitUnicodeString(&binaryName, L"FrameFormatDescriptors");
            (void)WdfRegistryAssignValue(detectionKey, &binaryName, REG_BINARY,
                (ULONG)sizeof(Context->FrameFormatDescriptors), Context->FrameFormatDescriptors);
        }
        LumiaSensorAssignDetectionValue(detectionKey, L"FrameFormatDescriptorCount",
            Context->FrameFormatDescriptorCount);
        /* v0.5.4a READ-ONLY SMIA++ static information (register images + decoded W10M limits). */
        {
            const UCHAR *s = Context->StaticInfo1120;
            const UCHAR *b = Context->StaticInfo1700;
            const ULONG ss = (ULONG)sizeof(Context->StaticInfo1120);
            const ULONG bs = (ULONG)sizeof(Context->StaticInfo1700);
            UNICODE_STRING binaryName;

            LumiaSensorAssignDetectionValue(detectionKey, L"StaticInfoStatus", (ULONG)Context->StaticInfoStatus);
            LumiaSensorAssignDetectionValue(detectionKey, L"StaticInfoFailedRegister",
                Context->StaticInfoFailedRegister);
            LumiaSensorAssignDetectionValue(detectionKey, L"StaticInfoReadCount", Context->StaticInfoReadCount);
            LumiaSensorAssignDetectionValue(detectionKey, L"StaticInfoFailCount", Context->StaticInfoFailCount);
            RtlInitUnicodeString(&binaryName, L"StaticInfo1120");
            (void)WdfRegistryAssignValue(detectionKey, &binaryName, REG_BINARY, ss, Context->StaticInfo1120);
            RtlInitUnicodeString(&binaryName, L"StaticInfo1700");
            (void)WdfRegistryAssignValue(detectionKey, &binaryName, REG_BINARY, bs, Context->StaticInfo1700);
            RtlInitUnicodeString(&binaryName, L"DataFormat00C0");
            (void)WdfRegistryAssignValue(detectionKey, &binaryName, REG_BINARY,
                (ULONG)sizeof(Context->DataFormat00C0), Context->DataFormat00C0);
            LumiaSensorAssignDetectionValue(detectionKey, L"StaticInfo1B04", Context->StaticInfo1B04);
            LumiaSensorAssignDetectionValue(detectionKey, L"StaticInfo1A00",
                LumiaSensorStaticU16(Context->StaticInfo1A00, (ULONG)sizeof(Context->StaticInfo1A00), 0));
            LumiaSensorAssignDetectionValue(detectionKey, L"LaneClockTree", s[0x1138 - 0x1120]);
            LumiaSensorAssignDetectionValue(detectionKey, L"VtLanes", s[0x1139 - 0x1120]);
            LumiaSensorAssignDetectionValue(detectionKey, L"MinFll", LumiaSensorStaticU16(s, ss, 0x1140 - 0x1120));
            LumiaSensorAssignDetectionValue(detectionKey, L"MaxFll", LumiaSensorStaticU16(s, ss, 0x1142 - 0x1120));
            LumiaSensorAssignDetectionValue(detectionKey, L"MinLlp", LumiaSensorStaticU16(s, ss, 0x1144 - 0x1120));
            LumiaSensorAssignDetectionValue(detectionKey, L"MaxLlp", LumiaSensorStaticU16(s, ss, 0x1146 - 0x1120));
            LumiaSensorAssignDetectionValue(detectionKey, L"MinLineBlank",
                LumiaSensorStaticU16(s, ss, 0x1148 - 0x1120));
            LumiaSensorAssignDetectionValue(detectionKey, L"MinFrameBlank",
                LumiaSensorStaticU16(s, ss, 0x114A - 0x1120));
            LumiaSensorAssignDetectionValue(detectionKey, L"BinMinFll", LumiaSensorStaticU16(b, bs, 0x00));
            LumiaSensorAssignDetectionValue(detectionKey, L"BinMaxFll", LumiaSensorStaticU16(b, bs, 0x02));
            LumiaSensorAssignDetectionValue(detectionKey, L"BinMinLlp", LumiaSensorStaticU16(b, bs, 0x04));
            LumiaSensorAssignDetectionValue(detectionKey, L"BinMaxLlp", LumiaSensorStaticU16(b, bs, 0x06));
            LumiaSensorAssignDetectionValue(detectionKey, L"BinMinLineBlank", LumiaSensorStaticU16(b, bs, 0x08));
        }
        /* v0.5.4b Phase 1 mode table (modes.c): per wrapper index the DCC mode, op-mode bits and
         * max fps x100, and the FindSensorMode search order, for comparison with the PC model. */
        {
            const LUMIA_MODE_TABLE *t = &Context->ModeTable;
            UCHAR dcc[LUMIA_MODES_MAX_BLOCKS];
            ULONG ops[LUMIA_MODES_MAX_BLOCKS];
            ULONG fps[LUMIA_MODES_MAX_BLOCKS];
            UNICODE_STRING binaryName;
            ULONG i;

            RtlZeroMemory(dcc, sizeof(dcc));
            RtlZeroMemory(ops, sizeof(ops));
            RtlZeroMemory(fps, sizeof(fps));
            for (i = 0; i < t->Count && i < LUMIA_MODES_MAX_BLOCKS; ++i) {
                const LUMIA_MODE *m = LumiaModesGet(t, i);

                dcc[i] = m->DccMode;
                ops[i] = m->Ops;
                fps[i] = m->Fps100;
            }
            LumiaSensorAssignDetectionValue(detectionKey, L"ModeTableStatus", (ULONG)Context->ModeTableStatus);
            LumiaSensorAssignDetectionValue(detectionKey, L"ModeTableCount", t->Count);
            LumiaSensorAssignDetectionValue(detectionKey, L"ModeTableHqVideo", t->HqVideoSupported ? 1u : 0u);
            RtlInitUnicodeString(&binaryName, L"ModeTableLimits");   /* v0.5.4b: LUMIA_MODE_LIMITS */
            (void)WdfRegistryAssignValue(detectionKey, &binaryName, REG_BINARY,
                (ULONG)sizeof(Context->ModeTableLimits), &Context->ModeTableLimits);
            RtlInitUnicodeString(&binaryName, L"ModeTableDcc");
            (void)WdfRegistryAssignValue(detectionKey, &binaryName, REG_BINARY, t->Count, dcc);
            RtlInitUnicodeString(&binaryName, L"ModeTableOrder");
            (void)WdfRegistryAssignValue(detectionKey, &binaryName, REG_BINARY, t->Count, (PVOID)t->Order);
            RtlInitUnicodeString(&binaryName, L"ModeTableOps");
            (void)WdfRegistryAssignValue(detectionKey, &binaryName, REG_BINARY, t->Count * (ULONG)sizeof(ULONG), ops);
            RtlInitUnicodeString(&binaryName, L"ModeTableFps100");
            (void)WdfRegistryAssignValue(detectionKey, &binaryName, REG_BINARY, t->Count * (ULONG)sizeof(ULONG), fps);
        }
        LumiaSensorAssignDetectionValue(detectionKey, L"PlatformStatus", (ULONG)Context->PlatformStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"PlatformStage", Context->PlatformStage);
        LumiaSensorAssignDetectionValue(detectionKey, L"PlatformQueryFlags", Context->PlatformQueryFlags);
        LumiaSensorAssignDetectionValue(detectionKey, L"LastCciStatus", (ULONG)Context->LastCciStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"LastCciResult", Context->LastCciResult);
        LumiaSensorAssignDetectionValue(detectionKey, L"LastCciAddress", Context->LastCciAddress);
        LumiaSensorAssignDetectionValue(detectionKey, L"LastCciRegister", Context->LastCciRegister);
        LumiaSensorAssignDetectionValue(detectionKey, L"CciAttempts", Context->CciAttempts);
        LumiaSensorAssignDetectionValue(detectionKey, L"PoweredComponent", Context->PoweredComponent);
        LumiaSensorAssignDetectionValue(detectionKey, L"PowerActivateStatus", (ULONG)Context->PowerActivateStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"Comp0ModelId", Context->CompModelId[0]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Comp1ModelId", Context->CompModelId[1]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Comp2ModelId", Context->CompModelId[2]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Comp3ModelId", Context->CompModelId[3]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Comp0Cci", (ULONG)Context->CompCciStatus[0]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Comp1Cci", (ULONG)Context->CompCciStatus[1]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Comp2Cci", (ULONG)Context->CompCciStatus[2]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Comp3Cci", (ULONG)Context->CompCciStatus[3]);
        LumiaSensorAssignDetectionValue(detectionKey, L"ConnectionCount", Context->ConnectionResourceCount);
        LumiaSensorAssignDetectionValue(detectionKey, L"Conn0Kind", Context->ConnKind[0]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Conn0IdLow", Context->ConnIdLow[0]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Conn0IdHigh", Context->ConnIdHigh[0]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Conn1Kind", Context->ConnKind[1]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Conn1IdLow", Context->ConnIdLow[1]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Conn1IdHigh", Context->ConnIdHigh[1]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Conn2Kind", Context->ConnKind[2]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Conn2IdLow", Context->ConnIdLow[2]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Conn3Kind", Context->ConnKind[3]);
        LumiaSensorAssignDetectionValue(detectionKey, L"ResetGpioIndex", Context->ResetGpioIndex);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio0Model", Context->GpioModelId[0]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio1Model", Context->GpioModelId[1]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio2Model", Context->GpioModelId[2]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio3Model", Context->GpioModelId[3]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio4Model", Context->GpioModelId[4]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio5Model", Context->GpioModelId[5]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio6Model", Context->GpioModelId[6]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio7Model", Context->GpioModelId[7]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio8Model", Context->GpioModelId[8]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio9Model", Context->GpioModelId[9]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio0Cci", (ULONG)Context->GpioCciStatus[0]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio9Cci", (ULONG)Context->GpioCciStatus[9]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio4Cci", (ULONG)Context->GpioCciStatus[4]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Gpio8Cci", (ULONG)Context->GpioCciStatus[8]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Rail0Status", (ULONG)Context->RailEnableStatus[0]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Rail1Status", (ULONG)Context->RailEnableStatus[1]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Rail2Status", (ULONG)Context->RailEnableStatus[2]);
        LumiaSensorAssignDetectionValue(detectionKey, L"Rail3Status", (ULONG)Context->RailEnableStatus[3]);
        LumiaSensorAssignDetectionValue(detectionKey, L"GpioWriteStatus", (ULONG)Context->GpioWriteStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"Ps0Status", (ULONG)Context->Ps0Status);
        LumiaSensorAssignDetectionValue(detectionKey, L"CciOpenStatus", (ULONG)Context->CciOpenStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"CciCloseStatus", (ULONG)Context->CciCloseStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"CciInitStatus", (ULONG)Context->CciInitStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"MclkMapStatus", (ULONG)Context->MclkMapStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"Mclk0Cbcr", Context->Mclk0Cbcr);
        LumiaSensorAssignDetectionValue(detectionKey, L"Mclk0CmdRcgr", Context->Mclk0CmdRcgr);
        LumiaSensorAssignDetectionValue(detectionKey, L"Mclk0CfgRcgr", Context->Mclk0CfgRcgr);
        LumiaSensorAssignDetectionValue(detectionKey, L"CciClkCbcr", Context->CciClkCbcr);
        LumiaSensorAssignDetectionValue(detectionKey, L"CciAhbCbcr", Context->CciAhbCbcr);
        LumiaSensorAssignDetectionValue(detectionKey, L"FoundCciIndex", Context->FoundCciIndex);
        LumiaSensorAssignDetectionValue(detectionKey, L"TlmmMapStatus", (ULONG)Context->TlmmMapStatus);
        {
            /* Same order as g_LumiaTlmmPins in platform.c. */
            static const PCWSTR cfgNames[LUMIA_TLMM_PIN_COUNT] = {
                L"Tlmm013Cfg", L"Tlmm017Cfg", L"Tlmm018Cfg", L"Tlmm019Cfg", L"Tlmm020Cfg",
                L"Tlmm021Cfg", L"Tlmm092Cfg", L"Tlmm091Cfg", L"Tlmm102Cfg", L"Tlmm106Cfg",
                L"Tlmm104Cfg", L"Tlmm105Cfg", L"Tlmm012Cfg", L"Tlmm008Cfg"
            };
            static const PCWSTR ioNames[LUMIA_TLMM_PIN_COUNT] = {
                L"Tlmm013Io", L"Tlmm017Io", L"Tlmm018Io", L"Tlmm019Io", L"Tlmm020Io",
                L"Tlmm021Io", L"Tlmm092Io", L"Tlmm091Io", L"Tlmm102Io", L"Tlmm106Io",
                L"Tlmm104Io", L"Tlmm105Io", L"Tlmm012Io", L"Tlmm008Io"
            };
            ULONG pin;
            for (pin = 0; pin < LUMIA_TLMM_PIN_COUNT; ++pin) {
                LumiaSensorAssignDetectionValue(detectionKey, cfgNames[pin], Context->TlmmCfg[pin]);
                LumiaSensorAssignDetectionValue(detectionKey, ioNames[pin], Context->TlmmIo[pin]);
            }
        }
        LumiaSensorAssignDetectionValue(detectionKey, L"ModelIdReread", Context->ModelIdReread);
        LumiaSensorAssignDetectionValue(detectionKey, L"IdReg0016", Context->IdReg0016);
        LumiaSensorAssignDetectionValue(detectionKey, L"IdReg0004", Context->IdReg0004);
        LumiaSensorAssignDetectionValue(detectionKey, L"AvsProbeArmedSeen", Context->AvsProbeArmedSeen);
        LumiaSensorAssignDetectionValue(detectionKey, L"AvsProbeActive", Context->AvsProbeActive);
        LumiaSensorAssignDetectionValue(detectionKey, L"AvsArmReadStatus", Context->AvsArmReadStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"AvsHoldPower", Context->AvsHoldPower);
        LumiaSensorAssignDetectionValue(detectionKey, L"PowerHeld", Context->PowerHeld);
        LumiaSensorAssignDetectionValue(detectionKey, L"PowerHeldReleases", Context->PowerHeldReleases);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamStage", Context->StreamStage);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamGateReason", Context->StreamGateReason);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamBurstsWritten", Context->StreamBurstsWritten);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamFailIndex", Context->StreamFailIndex);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamFailRegister", Context->StreamFailRegister);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamFailCciStatus", Context->StreamFailCciStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamModeSelectBefore", Context->StreamModeSelectBefore);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamFrameLength", Context->StreamFrameLength);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamLineLength", Context->StreamLineLength);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamCoarseIntegration", Context->StreamCoarseIntegration);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamFrameCountBefore", Context->StreamFrameCountBefore);
        {
            static const PCWSTR frameNames[LUMIA_STREAM_SAMPLE_COUNT] = {
                L"StreamFrame0", L"StreamFrame1", L"StreamFrame2", L"StreamFrame3",
                L"StreamFrame4", L"StreamFrame5", L"StreamFrame6", L"StreamFrame7",
                L"StreamFrame8", L"StreamFrame9"
            };
            ULONG frame;
            for (frame = 0; frame < LUMIA_STREAM_SAMPLE_COUNT; ++frame) {
                LumiaSensorAssignDetectionValue(detectionKey, frameNames[frame], Context->StreamFrameCount[frame]);
            }
        }
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamModeSelectOn", Context->StreamModeSelectOn);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamModeSelectAfterStop", Context->StreamModeSelectAfterStop);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamFrameCountAfterStop", Context->StreamFrameCountAfterStop);
        LumiaSensorAssignDetectionValue(detectionKey, L"StreamStopStatus", Context->StreamStopStatus);
        LumiaSensorAssignDetectionValue(detectionKey, L"SurveyCount", Context->SurveyCount);
        {
            static const PCWSTR surveyNames[LUMIA_SENSOR_SURVEY_MAX] = {
                L"Survey00", L"Survey01", L"Survey02", L"Survey03",
                L"Survey04", L"Survey05", L"Survey06", L"Survey07",
                L"Survey08", L"Survey09", L"Survey10", L"Survey11",
                L"Survey12", L"Survey13", L"Survey14", L"Survey15"
            };
            ULONG hit;
            for (hit = 0; hit < LUMIA_SENSOR_SURVEY_MAX; ++hit) {
                LumiaSensorAssignDetectionValue(detectionKey, surveyNames[hit], Context->SurveyHit[hit]);
            }
        }
        LumiaSensorAssignDetectionValue(detectionKey, L"Mclk13Ones", Context->Mclk13Ones);
        LumiaSensorAssignDetectionValue(detectionKey, L"Sda17Ones", Context->Sda17Ones);
        LumiaSensorAssignDetectionValue(detectionKey, L"Scl18Ones", Context->Scl18Ones);
        WdfRegistryClose(detectionKey);
    }
    else {
        LUMIA_SENSOR_LOG(DPFLTR_WARNING_LEVEL, "Detection registry key create failed: 0x%08X\n", status);
    }
    WdfRegistryClose(deviceKey);
}

/*
 * v0.2.23 READ-ONLY CCI bus survey (CCI must already be open). For both CCI
 * contexts (context 0 -> master 0, context 1 -> master 1 as opened above), probe
 * every 8-bit write address 0x02..0xFE with a single 1-byte read of register 0x00
 * using 8-BIT register addressing: the only byte sent after the slave address is the
 * register pointer, so no device ever receives a data byte. Records each ACK.
 */
static
void
LumiaSensorBusSurvey(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    ULONG master;
    ULONG address;
    BOOLEAN savedOverride = Context->UseCciIndexOverride;
    USHORT savedIndex = Context->CciIndexOverride;
    NTSTATUS savedCciStatus = Context->LastCciStatus;

    PAGED_CODE();

    Context->SurveyCount = 0;
    RtlZeroMemory(Context->SurveyHit, sizeof(Context->SurveyHit));
    Context->CciSingleShot = TRUE;
    Context->UseCciIndexOverride = TRUE;

    for (master = 0; master < 2; ++master) {
        Context->CciIndexOverride = (USHORT)master;
        for (address = 0x02; address <= 0xFE; address += 2) {
            UCHAR value = 0;
            if (NT_SUCCESS(LumiaSensorCciRead(
                    Context,
                    (UCHAR)address,
                    0x0000,
                    LUMIA_CAMERA_CCI_FLAG_8_BIT_REGISTER,
                    1,
                    &value))) {
                if (Context->SurveyCount < LUMIA_SENSOR_SURVEY_MAX) {
                    Context->SurveyHit[Context->SurveyCount] =
                        (master << 24) | (address << 16) | value;
                }
                ++Context->SurveyCount;
                LUMIA_SENSOR_LOG(
                    DPFLTR_INFO_LEVEL,
                    "CCI survey: master %lu addr 0x%02lX ACK reg0=0x%02X\n",
                    master,
                    address,
                    value);
            }
        }
    }

    Context->CciSingleShot = FALSE;
    Context->UseCciIndexOverride = savedOverride;
    Context->CciIndexOverride = savedIndex;
    Context->LastCciStatus = savedCciStatus;
}

static
NTSTATUS
LumiaSensorProbeWithPower(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    ULONG component;
    NTSTATUS status = STATUS_NO_SUCH_DEVICE;
    LARGE_INTEGER settle;
    LARGE_INTEGER mclkSettle;

    PAGED_CODE();

    Context->PoweredComponent = LUMIA_CAMERA_POWER_NONE;
    Context->ResetGpioIndex = LUMIA_CAMERA_POWER_NONE;
    Context->FoundCciIndex = LUMIA_CAMERA_POWER_NONE;
    Context->UseCciIndexOverride = FALSE;
    /* Negative = relative interval, in 100 ns units. */
    settle.QuadPart = -((LONGLONG)LUMIA_CAMERA_POWER_SETTLE_MS * 10 * 1000);
    mclkSettle.QuadPart = -((LONGLONG)LUMIA_CAMERA_MCLK_SETTLE_MS * 10 * 1000);

    /* Force the ACPI _PS0 first: it writes a D0 power request to the PEP (PEP0.FLD0),
     * which brings up the camera device clocks (incl. MCLK) if our WDF D0 did not. */
    Context->Ps0Status = LumiaSensorForcePs0(Context);
    KeDelayExecutionThread(KernelMode, FALSE, &settle);

    /* Wake the platform device (PoFx DeviceActivate; ref-counted, released below). */
    Context->PowerActivateStatus =
        LumiaSensorPlatformCommand(Context, LUMIA_CAMERA_COMMAND_DEVICE_ACTIVATE, 0, FALSE);

    /*
     * Send 0x232027 for CSIDs 0,1,2,3 cumulatively (unchanged since v0.2.16; prior builds
     * tried {0,1,2} and {0,1,3}). v0.4.11 CORRECTION: earlier comments here called this a
     * rail/clock "power enable" whose descriptor reaches the PEP. That is wrong. 0x232027 is
     * IOCTL_KMD_CAMERA_PLATFORM_CSI_CLK_MUX_CONFIG: the ARM64 platform (FUN_140009000 select
     * writer, FUN_140009150 enable writer) writes only the CAMSS-top CSI clock-mux registers
     * 0xFDA00020..0x47 and powers nothing (CSI_CLOCK_MUX_CONFIG.md). The MCLK/sensor power on
     * WOA comes from the CAMS D0 package applied by the PEP. The sweep is kept because the
     * detection path that follows is the one verified on hardware. RailEnableStatus[k] is the
     * raw return for CSID k.
     */
    for (component = 0; component < LUMIA_CAMERA_POWER_COMPONENT_COUNT; ++component) {
        Context->RailEnableStatus[component] =
            LumiaSensorPlatformCommand(
                Context, LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_CONFIG, component, TRUE);
    }
    KeDelayExecutionThread(KernelMode, FALSE, &settle);
    /* Give the MMCC camera MCLK/PLL time to lock before the first CCI read. */
    KeDelayExecutionThread(KernelMode, FALSE, &mclkSettle);

    /*
     * v0.2.19.0: bring up the CCI controller before any read. Every CCI read has
     * returned GENERAL ERROR across all versions, which points at the CCI transport
     * itself (not the sensor). 0x23203F is the platform's one-time CCI-controller
     * init; the real stack issues it before using the bus. Harmless if already done.
     */
    /*
     * v0.2.22: OPEN the platform CCI HAL first (0x232003). This is the only thing
     * that populates the CCI read contexts and initializes the CCI hardware; the
     * real camera core does it, the WoA stub core never does, and through v0.2.21
     * neither did we -- so every CCI read failed at the platform's null-context
     * guard without reaching the bus. Context 0 -> CCI master 0 (GPIO17/18, the
     * rear sensor's camera index 0), context 1 -> CCI master 1 (GPIO19/20).
     */
    Context->CciOpenStatus = LumiaSensorCciOpen(
        Context, LUMIA_CCI_ID_MASTER0_QUEUE0, LUMIA_CCI_ID_MASTER1_QUEUE0);
    KeDelayExecutionThread(KernelMode, FALSE, &settle);

    Context->CciInitStatus =
        LumiaSensorPlatformCommand(Context, LUMIA_CAMERA_COMMAND_CCI_INIT, 0, FALSE);
    KeDelayExecutionThread(KernelMode, FALSE, &settle);

    /*
     * READ-ONLY MMCC probe (v0.2.17.0). After our full power-up attempt (PS0 +
     * DeviceActivate + all rail components), read the documented camss_mclk0 CBCR
     * and RCG registers to observe whether the sensor master clock is actually
     * running. No register is written. CBCR bit0 = branch enabled, bit31 = CLK_OFF
     * (1 => clock stopped). This tells us if the address is valid and whether the
     * MCLK is off under WoA despite our sequence (the expected blocker).
     */
    (void)LumiaSensorReadMclkRegisters(Context);

    /*
     * Cumulative GPIO sweep: drive GPIO 0 high, then add 1, 2, ... keeping each high,
     * reading after every addition. Single-GPIO-at-a-time (v0.2.10.0) did not wake the
     * sensor (though it did blink the flash LED - the writes reach real pins), so the
     * sensor likely needs several GPIOs held high together (reset + MCLK/LDO enables).
     * GpioModelId[k] = model after GPIOs 0..k are all high. Uses only the platform's
     * recovered GPIO-write command (0x232017) on its own camera-subsystem pins.
     */
    for (component = 0; component < LUMIA_SENSOR_GPIO_COUNT; ++component) {
        NTSTATUS writeStatus = LumiaSensorGpioWrite(Context, component, 1); /* accumulate */
        if (component == 0) {
            Context->GpioWriteStatus = writeStatus;
        }
        KeDelayExecutionThread(KernelMode, FALSE, &settle);

        status = LumiaSensorProbe(Context);
        Context->GpioModelId[component] = Context->Identity.ModelId;
        Context->GpioCciStatus[component] = Context->LastCciStatus;

        if (NT_SUCCESS(status) && Context->Identity.ModelId != 0) {
            Context->ResetGpioIndex = component;
            LUMIA_SENSOR_LOG(
                DPFLTR_INFO_LEVEL,
                "Sensor answered after driving GPIOs 0..%lu high: model=0x%04X\n",
                component,
                Context->Identity.ModelId);
            break;
        }
    }

    /*
     * v0.2.21: the sweep used CCI context 0 (the original rear driver's index). If
     * nothing answered, try CCI context 1 once with all GPIOs still high, in case a
     * sensor sits on the other CCI master.
     */
    if (Context->ResetGpioIndex == LUMIA_CAMERA_POWER_NONE) {
        Context->UseCciIndexOverride = TRUE;
        Context->CciIndexOverride = 1;
        status = LumiaSensorProbe(Context);
        if (NT_SUCCESS(status) && Context->Identity.ModelId != 0) {
            Context->FoundCciIndex = 1;
            Context->ResetGpioIndex = LUMIA_SENSOR_GPIO_COUNT - 1;
        }
        Context->UseCciIndexOverride = FALSE;
    }
    else {
        Context->FoundCciIndex = 0;
    }

    /*
     * v0.2.23: if a device answered, confirm it -- re-read 0x0000 (consistency) and
     * read SMIA++ sensor_model_id 0x0016 (16-bit) and smia_version 0x0004 (8-bit) on
     * the same CCI context. These are reads of a device that already ACKed 16-bit
     * register reads, so no new device type is addressed.
     */
    Context->ModelIdReread = 0xFFFFFFFF;
    Context->IdReg0016 = 0xFFFFFFFF;
    Context->IdReg0004 = 0xFFFFFFFF;
    if (Context->Identity.Detected && Context->FoundCciIndex != LUMIA_CAMERA_POWER_NONE) {
        UCHAR bytes[2];
        Context->UseCciIndexOverride = TRUE;
        Context->CciIndexOverride = (USHORT)Context->FoundCciIndex;
        RtlZeroMemory(bytes, sizeof(bytes));
        if (NT_SUCCESS(LumiaSensorCciRead(Context, Context->Identity.ScanAddress, 0x0000,
                LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2, bytes))) {
            Context->ModelIdReread = ((ULONG)bytes[0] << 8) | bytes[1];
        }
        RtlZeroMemory(bytes, sizeof(bytes));
        if (NT_SUCCESS(LumiaSensorCciRead(Context, Context->Identity.ScanAddress, 0x0016,
                LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2, bytes))) {
            Context->IdReg0016 = ((ULONG)bytes[0] << 8) | bytes[1];
        }
        RtlZeroMemory(bytes, sizeof(bytes));
        if (NT_SUCCESS(LumiaSensorCciRead(Context, Context->Identity.ScanAddress, 0x0004,
                LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 1, bytes))) {
            Context->IdReg0004 = bytes[0];
        }
        Context->UseCciIndexOverride = FALSE;
    }

    /* v0.2.23: read-only survey of every address on both CCI masters. */
    LumiaSensorBusSurvey(Context);

    /*
     * v0.3.0: sensor stream test (FIRST REGISTER WRITES). Runs only on the rear node
     * and only when the identity read above matches the exact module the generated
     * tables belong to (see stream.c for the gate and provenance).
     */
    LumiaSensorStreamTest(Context);

    /* READ-ONLY pinmux/pad probe while everything is still powered and driven. */
    (void)LumiaSensorReadTlmm(Context);

    /*
     * v0.4.3: ALWAYS tear the power-up down here. The v0.4.2 hold-power test (keep this
     * state for AVStream) did not fix the ISPIF reset timeout on device, and holding the
     * swept GPIOs high kept the flash LED lit continuously. Never hold the sweep state.
     */
    Context->PowerHeld = TRUE;
    LumiaSensorReleasePower(Context);

    if (Context->ResetGpioIndex == LUMIA_CAMERA_POWER_NONE) {
        LUMIA_SENSOR_LOG(
            DPFLTR_WARNING_LEVEL,
            "No sensor answer across the GPIO sweep (role=%d); reset may need the "
            "opposite polarity, several GPIOs together, or a different rail set\n",
            Context->Role);
    }
    return status;
}

/*
 * Tears down the power-up done in LumiaSensorProbeWithPower (unchanged order from
 * v0.3.0: GPIOs low, CCI close, CSI_CLK_MUX_RELEASE 3..0, DeviceDeactivate). No-op when
 * nothing is held.
 */
_Use_decl_annotations_
VOID
LumiaSensorReleasePower(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    ULONG gpio;

    PAGED_CODE();

    if (!Context->PowerHeld) {
        return;
    }

    /* Restore every GPIO low before powering down. */
    for (gpio = 0; gpio < LUMIA_SENSOR_GPIO_COUNT; ++gpio) {
        (void)LumiaSensorGpioWrite(Context, gpio, 0);
    }

    /* Release the CCI HAL handles opened above (ref-counted; last close de-inits). */
    Context->CciCloseStatus =
        LumiaSensorPlatformCommand(Context, LUMIA_CAMERA_COMMAND_CCI_CLOSE, 0, FALSE);

    /* Release the CSI clock-mux for CSIDs 3,2,1,0 (the last release writes every mux enable
     * bit to 0 [V ARM64 FUN_1400093e8]), then idle the platform device. v0.4.11 re-applies
     * the W10M mux state at AVS sensor open (csimux.c). */
    (void)LumiaSensorPlatformCommand(Context, LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_RELEASE, 3, TRUE);
    (void)LumiaSensorPlatformCommand(Context, LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_RELEASE, 2, TRUE);
    (void)LumiaSensorPlatformCommand(Context, LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_RELEASE, 1, TRUE);
    (void)LumiaSensorPlatformCommand(Context, LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_RELEASE, 0, TRUE);
    (void)LumiaSensorPlatformCommand(Context, LUMIA_CAMERA_COMMAND_DEVICE_DEACTIVATE, 0, FALSE);

    Context->PowerHeld = FALSE;
    ++Context->PowerHeldReleases;
}

/*
 * v0.5.3: which platform GPIO indices the AVS session drives high. Default: every index except the
 * flash LED lines 6 and 7 (LUMIA_SENSOR_FLASH_GPIO_MASK, [V] from the W10M flash drivers). The
 * registry value Parameters\SessionGpioMask overrides it without a rebuild (0x3FF = the v0.5.0..
 * v0.5.2 behaviour, flash lit while the camera is open). Read once per D0 entry; reads only.
 */
static
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaSensorReadSessionGpioMask(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    WDFKEY key = NULL;
    UNICODE_STRING name;
    ULONG mask = LUMIA_SENSOR_SESSION_GPIO_MASK_DEFAULT;
    NTSTATUS status;

    PAGED_CODE();

    status = WdfDriverOpenParametersRegistryKey(
        WdfGetDriver(), KEY_READ, WDF_NO_OBJECT_ATTRIBUTES, &key);
    if (NT_SUCCESS(status)) {
        ULONG value = 0;
        RtlInitUnicodeString(&name, L"SessionGpioMask");
        status = WdfRegistryQueryULong(key, &name, &value);
        if (NT_SUCCESS(status)) {
            mask = value & ((1u << LUMIA_SENSOR_GPIO_COUNT) - 1u);
        }
        WdfRegistryClose(key);
    }
    Context->SessionGpioMaskReadStatus = (ULONG)status;
    Context->SessionGpioMask = mask;
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorEvtD0Entry(
    WDFDEVICE Device,
    WDF_POWER_DEVICE_STATE PreviousState
    )
{
    PLUMIA_SENSOR_DEVICE_CONTEXT context = LumiaSensorGetContext(Device);
    NTSTATUS status;

    PAGED_CODE();
    UNREFERENCED_PARAMETER(PreviousState);

    status = LumiaSensorAcquirePlatform(context);
    if (!NT_SUCCESS(status)) {
        LUMIA_SENSOR_LOG(
            DPFLTR_WARNING_LEVEL,
            "Platform acquisition failed: 0x%08X; sensor interface remains disabled\n",
            status);
        LumiaSensorRecordIdentity(context, status);
        return STATUS_SUCCESS;
    }

    /*
     * Only the rear node actuates power/GPIO this build. The three sensor nodes
     * share the platform's rails and GPIOs, so running the sweep on all three lets
     * them trample each other's state (the flash blinking once per node confirmed
     * all three ran). Isolating the rear removes that confounder.
     */
    /*
     * v0.4.0: the rear interface (verified AVStream GUID) is exposed ONLY after a
     * one-shot arm was consumed (cleared + flushed first), so AVStream reaches the probe
     * dispatcher at most once per explicit arming. Without an arm nothing is exposed.
     * v0.4.2: the arm is consumed BEFORE the power-up so the power-up knows whether to
     * hold its state for AVStream (AvsHoldPower); the interface is still enabled after.
     */
    if (context->Role == LumiaSensorRear) {
        LumiaSensorReadOrientationConfig(context);   /* v0.5.3: before AVS can query cmd 0x14 */
        LumiaSensorReadSessionGpioMask(context);     /* v0.5.3: before AVS can open a session */
    }

    context->AvsHoldPower = FALSE;
    if (context->Role == LumiaSensorRear && context->InterfaceCreated &&
        !context->AvsProbeActive && LumiaAvsProbeConsumeArm(context)) {
        context->AvsHoldPower = TRUE;
    }

    if (context->Role == LumiaSensorRear) {
        status = LumiaSensorProbeWithPower(context);
    } else {
        status = STATUS_SUCCESS;
    }

    if (context->AvsHoldPower) {
        context->MuxShutdown = FALSE;   /* v0.4.11: AVS not connected yet; no lock needed */
        context->AvsProbeActive = TRUE;
        WdfDeviceSetDeviceInterfaceState(
            Device,
            context->SensorInterfaceGuid,
            NULL,
            TRUE);
        context->InterfaceEnabled = TRUE;
        LUMIA_SENSOR_LOG(
            DPFLTR_INFO_LEVEL,
            "AVS probe armed: rear sensor interface enabled for AVStream\n");
    }
    LumiaSensorRecordIdentity(context, status);

    /* Preserve a running diagnostic device even when no sensor responds. */
    return STATUS_SUCCESS;
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorEvtD0Exit(
    WDFDEVICE Device,
    WDF_POWER_DEVICE_STATE TargetState
    )
{
    PLUMIA_SENSOR_DEVICE_CONTEXT context = LumiaSensorGetContext(Device);

    PAGED_CODE();
    UNREFERENCED_PARAMETER(TargetState);

    if (context->InterfaceCreated && context->InterfaceEnabled) {
        WdfDeviceSetDeviceInterfaceState(
            Device,
            context->SensorInterfaceGuid,
            NULL,
            FALSE);
        context->InterfaceEnabled = FALSE;
    }
    /* v0.4.11: release a still-held CSI clock-mux (W10M close order) and block new opens
     * BEFORE the mux registers are unmapped. v0.4.4: stop ISPIF sampling and unmap before
     * the ISP clocks are released. v0.4.3: undo the ISP clock activation; v0.4.2: drop any
     * held platform power. v0.5.0: first stop a running session stream and drop the session
     * power (GPIOs, CCI), so nothing streams into a powered-down receiver. */
    if (context->SessionLock != NULL) {
        WdfWaitLockAcquire(context->SessionLock, NULL);
        LumiaSensorSessionStreamStop(context);
        LumiaSensorSessionPowerDown(context);
        WdfWaitLockRelease(context->SessionLock);
    }
    LumiaCsiMuxRelease(context);
    LumiaIspifProbeRelease(context);
    LumiaIspClockRelease(context);
    LumiaSensorReleasePower(context);
    context->AvsProbeActive = FALSE;
    context->AvsHoldPower = FALSE;
    context->Identity.Detected = FALSE;
    return STATUS_SUCCESS;
}

_Use_decl_annotations_
NTSTATUS
LumiaSensorEvtReleaseHardware(
    WDFDEVICE Device,
    WDFCMRESLIST ResourcesTranslated
    )
{
    PLUMIA_SENSOR_DEVICE_CONTEXT context = LumiaSensorGetContext(Device);

    PAGED_CODE();
    UNREFERENCED_PARAMETER(ResourcesTranslated);

    if (context->InterfaceCreated && context->InterfaceEnabled) {
        WdfDeviceSetDeviceInterfaceState(
            Device,
            context->SensorInterfaceGuid,
            NULL,
            FALSE);
        context->InterfaceEnabled = FALSE;
    }
    /* v0.5.0: never leave the sensor streaming or the session power held past release. */
    if (context->SessionLock != NULL) {
        WdfWaitLockAcquire(context->SessionLock, NULL);
        LumiaSensorSessionStreamStop(context);
        LumiaSensorSessionPowerDown(context);
        WdfWaitLockRelease(context->SessionLock);
    }
    LumiaCsiUnmapResources(context);
    LumiaSensorReleasePlatform(context);
    return STATUS_SUCCESS;
}

/*
 * v0.5.0 AVS session power (cmd 0x00 open / cmd 0x01 close). Holds exactly the power state that
 * detection verified for the stream test on this phone (sensor answers on CCI master 1 with
 * GPIOs 0..ResetGpioIndex high; frame counter advanced on every boot [HW]): PS0, CCI open (both
 * masters), CCI init, the detected GPIO set, then a read-only identity check. DeviceActivate and
 * the CSI clock-mux are already sent by the open hook (csimux.c) just before this.
 * v0.5.0..v0.5.2 held the whole swept set, which lit the flash LED from AVS open to close [HW,
 * v0.4.2 and the 2026-12-02 Camera-app run]; v0.5.3 skips the flash lines 6 and 7
 * (SessionGpioMask). Caller holds SessionLock; PASSIVE_LEVEL.
 */
_Use_decl_annotations_
VOID
LumiaSensorSessionPowerUp(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    LARGE_INTEGER settle;
    LARGE_INTEGER mclkSettle;
    ULONG gpio;
    UCHAR bytes[2];

    PAGED_CODE();

    if (Context->Role != LumiaSensorRear || Context->SessionPowered) {
        return;
    }
    if (!Context->Identity.Detected ||
        Context->FoundCciIndex == LUMIA_CAMERA_POWER_NONE ||
        Context->ResetGpioIndex == LUMIA_CAMERA_POWER_NONE ||
        Context->ResetGpioIndex >= LUMIA_SENSOR_GPIO_COUNT) {
        Context->SessionPowerStage = 0;
        return;
    }
    ++Context->SessionPowerCount;
    settle.QuadPart = -((LONGLONG)LUMIA_CAMERA_POWER_SETTLE_MS * 10 * 1000);
    mclkSettle.QuadPart = -((LONGLONG)LUMIA_CAMERA_MCLK_SETTLE_MS * 10 * 1000);

    Context->SessionPs0Status = LumiaSensorForcePs0(Context);
    Context->SessionPowerStage = 1;
    KeDelayExecutionThread(KernelMode, FALSE, &settle);
    KeDelayExecutionThread(KernelMode, FALSE, &mclkSettle);

    Context->SessionCciOpenStatus = LumiaSensorCciOpen(
        Context, LUMIA_CCI_ID_MASTER0_QUEUE0, LUMIA_CCI_ID_MASTER1_QUEUE0);
    Context->SessionPowerStage = 2;
    KeDelayExecutionThread(KernelMode, FALSE, &settle);

    Context->SessionCciInitStatus =
        LumiaSensorPlatformCommand(Context, LUMIA_CAMERA_COMMAND_CCI_INIT, 0, FALSE);
    Context->SessionPowerStage = 3;
    KeDelayExecutionThread(KernelMode, FALSE, &settle);

    /* v0.5.3: the detected set minus the flash LED lines (SessionGpioMask; see
     * LumiaSensorReadSessionGpioMask). Before v0.5.3 indices 6 and 7 were held high here too,
     * which kept the flash lit for as long as the camera was open [HW]. */
    Context->SessionGpioCount = 0;
    for (gpio = 0; gpio <= Context->ResetGpioIndex; ++gpio) {
        if ((Context->SessionGpioMask & (1u << gpio)) == 0) {
            continue;
        }
        (void)LumiaSensorGpioWrite(Context, gpio, 1);
        ++Context->SessionGpioCount;
    }
    Context->SessionPowerStage = 4;
    Context->SessionPowered = TRUE;
    KeDelayExecutionThread(KernelMode, FALSE, &settle);

    /* The session talks to the sensor on the CCI master detection found (1 on this phone). */
    Context->SessionSavedOverride = Context->UseCciIndexOverride;
    Context->SessionSavedIndex = Context->CciIndexOverride;
    Context->UseCciIndexOverride = TRUE;
    Context->CciIndexOverride = (USHORT)Context->FoundCciIndex;

    Context->SessionModelId = 0xFFFFFFFF;
    RtlZeroMemory(bytes, sizeof(bytes));
    if (NT_SUCCESS(LumiaSensorCciRead(Context, Context->Identity.ScanAddress, 0x0000,
            LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2, bytes))) {
        Context->SessionModelId = ((ULONG)bytes[0] << 8) | bytes[1];
    }
    Context->SessionPowerStage = (Context->SessionModelId == Context->Identity.ModelId) ? 5u : 0xEu;
    LUMIA_SENSOR_LOG(DPFLTR_INFO_LEVEL, "Session power: stage=%lu model=0x%lX gpios=%lu\n",
        Context->SessionPowerStage, Context->SessionModelId, Context->SessionGpioCount);
}

_Use_decl_annotations_
VOID
LumiaSensorSessionPowerDown(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    ULONG gpio;

    PAGED_CODE();

    if (!Context->SessionPowered) {
        return;
    }
    ++Context->SessionPowerDownCount;
    /* Same teardown order as LumiaSensorReleasePower: GPIOs low, then CCI close. The open hook's
     * mux release / DeviceDeactivate (csimux.c) follow at cmd 0x01. */
    for (gpio = 0; gpio < LUMIA_SENSOR_GPIO_COUNT; ++gpio) {
        (void)LumiaSensorGpioWrite(Context, gpio, 0);
    }
    (void)LumiaSensorPlatformCommand(Context, LUMIA_CAMERA_COMMAND_CCI_CLOSE, 0, FALSE);
    Context->UseCciIndexOverride = Context->SessionSavedOverride;
    Context->CciIndexOverride = Context->SessionSavedIndex;
    Context->SessionPowered = FALSE;
}
