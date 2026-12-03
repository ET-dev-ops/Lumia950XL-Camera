/*
 * v0.4.18 SMIA++ frame-format descriptors -> CAMIF window (sensor cmd 0x16)
 * (reverse-engineering/reports/VFE_CAMIF_SENSOR_GEOMETRY.md, section 3).
 *
 * READ-ONLY. Reads 0x0040 (model type), 0x0041 (descriptor counts) and the descriptors through
 * LumiaSensorCciRead. Nothing is written to the sensor.
 *
 * The parse is a line-for-line port of the W10M rear sensor FUN_004107d8, checked against its
 * ARM32 assembly (004107d8_FUN_004107d8.asm.txt). It keeps W10M's quirks so the numbers match the
 * original driver:
 *  - after the visible column block, a descriptor is "black right" when its 32-bit code nibble is 3
 *    or when its COUNT equals 4 (W10M compares the masked count, r4, with 4);
 *  - before the visible column block, "black left" is code 3 or a 32-bit code nibble of 4;
 *  - a dummy row after the visible block, once a dummy row was seen, adds to +0x18 (W10M);
 *  - model type 2 reads overlapping 16-bit pairs (columns stride 2, rows stride 4, from 0x0060).
 * Not ported: W10M's 0x00C1 data-format scan and its per-orientation 0x0006 reads (0x0101 = 1, 2, 3,
 * then 0). v0.5.3 writes 0x0101 at session start instead (stream.c, LumiaSensorReadOrientationConfig).
 * Deliberate difference: any failed read invalidates the whole result (W10M keeps partial counts),
 * so cmd 0x16 then falls back to the v0.4.17 zero reply.
 */
#include "lumia_sensor.h"
#include "lumia_dcc_tables.h"

/* W10M sensor-info u32 fields inside the 0x1C-byte block. */
#define LUMIA_FF_BLACK_FLAG   0x04u
#define LUMIA_FF_ORDER        0x0Cu
#define LUMIA_FF_DUMMY2_FLAG  0x14u

static
VOID
LumiaFfSetU32(
    _Inout_updates_bytes_(LUMIA_FF_INFO_SIZE) UCHAR *Info,
    _In_ ULONG Offset,
    _In_ ULONG Value
    )
{
    Info[Offset + 0] = (UCHAR)(Value & 0xFF);
    Info[Offset + 1] = (UCHAR)((Value >> 8) & 0xFF);
    Info[Offset + 2] = (UCHAR)((Value >> 16) & 0xFF);
    Info[Offset + 3] = (UCHAR)((Value >> 24) & 0xFF);
}

static
ULONG
LumiaFfGetU32(
    _In_reads_bytes_(LUMIA_FF_INFO_SIZE) const UCHAR *Info,
    _In_ ULONG Offset
    )
{
    return (ULONG)Info[Offset] | ((ULONG)Info[Offset + 1] << 8) |
        ((ULONG)Info[Offset + 2] << 16) | ((ULONG)Info[Offset + 3] << 24);
}

static
VOID
LumiaFfAdd(
    _Inout_updates_bytes_(LUMIA_FF_INFO_SIZE) UCHAR *Info,
    _In_ ULONG Offset,
    _In_ ULONG Count
    )
{
    Info[Offset] = (UCHAR)((Info[Offset] + Count) & 0xFF);   /* W10M ldrb/add/strb */
}

static
NTSTATUS
LumiaFfRead(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ UCHAR SlaveAddress,
    _In_ USHORT Register,
    _In_ USHORT Length,
    _Out_ PULONG Value
    )
{
    UCHAR data[2] = { 0 };
    NTSTATUS status;

    *Value = 0;
    status = LumiaSensorCciRead(
        Context, SlaveAddress, Register, LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, Length, data);
    if (!NT_SUCCESS(status)) {
        Context->FrameFormatFailedRegister = Register;
        return status;
    }
    *Value = (Length == 2) ? (((ULONG)data[0] << 8) | data[1]) : data[0];
    return STATUS_SUCCESS;
}

/* One descriptor: model type 1 = 16-bit at 0x0042 + 2*Index; type 2 = two 16-bit reads at
 * Address and Address + 2 combined (W10M cursor semantics handled by the caller). */
static
NTSTATUS
LumiaFfReadDescriptor(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ UCHAR SlaveAddress,
    _In_ BOOLEAN Wide,
    _In_ ULONG Index,
    _In_ USHORT Address,
    _Out_ PULONG Value
    )
{
    ULONG high = 0;
    ULONG low = 0;
    NTSTATUS status;

    if (!Wide) {
        return LumiaFfRead(Context, SlaveAddress, (USHORT)((Index + 0x21) * 2), 2, Value);
    }
    *Value = 0;
    status = LumiaFfRead(Context, SlaveAddress, Address, 2, &high);
    if (NT_SUCCESS(status)) {
        status = LumiaFfRead(Context, SlaveAddress, (USHORT)(Address + 2), 2, &low);
    }
    if (NT_SUCCESS(status)) {
        *Value = (high << 16) | low;
    }
    return status;
}

_Use_decl_annotations_
VOID
LumiaFrameFormatRead(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    UCHAR SlaveAddress
    )
{
    UCHAR *info = Context->FrameFormatInfo;
    ULONG subtype = 0;
    ULONG modelType = 0;
    ULONG columns;
    ULONG total;
    ULONG shift;
    ULONG mask;
    ULONG index;
    ULONG value;
    ULONG count;
    ULONG code;
    USHORT cursor = 0x60;           /* W10M [sp+0x18], type 2 only */
    USHORT address;
    BOOLEAN wide;
    BOOLEAN seenNonBlack = FALSE;   /* W10M r9 */
    BOOLEAN inDummy = FALSE;        /* W10M r10, columns */
    BOOLEAN afterVisible = FALSE;   /* W10M [sp+0x14], columns */
    BOOLEAN rowAfterVisible = FALSE;/* W10M [sp+0x20] */
    BOOLEAN rowDummy = FALSE;       /* W10M [sp+0x14], rows */
    UCHAR manufacturer;
    USHORT model;
    NTSTATUS status;

    PAGED_CODE();

    Context->FrameFormatValid = 0;
    KeMemoryBarrier();
    RtlZeroMemory(info, LUMIA_FF_INFO_SIZE);
    RtlZeroMemory(Context->FrameFormatDescriptors, sizeof(Context->FrameFormatDescriptors));
    Context->FrameFormatDescriptorCount = 0;
    Context->FrameFormatModelType = 0;
    Context->FrameFormatSubtype = 0;
    Context->FrameFormatFailedRegister = 0;
    Context->FrameFormatSumColumns = 0;
    Context->FrameFormatSumRows = 0;
    Context->FrameFormatStage = 0;
    Context->FrameFormatStatus = STATUS_NOT_SUPPORTED;
    if (Context->Role != LumiaSensorRear || !Context->Identity.Detected) {
        return;
    }

    Context->FrameFormatStage = LUMIA_FF_STAGE_READ_TYPE;
    status = LumiaFfRead(Context, SlaveAddress, 0x0041, 1, &subtype);
    if (NT_SUCCESS(status)) {
        status = LumiaFfRead(Context, SlaveAddress, 0x0040, 1, &modelType);
    }
    Context->FrameFormatStatus = status;
    if (!NT_SUCCESS(status)) {
        return;
    }
    Context->FrameFormatSubtype = (UCHAR)subtype;
    Context->FrameFormatModelType = (UCHAR)modelType;

    manufacturer = Context->Identity.Manufacturer;   /* W10M sensor-info +0x16D (0x0003) */
    model = Context->Identity.ModelId;               /* W10M sensor-info +0x164 (0x0000) */

    if (subtype != 0) {
        if (modelType == 2) {
            shift = 28;
            mask = 0xFFFF;
        }
        else if (modelType == 1) {
            shift = 12;
            mask = 0xFFF;
        }
        else {
            /* W10M returns here with the zeroed block and no sums. */
            Context->FrameFormatStage = LUMIA_FF_STAGE_UNSUPPORTED;
            KeMemoryBarrier();
            Context->FrameFormatValid = 1;
            return;
        }
        wide = (BOOLEAN)(shift == 28);
        columns = subtype >> 4;
        total = (subtype & 0xF) + columns;
        Context->FrameFormatStage = LUMIA_FF_STAGE_READ_DESC;

        /* Columns (W10M 0x004108f6..0x004109b0). */
        for (index = 0; index < columns; ++index) {
            address = cursor;
            status = LumiaFfReadDescriptor(Context, SlaveAddress, wide, index, address, &value);
            if (!NT_SUCCESS(status)) {
                Context->FrameFormatStatus = status;
                return;
            }
            if (wide) {
                cursor = (USHORT)(address + 2);
            }
            Context->FrameFormatDescriptors[Context->FrameFormatDescriptorCount++] = value;
            count = value & mask;
            if (!afterVisible) {
                code = value >> shift;
                if (code == 5) {
                    afterVisible = TRUE;
                    inDummy = FALSE;
                }
                else if (code == 3 || (value & 0xF0000000u) == 0x40000000u) {
                    if (seenNonBlack && LumiaFfGetU32(info, LUMIA_FF_ORDER) == 0) {
                        LumiaFfSetU32(info, LUMIA_FF_ORDER, 2);
                    }
                    LumiaFfSetU32(info, LUMIA_FF_BLACK_FLAG, 1);
                    LumiaFfAdd(info, 0x08, count);
                }
                else if (inDummy) {
                    LumiaFfAdd(info, 0x18, count);
                    LumiaFfSetU32(info, LUMIA_FF_DUMMY2_FLAG, 1);
                }
                else {
                    seenNonBlack = TRUE;
                    inDummy = TRUE;
                    if (LumiaFfGetU32(info, LUMIA_FF_ORDER) == 0 && info[0x08] != 0) {
                        LumiaFfSetU32(info, LUMIA_FF_ORDER, 1);
                    }
                    LumiaFfAdd(info, 0x10, count);
                }
            }
            else {
                if ((value & 0xF0000000u) == 0x30000000u || count == 4) {   /* W10M: count, not code */
                    if (seenNonBlack && LumiaFfGetU32(info, LUMIA_FF_ORDER) == 0) {
                        LumiaFfSetU32(info, LUMIA_FF_ORDER, 1);
                    }
                    LumiaFfSetU32(info, LUMIA_FF_BLACK_FLAG, 1);
                    LumiaFfAdd(info, 0x09, count);
                }
                else if (inDummy) {
                    LumiaFfAdd(info, 0x19, count);
                    LumiaFfSetU32(info, LUMIA_FF_DUMMY2_FLAG, 2);
                }
                else {
                    seenNonBlack = TRUE;
                    inDummy = TRUE;
                    if (LumiaFfGetU32(info, LUMIA_FF_ORDER) == 0 && info[0x09] != 0) {
                        LumiaFfSetU32(info, LUMIA_FF_ORDER, 2);
                    }
                    LumiaFfAdd(info, 0x11, count);
                }
            }
        }

        /* Rows (W10M 0x004109c6..0x00410c1e). */
        for (; index < total; ++index) {
            address = (USHORT)(cursor + 2);
            status = LumiaFfReadDescriptor(Context, SlaveAddress, wide, index, address, &value);
            if (!NT_SUCCESS(status)) {
                Context->FrameFormatStatus = status;
                return;
            }
            if (wide) {
                cursor = (USHORT)(address + 2);
            }
            Context->FrameFormatDescriptors[Context->FrameFormatDescriptorCount++] = value;
            count = value & mask;
            code = value >> shift;
            if (!rowAfterVisible) {
                if (code == 5) {
                    rowDummy = FALSE;
                    rowAfterVisible = TRUE;
                }
                else if (code == 1) {
                    info[0x00] = (UCHAR)(value & 0xFF);          /* W10M strb of the whole value */
                }
                else if (code == 3 || code == 4) {
                    if (seenNonBlack && LumiaFfGetU32(info, LUMIA_FF_ORDER) == 0) {
                        LumiaFfSetU32(info, LUMIA_FF_ORDER, 2);
                    }
                    LumiaFfSetU32(info, LUMIA_FF_BLACK_FLAG, 1);
                    LumiaFfAdd(info, 0x0A, count);
                }
                else if (rowDummy) {
                    LumiaFfAdd(info, 0x1A, count);
                    LumiaFfSetU32(info, LUMIA_FF_DUMMY2_FLAG, 1);
                }
                else {
                    rowDummy = TRUE;
                    seenNonBlack = TRUE;
                    if (LumiaFfGetU32(info, LUMIA_FF_ORDER) == 0 && info[0x0A] != 0) {
                        LumiaFfSetU32(info, LUMIA_FF_ORDER, 1);
                    }
                    LumiaFfAdd(info, 0x12, count);
                }
            }
            else {
                if (code == 1) {
                    info[0x01] = (UCHAR)(count & 0xFF);          /* W10M strb of the masked count */
                }
                else if (code == 3 || code == 4) {
                    if (seenNonBlack && LumiaFfGetU32(info, LUMIA_FF_ORDER) == 0) {
                        LumiaFfSetU32(info, LUMIA_FF_ORDER, 1);
                    }
                    LumiaFfSetU32(info, LUMIA_FF_BLACK_FLAG, 1);
                    LumiaFfAdd(info, 0x0B, count);
                }
                else if (rowDummy) {
                    LumiaFfAdd(info, 0x18, count);                   /* W10M: +0x18 */
                    LumiaFfSetU32(info, LUMIA_FF_DUMMY2_FLAG, 2);
                }
                else {
                    rowDummy = TRUE;
                    seenNonBlack = TRUE;
                    if (LumiaFfGetU32(info, LUMIA_FF_ORDER) == 0 && info[0x0B] != 0) {
                        LumiaFfSetU32(info, LUMIA_FF_ORDER, 2);
                    }
                    LumiaFfAdd(info, 0x13, count);
                }
            }
        }

        /* W10M 0x00410c20..0x00410ca6: model fix-ups, sums, final order. */
        if (manufacturer == 0x0C && model == 0x560F) {
            info[0x12] = 0;
            info[0x10] = 0;
        }
        Context->FrameFormatSumColumns = (USHORT)(info[0x08] + info[0x19] + info[0x18] +
            info[0x11] + info[0x10] + info[0x09]);
        Context->FrameFormatSumRows = (USHORT)(info[0x00] + info[0x1B] + info[0x1A] + info[0x13] +
            info[0x12] + info[0x0B] + info[0x0A] + info[0x01]);
        if (seenNonBlack && LumiaFfGetU32(info, LUMIA_FF_ORDER) == 0) {
            LumiaFfSetU32(info, LUMIA_FF_ORDER, 1);
        }
        if ((manufacturer == 0x0C && model == 0x21C7) || (manufacturer == 0x10 && model == 0x4541)) {
            LumiaFfSetU32(info, LUMIA_FF_BLACK_FLAG, 2);
        }
    }

    Context->FrameFormatStatus = STATUS_SUCCESS;
    Context->FrameFormatStage = LUMIA_FF_STAGE_DONE;
    KeMemoryBarrier();             /* publish Info before the flag */
    Context->FrameFormatValid = 1;
}

/*
 * W10M cmd 0x16 +0x00..+0x1C for the streamed mode (ConfigResolution FUN_00403a10 from the mode
 * entry built by FUN_00406b20 / FUN_00407bc8). The mode record copies sensor-info +0x00..+0x23 to
 * record +0x08, so record byte +0x10 = Info[0x08], ..., +0x23 = Info[0x1B].
 * v0.5.4b: the mode values come from the caller (selected mode, or the fixed DCC 4 constants):
 * output W/H (+0x880/+0x884), frame length (+0x88C + +0x894 = the configured frame length) and line
 * length (+0x888 + +0x890 = the configured op line length, FUN_00407bc8).
 */
_Use_decl_annotations_
BOOLEAN
LumiaFrameFormatWindow(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    ULONG OutWidth,
    ULONG OutHeight,
    ULONG FrameLength,
    ULONG LineLength,
    ULONG *Window
    )
{
    const UCHAR *ff = Context->FrameFormatInfo;
    ULONG left;
    ULONG top;
    ULONG width;
    ULONG height;

    RtlZeroMemory(Window, LUMIA_AVS_GEOMETRY_WINDOW * sizeof(ULONG));
    if (Context->FrameFormatValid != 1) {
        return FALSE;
    }
    KeMemoryBarrier();             /* read Info after the flag */
    left = (ULONG)ff[0x08] + ff[0x18] + ff[0x10];                         /* mode +0x898 */
    top = (ULONG)ff[0x0A] + ff[0x1A] + ff[0x12];                          /* mode +0x89C */
    width = OutWidth + ff[0x19] + ff[0x18] + ff[0x11] +
        ff[0x10] + ff[0x09] + ff[0x08];                                   /* mode +0x888 */
    height = OutHeight + ff[0x1B] + ff[0x1A] + ff[0x13] +
        ff[0x12] + ff[0x0B] + ff[0x0A];                                   /* mode +0x88C */

    Window[0] = FrameLength;                          /* +0x00 = +0x88C + +0x894 (frame length) */
    Window[1] = LineLength;                           /* +0x04 = +0x888 + +0x890 (line length) */
    Window[2] = height;                               /* +0x08 linesPerFrame */
    Window[3] = width;                                /* +0x0C pixelsPerLine */
    Window[4] = top;                                  /* +0x10 first line */
    Window[5] = left;                                 /* +0x14 first pixel */
    Window[6] = OutHeight + top;                      /* +0x18 end line (exclusive) */
    Window[7] = OutWidth + left;                      /* +0x1C end pixel (exclusive) */
    return TRUE;
}
