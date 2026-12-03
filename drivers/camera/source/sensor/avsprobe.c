/*
 * v0.4.0 AVStream sensor-contract PROBE (rear node only).
 *
 * Purpose: let the real Qualcomm AVStream/core (qccamavs8994.arm64.sys) discover this
 * driver as the rear sensor and RECORD every sensor command it issues (number, sizes,
 * order, first 40 input bytes). It does not touch hardware: every reply is canned.
 *
 * Contract recovered statically (SENSOR_AVS_CONTRACT.md):
 *  - AVStream finds interface {5E34E1C5-C5BC-4C7F-B6FC-E2443E45BE67}, opens it and sends
 *    internal METHOD_NEITHER IOCTL 0x2326AB with an 8-byte output (Irp->UserBuffer)
 *    that receives the handle (FUN_1400dee68 / FUN_1400ded60).
 *  - It then calls (*handle)(handle, Cmd, In, InLen, Out, OutLen, &Ret) (FUN_1400df088).
 *  - Lifecycle (wrappers 0x14003A318..A6C4): 0 open, 1 close, 2 start, 3 stop, 4 reset.
 *  - Detection (FUN_14003bf68) needs 0x0F (two-phase strings, 0x38), 0x16 (0x44),
 *    0x15 (0x14), 0x13 (0x0C) and 0x0C (0x3C) to succeed; 0x0D may return 0x14.
 *  - Most configurers tolerate 0x14 (unsupported); that is the default reply here.
 *
 * Safety:
 *  - Active only after a ONE-SHOT arm (AvsProbeArmed=1 in the service Parameters key);
 *    the flag is cleared and flushed BEFORE the interface is enabled, so a crash cannot
 *    repeat on the next boot.
 *  - Dispatch is nonpaged and IRQL <= DISPATCH_LEVEL safe; logging uses a WDF spinlock and
 *    a passive-level work item. Replies stay canned.
 *  - v0.4.11: open (0x00) and close (0x01) additionally forward the W10M rear sensor's CSI
 *    clock-mux calls through csimux.c (PASSIVE only; AVS calls at PASSIVE [HW v0.4.9]).
 *    This file still touches no hardware itself.
 *  - v0.4.12: chromatix commands 0x09/0x06/0x08/0x4D return the W10M driver's own static
 *    tuning tables (canned data, byte-exact, hash-verified at build time).
 *  - v0.4.17: cmd 0x11 returns the per-channel CSI table (one PIXEL record for the streamed DCC
 *    mode, data rate from the DCC link rate) so the VFE gets a PIX interface frequency.
 *  - v0.4.18: cmd 0x10 = {3 (MIPI), CSID 0} (ConfigureOperation), cmd 0x17 = W10M sync block
 *    {1,1,2,2}, cmd 0x16 = W10M CAMIF window from the sensor's SMIA++ frame format (read-only at
 *    detection, frameformat.c); pixel csiDT 3.
 *  - v0.4.19: cmd 0x16 +0x20..+0x40 (output, crop - the VFE output clamp - and scale) and cmd 0x15
 *    frame interval, both W10M layouts with values from the streamed DCC mode.
 *  - v0.4.20: cmd 0x15/0x16 answer W10M's open-state zeros until the session's first cmd 0x3C SET
 *    (the ARM64 ConfigResolution moment); reset at cmd 0x00 open.
 *  - v0.4.21: cmd 0x16 tail in the ARM64 layout (rolloff scale at +0x34/+0x38).
 *  - v0.4.22: cmd 0x1A answered with W10M's open-state zeros (0x18 B) - ConfigureChannelGain.
 *  - v0.4.23: cmd 0x0E future sensor resolution (W10M current-mode record, gated on 0x3C SET).
 *  - v0.5.4a1: outside a session (boot detection) cmd 0x16 carries the max still size at +0x2C/+0x30
 *    (ARM64 still-pin clamp; ARM64 adaptation, NOT W10M). In-session gate unchanged.
 */
#include "lumia_sensor.h"
#include "lumia_dcc_tables.h"
/* v0.4.12: byte-exact W10M chromatix tables, extracted and hash-verified at build time by
 * tools/gen_chromatix_tables.py. Included ONLY here (138 KB of proprietary tuning data). */
#include "lumia_chromatix_tables.h"

/* Exact output sizes the ARM64 AVS demands [V qccamavs8994 FUN_14003b940/FUN_14003b8a0 and
 * AVS_VFE_INIT_REQUIREMENTS.md 5d]; the W10M tables must match them byte for byte. */
C_ASSERT(LUMIA_CHROMATIX_MAIN_SIZE == 0xE854u && sizeof(g_LumiaChromatixMain) == 0xE854u);
C_ASSERT(LUMIA_CHROMATIX_VFE_COMMON_SIZE == 0xAC6Cu && sizeof(g_LumiaChromatixVfeCommon) == 0xAC6Cu);
C_ASSERT(LUMIA_CHROMATIX_CPP_SIZE == 0x884Cu && sizeof(g_LumiaChromatixCpp) == 0x884Cu);
C_ASSERT(LUMIA_CHROMATIX_VERSION == 0x0304u);

/*
 * v0.4.1 mode list (cmd 0x1C) layout, recovered from the ARM64 consumer
 * (reverse-engineering/reports/AVS_MODE_LIST_LAYOUT.md, FUN_140093598 / FUN_1400903e0):
 *   +0x000 u32 NumModes (<= 7), then 7 entries of 0x43C:
 *     entry +0x000 u32 NumStreams (<= 16), +0x004 16 stream records of 0x40,
 *           +0x404 summary record (same layout as a stream record's first 0x38 bytes).
 *   stream record: +0x00 width, +0x04 height, +0x08 total lines [H], +0x0C total line
 *     length [H], +0x20 rate value (meaning [U]; we put pixel rate in kHz),
 *     +0x30/+0x34 float [H fps], +0x38 data format (5 RGB2, 7 FJPG, else MIPI),
 *     +0x3C stream type (1 pixel, 2 RDI).
 */
#define LUMIA_AVS_MODELIST_SIZE      0x1DA8u
#define LUMIA_AVS_MODELIST_MAX       7u
#define LUMIA_AVS_MODE_ENTRY_SIZE    0x43Cu
#define LUMIA_AVS_MODE_SUMMARY_OFF   0x404u
#define LUMIA_AVS_STREAM_TYPE_PIXEL  1u
#define LUMIA_AVS_STREAM_FORMAT_MIPI 0u   /* [H] any value other than 5/7 selects MIPI */
C_ASSERT(4 + LUMIA_AVS_MODELIST_MAX * LUMIA_AVS_MODE_ENTRY_SIZE == LUMIA_AVS_MODELIST_SIZE);

/* v0.4.13: defined below; called from the dispatcher at PASSIVE only. */
static
VOID
LumiaAvsLastCallCrumb(
    _Inout_ struct _LUMIA_SENSOR_DEVICE_CONTEXT *Context,
    _In_ ULONG Command,
    _In_ ULONG Status
    );

#define LUMIA_AVS_STATUS_OK          0x00u
#define LUMIA_AVS_STATUS_BAD_SIZE    0x0Eu
#define LUMIA_AVS_STATUS_UNSUPPORTED 0x14u
#define LUMIA_AVS_STATUS_BAD_POINTER 0x1Du

/* Identification strings (cmd 0x0F). Both are values read on THIS hardware:
 * the CDCC/module name (mfr 0x0A, model 0xEACA, rev 0x05) and the SMIA++ sensor
 * model 0x0230. AVStream concatenates them into the sensor name it logs. */
static const char g_LumiaAvsIdString1[] = "0AEACA05";
static const char g_LumiaAvsIdString2[] = "SMIA0230";

static
void
LumiaAvsLog(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG Command,
    _In_opt_ PVOID In,
    _In_ ULONG InLen,
    _In_opt_ PVOID Out,
    _In_ ULONG OutLen,
    _In_opt_ PULONG ReturnedLen,
    _In_ ULONG Status
    )
{
    /* v0.4.1: sample the caller's IRQL BEFORE taking our spinlock (v0.4.0 logged 2 always). */
    const KIRQL callerIrql = KeGetCurrentIrql();
    /* v0.4.2: millisecond timestamp (KeQueryPerformanceCounter is callable at any IRQL). */
    const LARGE_INTEGER now = KeQueryPerformanceCounter(NULL);
    ULONG timeMs = 0;

    if (Context->AvsPerfFrequency.QuadPart > 0) {
        timeMs = (ULONG)(((now.QuadPart - Context->AvsTimeBase.QuadPart) * 1000) /
                         Context->AvsPerfFrequency.QuadPart);
    }

    WdfSpinLockAcquire(Context->AvsLock);
    {
        /* v0.4.13: VFE-domain clocks/GDSC at this call, slot-aligned with the log entry. Read
         * under AvsLock because LumiaIspifProbeRelease detaches the mapping under it. */
        LumiaVfeDomainSnapshot(Context, Context->AvsVfe[Context->AvsCallTotal % LUMIA_AVS_LOG_ENTRIES]);
    }
    {
        /* v0.4.2: ring buffer, so calls after the first 128 (e.g. a later Camera-app
         * session) are kept; the dump sorts entries by Sequence. */
        LUMIA_AVS_LOG_ENTRY *entry = &Context->AvsLog[Context->AvsCallTotal % LUMIA_AVS_LOG_ENTRIES];
        ULONG copy = InLen < LUMIA_AVS_LOG_INPUT_BYTES ? InLen : LUMIA_AVS_LOG_INPUT_BYTES;
        RtlZeroMemory(entry, sizeof(*entry));
        entry->Sequence = Context->AvsCallTotal;
        entry->TimeMs = timeMs;
        entry->Command = Command;
        entry->InLen = InLen;
        entry->OutLen = OutLen;
        entry->Status = Status;
        entry->ReturnedLen = (ReturnedLen != NULL) ? *ReturnedLen : 0xFFFFFFFF;
        entry->Irql = (UCHAR)callerIrql;
        entry->HasIn = (In != NULL);
        entry->HasOut = (Out != NULL);
        entry->HasRetLen = (ReturnedLen != NULL);
        if (In != NULL && copy != 0) {
            RtlCopyMemory(entry->In, In, copy);
        }
        if (Context->AvsLogCount < LUMIA_AVS_LOG_ENTRIES) {
            ++Context->AvsLogCount;
        }
    }
    ++Context->AvsCmdCounts[Command < LUMIA_AVS_CMD_BUCKETS ? Command : (LUMIA_AVS_CMD_BUCKETS - 1)];
    ++Context->AvsCallTotal;
    Context->AvsLastCallMs = timeMs;
    WdfSpinLockRelease(Context->AvsLock);

    /* Enqueueing an already-queued work item is a no-op; safe at DISPATCH_LEVEL. */
    WdfWorkItemEnqueue(Context->AvsWorkItem);
}

/* Fixed-size zero-filled reply: size query when Out is NULL, exact fill otherwise. */
static
ULONG
LumiaAvsZeroReply(
    _Out_writes_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _In_ ULONG Size,
    _Out_ PULONG Ret
    )
{
    *Ret = Size;
    if (Out == NULL) {
        return LUMIA_AVS_STATUS_OK;
    }
    if (OutLen < Size) {
        *Ret = 0;
        return LUMIA_AVS_STATUS_BAD_SIZE;
    }
    RtlZeroMemory(Out, Size);
    return LUMIA_AVS_STATUS_OK;
}

static
void
LumiaAvsPutString(
    _Inout_updates_bytes_(0x38) PUCHAR Block,
    _In_ ULONG PointerOffset,
    _In_reads_bytes_(Length) const char *Text,
    _In_ ULONG Length
    )
{
    /* {PVOID buffer; ULONG capacity; ULONG length} at PointerOffset (ARM64 layout from
     * FUN_14003bf68: ptrs +0x08/+0x18/+0x28, cap/len +0x10/+0x14, +0x20/+0x24, +0x30/+0x34).
     * The original provider copies only when buffer != NULL and length <= capacity. */
    PVOID buffer = *(PVOID *)(Block + PointerOffset);
    ULONG capacity = *(ULONG *)(Block + PointerOffset + 8);

    *(ULONG *)(Block + PointerOffset + 12) = Length;
    if (buffer != NULL && Length <= capacity) {
        RtlCopyMemory(buffer, Text, Length);
    }
}

static
ULONG
LumiaAvsIdentification(
    _Inout_updates_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _Out_ PULONG Ret
    )
{
    PUCHAR block = (PUCHAR)Out;

    *Ret = 0x38;
    if (block == NULL) {
        return LUMIA_AVS_STATUS_OK;
    }
    if (OutLen < 0x38) {
        *Ret = 0;
        return LUMIA_AVS_STATUS_BAD_SIZE;
    }
    *(ULONG *)block = 0;
    LumiaAvsPutString(block, 0x08, g_LumiaAvsIdString1, (ULONG)sizeof(g_LumiaAvsIdString1));
    LumiaAvsPutString(block, 0x18, g_LumiaAvsIdString2, (ULONG)sizeof(g_LumiaAvsIdString2));
    *(ULONG *)(block + 0x34) = 0;   /* third string unused by AVStream detection */
    return LUMIA_AVS_STATUS_OK;
}

static
void
LumiaAvsPutRecord(
    _Out_writes_bytes_(0x38) PUCHAR Record,
    _In_ const LUMIA_AVS_MODE_DESC *Mode
    )
{
    *(ULONG *)(Record + 0x00) = Mode->Width;
    *(ULONG *)(Record + 0x04) = Mode->Height;
    *(ULONG *)(Record + 0x08) = Mode->FrameLines;
    *(ULONG *)(Record + 0x0C) = Mode->LineLength;
    *(ULONG *)(Record + 0x20) = Mode->PixelRateKhz;
    *(ULONG *)(Record + 0x30) = Mode->FpsFloatBits;
    *(ULONG *)(Record + 0x34) = Mode->FpsFloatBits;
}

static
ULONG
LumiaAvsModeList(
    _Inout_updates_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _Out_ PULONG Ret
    )
{
    PUCHAR base = (PUCHAR)Out;
    ULONG count = (ULONG)LUMIA_AVS_MODE_COUNT;
    ULONG index;

    *Ret = LUMIA_AVS_MODELIST_SIZE;
    if (base == NULL) {
        return LUMIA_AVS_STATUS_OK;
    }
    if (OutLen < LUMIA_AVS_MODELIST_SIZE) {
        *Ret = 0;
        return LUMIA_AVS_STATUS_BAD_SIZE;
    }
    if (count > LUMIA_AVS_MODELIST_MAX) {
        count = LUMIA_AVS_MODELIST_MAX;
    }

    RtlZeroMemory(base, LUMIA_AVS_MODELIST_SIZE);
    *(ULONG *)base = count;
    for (index = 0; index < count; ++index) {
        PUCHAR entry = base + 4 + index * LUMIA_AVS_MODE_ENTRY_SIZE;
        PUCHAR stream = entry + 4;
        *(ULONG *)entry = 1;   /* one pixel stream per mode */
        LumiaAvsPutRecord(stream, &g_LumiaAvsModes[index]);
        *(ULONG *)(stream + 0x38) = LUMIA_AVS_STREAM_FORMAT_MIPI;
        *(ULONG *)(stream + 0x3C) = LUMIA_AVS_STREAM_TYPE_PIXEL;
        LumiaAvsPutRecord(entry + LUMIA_AVS_MODE_SUMMARY_OFF, &g_LumiaAvsModes[index]);
    }
    return LUMIA_AVS_STATUS_OK;
}

/* cmd 0x14 (0x0C): +0 output format (1..4 RAW Bayer, mapping [H]), +4 unused, +8 bit depth [H]. */
static
ULONG
LumiaAvsOutputFormat(
    _In_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _Out_writes_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _Out_ PULONG Ret
    )
{
    PULONG fields = (PULONG)Out;

    *Ret = 0x0C;
    if (fields == NULL) {
        return LUMIA_AVS_STATUS_OK;
    }
    if (OutLen < 0x0C) {
        *Ret = 0;
        return LUMIA_AVS_STATUS_BAD_SIZE;
    }
    /* v0.5.3: W10M FUN_00406b20 table for the readout orientation (stream.c). v0.5.2 sent
       pixel_order + 1, which swapped red and blue with the unflipped readout. */
    fields[0] = LumiaSensorBayerFormat(Context);
    fields[1] = 0;
    fields[2] = 10;   /* RAW10: every published mode is CSI format 0x0A0A (DCC) */
    return LUMIA_AVS_STATUS_OK;
}

/*
 * v0.4.12 chromatix tuning data (reverse-engineering/reports/CHROMATIX_TUNING_DATA.md).
 * Mirrors the W10M ARM32 provider FUN_00402138: exact input length, exact output length, and
 * for the main table the request's u16 at In+8 must equal the table's own version (0x0304);
 * then the whole table is copied. W10M serves one table set for every mode/pass value.
 * Deliberate difference: a missing buffer or size mismatch always returns 0x0E (W10M cmd 9
 * returns 0 without copying), so AVS can never consume an unfilled buffer.
 */
static
ULONG
LumiaAvsChromatix(
    _In_reads_bytes_opt_(InLen) const VOID *In,
    _In_ ULONG InLen,
    _Out_writes_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _In_ ULONG ExpectedInLen,
    _In_reads_bytes_(Size) const UCHAR *Table,
    _In_ ULONG Size,
    _In_ BOOLEAN CheckVersion,
    _Out_ PULONG Ret
    )
{
    const UCHAR *request = (const UCHAR *)In;

    *Ret = 0;
    if (request == NULL || Out == NULL || InLen != ExpectedInLen || OutLen != Size) {
        return LUMIA_AVS_STATUS_BAD_SIZE;
    }
    if (CheckVersion && (request[8] != Table[0] || request[9] != Table[1])) {
        return LUMIA_AVS_STATUS_BAD_SIZE;           /* W10M: 0x0E on a version mismatch */
    }
    RtlCopyMemory(Out, Table, Size);
    *Ret = Size;
    return LUMIA_AVS_STATUS_OK;
}

/*
 * v0.5.4b Phase 1 (V054B_MODE_SWITCH_PLAN.md section 4 steps 4-7, SENSOR_MODE_SELECTION.md 11.1-11.3,
 * 11.8): W10M ConfigResolution (cmd 0x3D, FUN_00403a10) for the ARM64 cmd 0x3C SET.
 *  - FindSensorMode (FUN_004049a4) with W/H +0x00/+0x04, op mode from the capture type +0x08 and the
 *    max frame interval +0x1C; zoom 0.0f (cmd 0x3D); no minimum size (the ARM64 request ends at 0x28).
 *    ctx+0x2E500 flags, ctx+0x74 and bSensorModeKeepStreaming are 0 [H: not set on this path].
 *  - Then the frame-rate configuration (LumiaModesConfigure) and the current mode (zoom rebase while
 *    not streaming, FUN_00404de4). The registers are written at the next cmd 0x02 (stream.c).
 *  - The capture type is the ARM64 enum, not W10M's op mode: 1 -> preview (video-pin detection is a
 *    follow-up [H]), 2 -> still [HW 11.8], 4 ZSL / 8 burst / 0x10 HDR -> still [H]. ARM64 adaptation.
 *  - W or H 0 (no pin enabled yet): W10M answers 0xE; the ARM64 AVS treats that as fatal. Answer 0,
 *    keep the current selection, and take W/H/interval from the next cmd 0x0E (op from this SET).
 *    ARM64 adaptation, NOT W10M.
 *  - FindSensorMode finds nothing: W10M answers 0xE; we answer 0 and drop the selection, so the stream
 *    and the answers are the v0.5.4a1 fixed mode 4 again. NOT W10M.
 * Caller holds AvsLock. Pure computation (modes.c).
 */
static
ULONG
LumiaAvsOpModeFromCaptureType(
    _In_ ULONG CaptureType
    )
{
    switch (CaptureType) {
    case 1:
        return LUMIA_OPMODE_PREVIEW;
    case 2:
    case 4:
    case 8:
    case 0x10:
        return LUMIA_OPMODE_STILL;
    default:
        return 0;
    }
}

static
BOOLEAN
LumiaAvsSelectModeLocked(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG OpMode,
    _In_ ULONG Width,
    _In_ ULONG Height,
    _In_ ULONG IntervalUs,
    _In_ BOOLEAN Streaming
    )
{
    LUMIA_MODE_CONFIG config;

    RtlZeroMemory(&Context->ModeRequest, sizeof(Context->ModeRequest));
    Context->ModeRequest.OpMode = OpMode;
    Context->ModeRequest.Width = Width;
    Context->ModeRequest.Height = Height;
    Context->ModeRequest.IntervalUs = IntervalUs;
    Context->ModeRequest.ZoomBits = LUMIA_F32_ZERO;
    LumiaModesFind(&Context->ModeTable, &Context->ModeRequest, &Context->ModeResult);
    if (Context->ModeResult.Status != LUMIA_FIND_OK) {
        ++Context->ModeFindFailCount;
        Context->ModeSelected = FALSE;
        return FALSE;
    }
    LumiaModesConfigure(&Context->ModeTable, Context->ModeResult.Wrapper, OpMode, IntervalUs, FALSE, &config);
    Context->ModeConfigStatus = config.Status;
    if (config.Status != LUMIA_CONFIG_OK) {
        ++Context->ModeConfigFailCount;
        Context->ModeSelected = FALSE;
        return FALSE;
    }
    if (!Context->ModeSelected || Context->ModeConfig.DccMode != config.DccMode) {
        ++Context->ModeSwitchCount;   /* "Sensor mode switch, mode %d => mode %d" */
    }
    Context->ModeConfig = config;
    Context->ModeSelected = TRUE;
    ++Context->ModeSelectCount;
    /* [H] W10M checks its streaming flag (ctx+0x2E736) after the standby; we pass the state before. */
    LumiaModesSetCurrent(&Context->ModeTable, Context->ModeResult.Wrapper, Streaming);
    return TRUE;
}

static
BOOLEAN
LumiaAvsConfigResolutionLocked(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ BOOLEAN Streaming
    )
{
    const ULONG *request = Context->Avs3CRequest;
    ULONG opMode = LumiaAvsOpModeFromCaptureType(request[2]);

    Context->ModeCaptureType = request[2];
    Context->ModePending = FALSE;
    if (Context->ModeTable.Count == 0) {
        ++Context->ModeNoTableCount;
        Context->ModeSelected = FALSE;
        return FALSE;
    }
    if (opMode == 0) {
        ++Context->ModeUnmappedCount;
        Context->ModeSelected = FALSE;
        return FALSE;
    }
    if (request[0] == 0 || request[1] == 0) {
        Context->ModePending = TRUE;
        Context->ModePendingOpMode = opMode;
        ++Context->ModePendingCount;
        return FALSE;
    }
    return LumiaAvsSelectModeLocked(Context, opMode, request[0], request[1], request[7], Streaming);
}

/* The selected mode's descriptor and configuration under AvsLock, or FALSE (v0.5.4a1 constants). */
static
BOOLEAN
LumiaAvsSelectedMode(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _Out_ LUMIA_MODE *Mode,
    _Out_ LUMIA_MODE_CONFIG *Config
    )
{
    const LUMIA_MODE *mode;
    BOOLEAN selected = FALSE;

    RtlZeroMemory(Mode, sizeof(*Mode));
    RtlZeroMemory(Config, sizeof(*Config));
    WdfSpinLockAcquire(Context->AvsLock);
    if (Context->ModeSelected) {
        mode = LumiaModesGet(&Context->ModeTable, Context->ModeConfig.Wrapper);
        if (mode != NULL && mode->DccMode == Context->ModeConfig.DccMode && mode->OutWidth != 0 &&
            mode->OutHeight != 0) {
            *Mode = *mode;
            *Config = Context->ModeConfig;
            selected = TRUE;
        }
    }
    WdfSpinLockRelease(Context->AvsLock);
    return selected;
}

/* W10M frame interval answer (+0x8D0): ConfigResolution sets it to the request interval (+0x8D8)
 * after SetSensorModeOffLine [V]. A 0 request would answer 0; NOT W10M: answer the configured
 * frame interval instead (the frame-drop configurer divides by it). */
static
ULONG
LumiaAvsModeInterval(
    _In_ const LUMIA_MODE_CONFIG *Config
    )
{
    return Config->IntervalUs != 0 ? Config->IntervalUs : Config->FrameIntervalUs;
}

/*
 * v0.4.16 sensor cmd 0x3C = the CPreviewConfigurer preview request
 * (reverse-engineering/reports/VIDEO_CONFIG_PREVIEW_CONFIGURER.md) [V]:
 *  - GET (In none, Out 0x28): sent once by the helper's Init (FUN_14003fa30). AVS disables the
 *    command ONLY if the reply is 0x14 and does not validate the bytes. Reply: 0x28 zero bytes.
 *  - SET (In 0x28, Out none): FUN_14003fa90, fatal for OnConfigureVideo if non-zero. The request is
 *    accepted and recorded. v0.5.4b: ConfigResolution (above); no register is written here.
 *    A selecting SET while the sensor streams stops it first. W10M stops (FUN_0040323c, SW_STANDBY(1))
 *    only when the output size changes and otherwise keeps streaming (SW_STANDBY(2)); stopping for a
 *    same-size SET too is NOT W10M. That the AVS then restarts with cmd 0x02 is [H]; the snapshot flow
 *    seen so far sends cmd 0x03 before its SET [HW], so this path is a safety net (ModeStreamStopForSet).
 * Anything else -> 0x0E.
 */
static
ULONG
LumiaAvsPreviewRequest(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_reads_bytes_opt_(InLen) const VOID *In,
    _In_ ULONG InLen,
    _Out_writes_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _Out_ PULONG Ret
    )
{
    *Ret = 0;
    if (In == NULL && InLen == 0 && Out != NULL && OutLen == LUMIA_AVS_PREVIEW_REQ_SIZE) {
        RtlZeroMemory(Out, LUMIA_AVS_PREVIEW_REQ_SIZE);
        *Ret = LUMIA_AVS_PREVIEW_REQ_SIZE;
        ++Context->Avs3CGetCount;
        return LUMIA_AVS_STATUS_OK;
    }
    if (In != NULL && InLen == LUMIA_AVS_PREVIEW_REQ_SIZE && Out == NULL && OutLen == 0) {
        BOOLEAN streaming = Context->SessionStreaming;   /* AVS commands are serialized */
        BOOLEAN selected;

        WdfSpinLockAcquire(Context->AvsLock);
        RtlCopyMemory(Context->Avs3CRequest, In, LUMIA_AVS_PREVIEW_REQ_SIZE);
        ++Context->Avs3CSetCount;
        /* v0.4.20: the ARM64 ConfigResolution moment - cmd 0x15/0x16 now carry the mode values. */
        if (!Context->AvsSensorConfigured) {
            Context->AvsSensorConfigured = TRUE;
            ++Context->AvsConfiguredSets;
        }
        selected = LumiaAvsConfigResolutionLocked(Context, streaming);
        WdfSpinLockRelease(Context->AvsLock);
        if (selected && KeGetCurrentIrql() == PASSIVE_LEVEL) {
            WdfWaitLockAcquire(Context->SessionLock, NULL);
            if (Context->SessionStreaming) {
                LumiaSensorSessionStreamStop(Context);
                WdfSpinLockAcquire(Context->AvsLock);
                ++Context->ModeStreamStopForSet;
                WdfSpinLockRelease(Context->AvsLock);
            }
            WdfWaitLockRelease(Context->SessionLock);
        }
        return LUMIA_AVS_STATUS_OK;
    }
    return LUMIA_AVS_STATUS_BAD_SIZE;
}

/*
 * v0.4.17 sensor cmd 0x11 = GetISPIFInfo, the per-channel CSI table (16 x 0x24)
 * (reverse-engineering/reports/VFE_PIX_FREQUENCY_SENSOR_CHANNELS.md) [V]:
 *  - Sent (In none, Out exactly 0x240) by the sensor wrapper FUN_14003acd8 at OnInitialize and
 *    again by ConfigureISPIF (settings vt+0x6D8 = FUN_14004ac98, after cmd 0x22). On 0x14 the
 *    wrapper fakes one PIXEL record with rate 0, which made the ISP reject VFE cmd 0xB7
 *    ("VFE PIX interface frequency 0 invalid", v0.4.16 [HW]).
 *  - FUN_1400a22f0 copies a PIXEL record's +0x08 data rate into the 0xB7 frequency word;
 *    FUN_1400a21d8 takes the highest PIXEL rate. The PIXEL path reads CSID, CID and rate only.
 *  - Entry 0 = the W10M ConfigResolution fill for the streamed DCC mode: CSID (rear = 0, as the
 *    CSI mux), CID 0, rate = link bit rate / bpp (W10M (DDR/bpp)*lanes*2, unscaled), type PIXEL,
 *    width/height of the mode. +0x10 rdiInterface and +0x1C csiDT are AVS enums read only for
 *    RDI records (FUN_1400a2850, FUN_140093c00/d08). v0.4.18: csiDT = 3, the W10M channel-0
 *    decode value (mode entry +0x108 = 3, REAR_SENSOR_CSI_PROGRAMMING.md 8a); +0x10 stays 0 (W10M
 *    +0x110 = 0). +0x20 stereo = 0 (W10M). Entries 1..15 zero (type 0 = ignored).
 *  - v0.5.4b: rate and W/H of the selected mode (rate = (DDR / bpp) x lanes x 2 unscaled, as in
 *    v0.4.17: the MSM8994 derate by (W + extra + 32) / op line length is NOT applied, NOT W10M);
 *    the fixed mode 4 values without a selection.
 * Anything else -> 0x0E.
 */
#define LUMIA_AVS_CHANNEL_TABLE_SIZE  0x240u
#define LUMIA_AVS_CHANNEL_ENTRY_ULONGS 9u
#define LUMIA_AVS_CHANNEL_TYPE_PIXEL  1u
#define LUMIA_AVS_CHANNEL_CSIDT_PIXEL 3u
C_ASSERT(16u * LUMIA_AVS_CHANNEL_ENTRY_ULONGS * sizeof(ULONG) == LUMIA_AVS_CHANNEL_TABLE_SIZE);
C_ASSERT(LUMIA_DCC_MODE_CSI_FORMAT == 0x0A0Au && LUMIA_DCC_MODE_BITS_PER_PIXEL == 10u);
C_ASSERT(LUMIA_DCC_MODE_PIX_RATE_PPS != 0u && LUMIA_DCC_MODE_PIX_RATE_PPS <= 600000000u);

static
ULONG
LumiaAvsChannelTable(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_reads_bytes_opt_(InLen) const VOID *In,
    _In_ ULONG InLen,
    _Out_writes_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _Out_ PULONG Ret
    )
{
    PULONG entry = (PULONG)Out;
    LUMIA_MODE mode;
    LUMIA_MODE_CONFIG config;
    BOOLEAN selected;

    *Ret = 0;
    if (In != NULL || InLen != 0 || entry == NULL || OutLen != LUMIA_AVS_CHANNEL_TABLE_SIZE) {
        return LUMIA_AVS_STATUS_BAD_SIZE;
    }
    selected = LumiaAvsSelectedMode(Context, &mode, &config);
    RtlZeroMemory(entry, LUMIA_AVS_CHANNEL_TABLE_SIZE);
    entry[0] = LUMIA_CSI_MUX_REAR_CSID;       /* +0x00 nCSIDIndex */
    entry[1] = 0;                             /* +0x04 nCID */
    entry[2] = selected ? config.ChannelRatePps : LUMIA_DCC_MODE_PIX_RATE_PPS;   /* +0x08 -> VFE 0xB7 */
    entry[3] = LUMIA_AVS_CHANNEL_TYPE_PIXEL;  /* +0x0C type */
    entry[4] = 0;                             /* +0x10 rdiInterface (RDI only) */
    entry[5] = selected ? mode.OutWidth : LUMIA_DCC_MODE_WIDTH;     /* +0x14 W */
    entry[6] = selected ? mode.OutHeight : LUMIA_DCC_MODE_HEIGHT;   /* +0x18 H */
    entry[7] = LUMIA_AVS_CHANNEL_CSIDT_PIXEL; /* +0x1C csiDT enum: W10M ch0 decode = 3 */
    entry[8] = 0;                             /* +0x20 stereoCamera */
    *Ret = LUMIA_AVS_CHANNEL_TABLE_SIZE;
    return LUMIA_AVS_STATUS_OK;
}

/*
 * v0.4.18 sensor cmd 0x10 (8 B) = {sensor interface, CSID} (VFE_OPERATION_CONFIG.md) [V]:
 * W10M copies handle+0xB4 = {ctx+0x6C, ctx+0x20}; FUN_0040a4b8 sets ctx+0x6C = 3 (the value that
 * gates W10M's MIPI CSI setup). ARM64 FUN_1400c6790 returns 1 (ConfigureOperation failed) for
 * anything outside 1..4, which the v0.4.1..v0.4.17 zero reply hit. Same size rules as ZeroReply.
 */
static
ULONG
LumiaAvsSensorInterface(
    _Out_writes_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _Out_ PULONG Ret
    )
{
    PULONG fields = (PULONG)Out;

    *Ret = LUMIA_AVS_SENSOR_IF_SIZE;
    if (fields == NULL) {
        return LUMIA_AVS_STATUS_OK;
    }
    if (OutLen < LUMIA_AVS_SENSOR_IF_SIZE) {
        *Ret = 0;
        return LUMIA_AVS_STATUS_BAD_SIZE;
    }
    fields[0] = LUMIA_AVS_SENSOR_IF_MIPI;    /* W10M ctx+0x6C */
    fields[1] = LUMIA_CSI_MUX_REAR_CSID;     /* W10M ctx+0x20 */
    return LUMIA_AVS_STATUS_OK;
}

/*
 * v0.4.18 sensor cmd 0x16 (ARM64 0x44 B) = sensor frame geometry; CAMIF window (VFE_CAMIF_SENSOR_
 * GEOMETRY.md) [V]. +0x00..+0x1C = the W10M ConfigResolution values computed by frameformat.c from
 * the SMIA++ frame-format descriptors and the streamed DCC mode. Without a valid frame format that
 * part keeps the v0.4.17 zero reply.
 * v0.4.19 (VFE_OUTPUT_SIZE_CLAMP.md) [V]: +0x20..+0x40 = the rest of the W10M block: output W/H, 0,
 * crop W/H (both output-record providers clamp every VFE output to it - zero gave 0x0 outputs and
 * the CAMIF divide-by-zero).
 * v0.4.21 (section 12, asm-checked): ARM64 0x44 = W10M 0x4C WITHOUT W10M +0x34/+0x38 (ctx+0x10/
 * +0x14). The rolloff updater FUN_1400dcca0 reads the float scale factors at +0x34/+0x38 (0 ->
 * "wrong scale factor", ConfigureRolloff failed in v0.4.20) and FUN_14008e368 reads the float sensor
 * crop ratio (zoom; 0 = none) at +0x3C/+0x40 = W10M +0x44/+0x48 (literal 0). Static per mode, so
 * served even without a frame format.
 * v0.5.4b: from the SET on (W10M fills these in ConfigResolution, before Configure VFE re-reads the
 * output clamp) every field comes from the selected mode: window from its output size, frame length
 * and op line length; output W/H; crop = the window of interest (+0x8D4/+0x8D6); scale = crop /
 * output in float32 (handle+0x388/+0x38C). +0x3C/+0x40 stay 0 as tested since v0.4.21 (W10M would
 * send the zoom ratios +0x8E0/+0x8E4, 1.0 for the current mode; NOT W10M). The fixed tail below
 * without a selection.
 */
#define LUMIA_AVS_GEOMETRY_TAIL_OFFSET 0x20u
static const ULONG g_LumiaAvsGeometryTail[] = {
    LUMIA_DCC_MODE_WIDTH,          /* +0x20 output W (mode +0x880) */
    LUMIA_DCC_MODE_HEIGHT,         /* +0x24 output H (mode +0x884) */
    0,                             /* +0x28 W10M handle+0x374, never written */
    LUMIA_DCC_MODE_CROP_WIDTH,     /* +0x2C crop W (u16 mode +0x8D4) - output clamp, rolloff max image */
    LUMIA_DCC_MODE_CROP_HEIGHT,    /* +0x30 crop H (u16 mode +0x8D6) - output clamp, rolloff max image */
    LUMIA_DCC_MODE_SCALE_X_BITS,   /* +0x34 float crop W / output W (W10M +0x3C) - rolloff scale */
    LUMIA_DCC_MODE_SCALE_Y_BITS,   /* +0x38 float crop H / output H (W10M +0x40) - rolloff scale */
    0,                             /* +0x3C float sensor crop ratio X (W10M +0x44 = 0: no sensor zoom) */
    0,                             /* +0x40 float sensor crop ratio Y (W10M +0x48 = 0) */
};
C_ASSERT(LUMIA_AVS_GEOMETRY_TAIL_OFFSET + sizeof(g_LumiaAvsGeometryTail) == LUMIA_AVS_GEOMETRY_SIZE);
C_ASSERT(LUMIA_AVS_GEOMETRY_WINDOW * sizeof(ULONG) == LUMIA_AVS_GEOMETRY_TAIL_OFFSET);
C_ASSERT(LUMIA_DCC_MODE_CROP_WIDTH >= LUMIA_DCC_MODE_WIDTH && LUMIA_DCC_MODE_CROP_HEIGHT >= LUMIA_DCC_MODE_HEIGHT);

/*
 * v0.5.4a1 (SENSOR_MODE_SELECTION.md 11.6) [V]: at boot detection, outside any session, the ARM64 AVS
 * (FUN_14003bf68 -> FUN_14003bc68) stores cmd 0x16 +0x2C/+0x30 as the sensor's max still size, and
 * CPin::InitializeVideoInfoHeader (FUN_1401eb340) clamps the still pin to it when both are smaller.
 * The v0.4.20 zeros gave a 0x0 still pin, and the snapshot then stopped at the CAMIF divide-by-zero
 * (FUN_140094310) [HW 2026-12-02]. The W10M AVS (FUN_004b22bc) has no such clamp.
 * ARM64 adaptation, NOT W10M: outside a session serve the crop size the configured state serves; all
 * other fields stay zero. A pin is clamped only if it is wider AND taller than this, so a size of at
 * least the largest advertised photo area (4160x3120 [HW]) clamps nothing (W10M pin behaviour).
 */
#define LUMIA_AVS_GEOMETRY_MAX_STILL_OFFSET 0x2Cu
static const ULONG g_LumiaAvsGeometryMaxStill[] = {
    LUMIA_DCC_MODE_CROP_WIDTH,     /* +0x2C max still W (same value as tail +0x2C) */
    LUMIA_DCC_MODE_CROP_HEIGHT,    /* +0x30 max still H (same value as tail +0x30) */
};
C_ASSERT(LUMIA_AVS_GEOMETRY_MAX_STILL_OFFSET == LUMIA_AVS_GEOMETRY_TAIL_OFFSET + 3u * sizeof(ULONG));
C_ASSERT(LUMIA_AVS_GEOMETRY_MAX_STILL_OFFSET + sizeof(g_LumiaAvsGeometryMaxStill) <= LUMIA_AVS_GEOMETRY_SIZE);
C_ASSERT((ULONGLONG)LUMIA_DCC_MODE_CROP_WIDTH * LUMIA_DCC_MODE_CROP_HEIGHT >= 4160ull * 3120ull);

static
ULONG
LumiaAvsGeometry(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _Out_writes_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _Out_ PULONG Ret
    )
{
    ULONG window[LUMIA_AVS_GEOMETRY_WINDOW];
    ULONG status;
    LUMIA_MODE mode;
    LUMIA_MODE_CONFIG config;
    BOOLEAN configured;
    BOOLEAN detection;
    BOOLEAN selected;
    BOOLEAN haveWindow;

    C_ASSERT(sizeof(window) <= LUMIA_AVS_GEOMETRY_SIZE);
    status = LumiaAvsZeroReply(Out, OutLen, LUMIA_AVS_GEOMETRY_SIZE, Ret);
    if (status != LUMIA_AVS_STATUS_OK || Out == NULL) {
        return status;
    }
    /* v0.4.20: W10M open state = zeros until ConfigResolution (FUN_00404790 zeroes handle+0x34C..).
     * (The v0.4.19 Camera-app hang blamed on serving these from boot was the Store app update,
     * VFE_OUTPUT_SIZE_CLAMP.md section 10.) v0.5.4a1: outside a session only the max still size. */
    WdfSpinLockAcquire(Context->AvsLock);
    configured = Context->AvsSensorConfigured;
    detection = (BOOLEAN)!Context->AvsSessionOpen;
    if (!configured) {
        if (detection) {
            ++Context->AvsGeometryDetectionServed;
        }
        else {
            ++Context->AvsGeometryGated;
        }
    }
    WdfSpinLockRelease(Context->AvsLock);
    if (!configured) {
        if (detection) {
            RtlCopyMemory((PUCHAR)Out + LUMIA_AVS_GEOMETRY_MAX_STILL_OFFSET, g_LumiaAvsGeometryMaxStill,
                sizeof(g_LumiaAvsGeometryMaxStill));
        }
        return LUMIA_AVS_STATUS_OK;
    }
    selected = LumiaAvsSelectedMode(Context, &mode, &config);
    if (selected) {
        PULONG tail = (PULONG)((PUCHAR)Out + LUMIA_AVS_GEOMETRY_TAIL_OFFSET);

        tail[0] = mode.OutWidth;                                        /* +0x20 */
        tail[1] = mode.OutHeight;                                       /* +0x24 */
        tail[2] = 0;                                                    /* +0x28 */
        tail[3] = mode.WoiWidth;                                        /* +0x2C */
        tail[4] = mode.WoiHeight;                                       /* +0x30 */
        tail[5] = LumiaModesRatioBits(mode.WoiWidth, mode.OutWidth);    /* +0x34 */
        tail[6] = LumiaModesRatioBits(mode.WoiHeight, mode.OutHeight);  /* +0x38 */
        tail[7] = 0;                                                    /* +0x3C */
        tail[8] = 0;                                                    /* +0x40 */
        haveWindow = LumiaFrameFormatWindow(Context, mode.OutWidth, mode.OutHeight, config.FrameLength,
            config.OpLineLength, window);
    }
    else {
        RtlCopyMemory((PUCHAR)Out + LUMIA_AVS_GEOMETRY_TAIL_OFFSET, g_LumiaAvsGeometryTail,
            sizeof(g_LumiaAvsGeometryTail));
        haveWindow = LumiaFrameFormatWindow(Context, LUMIA_DCC_MODE_WIDTH, LUMIA_DCC_MODE_HEIGHT,
            LUMIA_DCC_MODE_FRAME_LENGTH_LINES, LUMIA_DCC_MODE_LINE_LENGTH_PCK, window);
    }
    if (haveWindow) {
        RtlCopyMemory(Out, window, sizeof(window));
        WdfSpinLockAcquire(Context->AvsLock);
        RtlCopyMemory(Context->AvsWindow, window, sizeof(window));
        ++Context->AvsWindowServed;
        WdfSpinLockRelease(Context->AvsLock);
    }
    else {
        WdfSpinLockAcquire(Context->AvsLock);
        ++Context->AvsWindowZeroServed;
        WdfSpinLockRelease(Context->AvsLock);
    }
    return LUMIA_AVS_STATUS_OK;
}

/*
 * v0.4.19 sensor cmd 0x15 (0x14 B) = sensor output rate block (VFE_OUTPUT_SIZE_CLAMP.md section 4)
 * [V]: W10M handle+0x338 = {frame interval us (mode +0x8D0), same, 0, vt_pix_clk, op_pix_clk}. The
 * frame-drop configurer FUN_140096dc8 reads +0x00 as the sensor output frame interval. We report the
 * interval of the stream as actually configured (0x0340 not programmed: read-back frame length x
 * line length / PLL pixel rate). Same size rules.
 * v0.5.1 (CPP_TEMPORAL_BF_AEC_SENSORINFO.md section 2.2) [V]: CAECProperty::SetSensorInformationForPreview
 * (FUN_1400f1018) reads +0x0C as PClk (settings +0x658 -> sensor slot +0xC0). W10M ConfigResolution
 * (FUN_00403a10) sets +0x08 = handle+0x340 = 0, +0x0C = (int)(mode+0x874 vt_pix_clk / mode+0x8C8 1.0f)
 * and +0x10 = mode+0x7C op_pix_clk ([H] op_pix total). v0.5.0 left +0x0C/+0x10 at 0.
 * v0.5.4b: with a selected mode, the W10M values of that mode: +0x00/+0x04 = the request interval
 * (LumiaAvsModeInterval), +0x0C = vt Hz (exact in float32), +0x10 = op Hz.
 */
static
ULONG
LumiaAvsOutputRate(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _Out_writes_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _Out_ PULONG Ret
    )
{
    PULONG fields = (PULONG)Out;
    ULONG status;
    LUMIA_MODE mode;
    LUMIA_MODE_CONFIG config;
    BOOLEAN configured;

    status = LumiaAvsZeroReply(Out, OutLen, LUMIA_AVS_OUTPUT_RATE_SIZE, Ret);
    if (status != LUMIA_AVS_STATUS_OK || fields == NULL) {
        return status;
    }
    /* v0.4.20: W10M open state = zeros until ConfigResolution (FUN_00404790 zeroes handle+0x338..). */
    WdfSpinLockAcquire(Context->AvsLock);
    configured = Context->AvsSensorConfigured;
    if (configured) {
        ++Context->AvsRateServed;
    }
    else {
        ++Context->AvsRateGated;
    }
    WdfSpinLockRelease(Context->AvsLock);
    if (!configured) {
        return LUMIA_AVS_STATUS_OK;
    }
    if (LumiaAvsSelectedMode(Context, &mode, &config)) {
        fields[0] = LumiaAvsModeInterval(&config);  /* W10M mode +0x8D0 */
        fields[1] = fields[0];
        fields[3] = config.VtHz;                    /* (int)(mode +0x874 / 1.0f) */
        fields[4] = config.OpHz;                    /* mode +0x7C */
        return LUMIA_AVS_STATUS_OK;
    }
    fields[0] = LUMIA_DCC_MODE_FRAME_INTERVAL_US;   /* W10M mode +0x8D0 */
    fields[1] = LUMIA_DCC_MODE_FRAME_INTERVAL_US;   /* W10M mode +0x8D0 */
    fields[3] = LUMIA_DCC_MODE_VT_PIX_RATE_HZ;      /* v0.5.1 W10M (int)(mode +0x874 / +0x8C8) */
    fields[4] = LUMIA_DCC_MODE_PIX_RATE_PPS;        /* v0.5.1 W10M mode +0x7C op_pix_clk */
    return LUMIA_AVS_STATUS_OK;
}

/*
 * v0.5.1 sensor cmd 0x12 (Out 0x24) = W10M handle+0x2FC block (CPP_TEMPORAL_BF_AEC_SENSORINFO.md section 2)
 * [V]: ARM64 settings +0x618 (FUN_14004a2a8) -> sensor slot +0xA8 (FUN_14003ad70) = cmd 0x12, read by
 * CAECProperty::SetSensorInformationForPreview (FUN_1400f1018, field +0x0C). Our v0.5.0 default 0x14
 * aborted it at "LINE: 353" before AEC_set_parameters type 0x26, the only writer of the AEC op_mode, so
 * AEC_process failed with result 1. W10M dispatcher FUN_00402138 copies exactly 0x24 B from handle+0x2FC;
 * open FUN_00404790 (0x404842..0x40485a, 0.0f literal 0x404974) writes the values below; +0x14 (handle
 * +0x310) is not written by open [H: 0]. FUN_00403968 only moves +0x00 between 1 and 3 (not modelled; the
 * AEC reads +0x0C only). Not gated: W10M holds this block from open. Canned, no hardware access.
 */
static const ULONG g_LumiaAvsCmd12[] = {
    1,      /* +0x00 */
    0,      /* +0x04 */
    0,      /* +0x08 0.0f */
    0,      /* +0x0C 0.0f (AEC field) */
    0,      /* +0x10 0.0f */
    0,      /* +0x14 [H] not written by W10M open */
    0,      /* +0x18 */
    0,      /* +0x1C */
    0,      /* +0x20 */
};
C_ASSERT(sizeof(g_LumiaAvsCmd12) == LUMIA_AVS_CMD12_SIZE);

static
ULONG
LumiaAvsCmd12Reply(
    _Out_writes_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _Out_ PULONG Ret
    )
{
    ULONG status;

    status = LumiaAvsZeroReply(Out, OutLen, LUMIA_AVS_CMD12_SIZE, Ret);
    if (status != LUMIA_AVS_STATUS_OK || Out == NULL) {
        return status;
    }
    RtlCopyMemory(Out, g_LumiaAvsCmd12, sizeof(g_LumiaAvsCmd12));
    return LUMIA_AVS_STATUS_OK;
}

/*
 * v0.4.23 sensor cmd 0x0E (In 0x14, Out 0x38) = "future sensor resolution" (SENSOR_CMD_0E_ZOOM.md)
 * [V]: ARM64 settings vt+0x40 (FUN_140046360) -> sensor vt+0x100 (FUN_14003b148); the caller IGNORES
 * the status, so the never-implemented 0x14 reply left the record zero -> GetMaxCropFactor inputSize
 * 0x0 -> MaxVFEZoom 0 -> CPPZoom infinite -> FOV 0x0 -> caught divide-by-zero (v0.4.22).
 * W10M FUN_004038a8 ignores the request and returns the current mode entry. +0x04 (max coarse
 * integration) stays 0: it needs the sensor's integration margins (exposure phase).
 * v0.5.2 (AEC_SENSOR_CONFIG_CHECK.md) [V]: served FROM OPEN, no longer gated on the 0x3C SET. W10M
 * FUN_004038a8 reads wrapper mode entry 0 of the sensor context, which the W10M open (cmd 0x00,
 * FUN_00402e0c -> library init FUN_00408f64 -> FUN_00406b20) fills before the open-state handler; it
 * never depended on ConfigResolution. CAECBracketing::Config (FUN_1400ef150, run by CAECElfs::Config in
 * OnInitialize, before any 0x3C SET) needs +0x20 and +0x0C non-zero; the v0.4.23 gate made it fail
 * with 0xE and aborted camera initialisation (v0.5.1 [HW]). cmd 0x15/0x16 keep their gate (W10M zeros).
 * v0.5.4b: with a selected mode the record is that mode's (W10M: the current mode entry; Ghidra shows
 * index 0, read as the selected mode [H]). A 0x3C SET with W or H 0 left a pending request: the first
 * cmd 0x0E with W and H non-zero (In {W, H, op, flag, interval}) completes it with its W/H/interval and
 * the SET's op mode (the 0x0E op field is the constant 2 on the getter path, 11.2). Only while the
 * sensor is stopped: a stream is never stopped from here (the AVS would not restart it); a pending
 * request seen while streaming stays pending. ARM64 adaptation, NOT W10M (W10M ignores the request).
 */
static const ULONG g_LumiaAvsFutureResolution[] = {
    0,                                    /* +0x00 W10M 0 */
    0,                                    /* +0x04 W10M mode +0x8A4 max coarse integration - not derived */
    LUMIA_DCC_MODE_FRAME_LENGTH_LINES,    /* +0x08 frame length (+0x88C + +0x894) */
    LUMIA_DCC_MODE_LINE_LENGTH_PCK,       /* +0x0C line length (+0x888 + +0x890) */
    LUMIA_DCC_MODE_WIDTH,                 /* +0x10 output W (+0x880) - GetMaxCropFactor inputSize */
    LUMIA_DCC_MODE_HEIGHT,                /* +0x14 output H (+0x884) */
    LUMIA_DCC_MODE_SCALE_X_BITS,          /* +0x18 float crop W / output W (+0x8B8) */
    LUMIA_DCC_MODE_SCALE_Y_BITS,          /* +0x1C float crop H / output H (+0x8BC) */
    LUMIA_DCC_MODE_VT_PIX_RATE_HZ,        /* +0x20 vt pixel clock Hz (+0x874 / 1.0f) */
    LUMIA_DCC_MODE_FRAME_INTERVAL_US,     /* +0x24 frame interval (+0x8D0) */
    LUMIA_DCC_MODE_FRAME_INTERVAL_US,     /* +0x28 frame interval (+0x8D0) */
    0,                                    /* +0x2C W10M +0x8E0 = 0 */
    0,                                    /* +0x30 W10M +0x8E4 = 0 */
    0,                                    /* +0x34 not written by W10M */
};
C_ASSERT(sizeof(g_LumiaAvsFutureResolution) == LUMIA_AVS_FUTURE_RES_OUT_SIZE);

static
ULONG
LumiaAvsFutureResolution(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_reads_bytes_opt_(InLen) const VOID *In,
    _In_ ULONG InLen,
    _Out_writes_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _Out_ PULONG Ret
    )
{
    *Ret = LUMIA_AVS_FUTURE_RES_OUT_SIZE;
    if (In == NULL) {
        *Ret = 0;
        return LUMIA_AVS_STATUS_BAD_POINTER;           /* W10M: 0x1D without a request */
    }
    if (Out == NULL) {
        return LUMIA_AVS_STATUS_OK;                    /* size query */
    }
    if (InLen != LUMIA_AVS_FUTURE_RES_IN_SIZE || OutLen != LUMIA_AVS_FUTURE_RES_OUT_SIZE) {
        *Ret = 0;
        return LUMIA_AVS_STATUS_BAD_SIZE;              /* W10M: exact 0x14 / 0x38 */
    }
    {
        BOOLEAN streaming = Context->SessionStreaming;   /* AVS commands are serialized */
        const ULONG *request = Context->AvsFutureResRequest;

        WdfSpinLockAcquire(Context->AvsLock);
        RtlCopyMemory(Context->AvsFutureResRequest, In, LUMIA_AVS_FUTURE_RES_IN_SIZE);
        /* v0.5.2: telemetry only - the record is served either way (W10M: valid from open). */
        if (Context->AvsSensorConfigured) {
            ++Context->AvsFutureResAfterSet;
        }
        else {
            ++Context->AvsFutureResBeforeSet;
        }
        if (Context->ModePending && request[0] != 0 && request[1] != 0) {
            if (streaming) {
                ++Context->ModePendingWhileStreaming;
            }
            else {
                Context->ModePending = FALSE;
                ++Context->ModePendingResolved;
                (void)LumiaAvsSelectModeLocked(Context, Context->ModePendingOpMode, request[0], request[1],
                    request[4], FALSE);
            }
        }
        WdfSpinLockRelease(Context->AvsLock);
    }
    {
        LUMIA_MODE mode;
        LUMIA_MODE_CONFIG config;
        PULONG record = (PULONG)Out;

        if (!LumiaAvsSelectedMode(Context, &mode, &config)) {
            RtlCopyMemory(Out, g_LumiaAvsFutureResolution, LUMIA_AVS_FUTURE_RES_OUT_SIZE);
            return LUMIA_AVS_STATUS_OK;
        }
        RtlZeroMemory(record, LUMIA_AVS_FUTURE_RES_OUT_SIZE);
        record[2] = config.FrameLength;                                   /* +0x08 */
        record[3] = config.OpLineLength;                                  /* +0x0C */
        record[4] = mode.OutWidth;                                        /* +0x10 */
        record[5] = mode.OutHeight;                                       /* +0x14 */
        record[6] = LumiaModesRatioBits(mode.WoiWidth, mode.OutWidth);    /* +0x18 */
        record[7] = LumiaModesRatioBits(mode.WoiHeight, mode.OutHeight);  /* +0x1C */
        record[8] = config.VtHz;                                          /* +0x20 */
        record[9] = LumiaAvsModeInterval(&config);                        /* +0x24 */
        record[10] = record[9];                                           /* +0x28 */
    }
    return LUMIA_AVS_STATUS_OK;
}

/*
 * v0.4.18 sensor cmd 0x17 (0x38 B) = CAMIF sync block [V]: W10M handle+0x398 = {1, mode+0x84,
 * mode+0x88, mode+0x8C, 0...}; FUN_00406b20 sets +0x88 = +0x8C = 2 unconditionally and +0x84 = 1
 * while global 0x831EBC is 0 (zero-initialised, only read) [H for +0x04]. ARM64 FUN_1400946e8 needs
 * +0x00 in 1..3 and +0x08/+0x0C in {1, 2}; it does not read +0x04.
 */
static
ULONG
LumiaAvsSync(
    _Out_writes_bytes_opt_(OutLen) PVOID Out,
    _In_ ULONG OutLen,
    _Out_ PULONG Ret
    )
{
    PULONG fields = (PULONG)Out;
    ULONG status;

    status = LumiaAvsZeroReply(Out, OutLen, LUMIA_AVS_SYNC_SIZE, Ret);
    if (status != LUMIA_AVS_STATUS_OK || fields == NULL) {
        return status;
    }
    fields[0] = 1;   /* syncMode: W10M handle+0x398 */
    fields[1] = 1;   /* W10M mode +0x84 */
    fields[2] = 2;   /* W10M mode +0x88 */
    fields[3] = 2;   /* W10M mode +0x8C */
    return LUMIA_AVS_STATUS_OK;
}

static
ULONG
LumiaAvsDispatch(
    PVOID Handle,
    ULONG Command,
    PVOID In,
    ULONG InLen,
    PVOID Out,
    ULONG OutLen,
    PULONG ReturnedLen
    )
{
    PLUMIA_AVS_HANDLE handle = (PLUMIA_AVS_HANDLE)Handle;
    PLUMIA_SENSOR_DEVICE_CONTEXT context;
    ULONG ret = 0;
    ULONG status;

    if (handle == NULL || handle->Context == NULL) {
        return LUMIA_AVS_STATUS_BAD_POINTER;
    }
    context = handle->Context;

    /* v0.4.3: AVS's sensor open precedes its ISP session create; activate ISP clocks
     * first if the GETFNTABLE-time attempt could not run (one-shot, PASSIVE only). */
    if (Command == 0x00) {
        /* v0.4.20: W10M open (FUN_00404790) re-zeroes the 0x15/0x16 blocks; they carry mode values
         * again only after this session's cmd 0x3C SET. */
        WdfSpinLockAcquire(context->AvsLock);
        context->AvsSensorConfigured = FALSE;
        context->AvsSessionOpen = TRUE;     /* v0.5.4a1: in-session cmd 0x16 keeps the v0.4.20 zeros */
        /* v0.5.4b: W10M open runs the library init (FUN_00402e0c -> FUN_00408f64), which rebuilds the
         * mode table (line times, zoom ratios). No selection until this session's 0x3C SET. */
        context->ModeSelected = FALSE;
        context->ModePending = FALSE;
        if (NT_SUCCESS(context->ModeTableStatus)) {
            LUMIA_MODE_LIMITS limits = context->ModeTableLimits;
            (void)LumiaModesBuildFromDcc(&context->ModeTable, &limits);
        }
        WdfSpinLockRelease(context->AvsLock);
        LumiaIspClockActivate(context, LUMIA_ISP_CLOCK_TRIGGER_OPEN);
        LumiaIspifProbeMap(context);            /* fallback; PASSIVE only */
        /* v0.4.15 (user-approved write): power the FD domain once, before AVS's ActivateVcm
         * reprograms MMU6 (the FD SMMU) - VCM_SMMU_ACTIVATION_CRASH.md sections 7-10. */
        LumiaFdDomainPowerUp(context);
        /* v0.4.11: W10M open order - DeviceActivate, then CSI_CLK_MUX_CONFIG {0, 0} - before
         * the ISP's ISPIF reset (CSI_CLOCK_MUX_CONFIG.md). */
        LumiaCsiMuxOnOpen(context);
        /* v0.4.5: AVS opens the sensor ~45 ms before ISPIF_CMD_ID_RESET (2.0 s wait)
         * [HW, corrected clock]; sample ISPIF + camera clocks (read-only) through it. */
        LumiaIspifProbeOnOpen(context);
        /* v0.5.0: W10M open powers the sensor (FUN_00402e0c); hold the verified detection power
         * state for the session (sensor.c). */
        WdfWaitLockAcquire(context->SessionLock, NULL);
        LumiaSensorSessionPowerUp(context);
        WdfWaitLockRelease(context->SessionLock);
    } else if (Command == 0x01) {
        /* v0.5.4a1: the session ends; a later out-of-session cmd 0x16 (re-detection) gets the max
         * still size again. */
        WdfSpinLockAcquire(context->AvsLock);
        context->AvsSessionOpen = FALSE;
        WdfSpinLockRelease(context->AvsLock);
        /* v0.5.0: stop a stream AVS left running, then drop the session power, before the mux
         * release / DeviceDeactivate below. */
        WdfWaitLockAcquire(context->SessionLock, NULL);
        LumiaSensorSessionStreamStop(context);
        LumiaSensorSessionPowerDown(context);
        WdfWaitLockRelease(context->SessionLock);
        /* v0.4.11: W10M close order - CSI_CLK_MUX_RELEASE {0}, then DeviceDeactivate. */
        LumiaCsiMuxOnClose(context);
    }

    switch (Command) {
    case 0x00:  /* open / power on   (state 1->3); session power handled above */
    case 0x01:  /* close / power off; session power handled above */
    case 0x04:  /* reset (?) */
        status = LUMIA_AVS_STATUS_OK;
        break;
    /* v0.5.0: W10M 0x02 = CSI start + sensor stream-on (FUN_00403044), 0x03 = sensor stream-off,
     * 1 ms, CSI stop (FUN_0040323c). Gated (stream.c); a gated 0x02 answers OK like v0.4.x. */
    case 0x02: {
        BOOLEAN configured;
        BOOLEAN selected;
        LUMIA_MODE_CONFIG mode;
        WdfSpinLockAcquire(context->AvsLock);
        configured = context->AvsSensorConfigured;
        selected = context->ModeSelected;
        mode = context->ModeConfig;
        WdfSpinLockRelease(context->AvsLock);
        WdfWaitLockAcquire(context->SessionLock, NULL);
        status = LumiaSensorSessionStreamStart(context, configured, selected ? &mode : NULL);
        WdfWaitLockRelease(context->SessionLock);
        break;
    }
    case 0x03:
        WdfWaitLockAcquire(context->SessionLock, NULL);
        LumiaSensorSessionStreamStop(context);
        WdfWaitLockRelease(context->SessionLock);
        status = LUMIA_AVS_STATUS_OK;
        break;
    case 0x0F:
        status = LumiaAvsIdentification(Out, OutLen, &ret);
        break;
    case 0x0C:
        status = LumiaAvsZeroReply(Out, OutLen, 0x3C, &ret);   /* caps: no AF/OIS/HDR */
        break;
    case 0x13:
        status = LumiaAvsZeroReply(Out, OutLen, 0x0C, &ret);
        break;
    case 0x15:   /* v0.4.19: frame interval of the configured stream (v0.4.20: after 0x3C SET) */
        status = LumiaAvsOutputRate(context, Out, OutLen, &ret);
        break;
    case 0x16:   /* v0.4.18: frame geometry / CAMIF window */
        status = LumiaAvsGeometry(context, Out, OutLen, &ret);
        break;
    /* v0.4.1: FUN_1400ad688 needs 0x14 then 0x15, 0x16, 0x17, 0x10 to succeed. */
    case 0x14:
        status = LumiaAvsOutputFormat(context, Out, OutLen, &ret);
        break;
    case 0x17:   /* v0.4.18: CAMIF sync block */
        status = LumiaAvsSync(Out, OutLen, &ret);
        break;
    case 0x10:   /* v0.4.18: {MIPI interface 3, CSID} */
        status = LumiaAvsSensorInterface(Out, OutLen, &ret);
        break;
    /* v0.4.22 (SENSOR_CMD_1A_CHANNEL_GAIN.md) [V]: cmd 0x1A, 0x18 B. The ARM64 wrapper
     * FUN_14003af50 propagates the status (0x14 failed ConfigureChannelGain, v0.4.21); AddDigitalGain
     * reads +0x04 as digital gain and clamps < 1.0 to 1.0. W10M case 0x1A copies handle+0x3D0..+0x3E4,
     * all zero at open (FUN_00404790; +0x04 is never written). Answer that open state: 0x18 zeros. */
    case 0x1A:
        status = LumiaAvsZeroReply(Out, OutLen, LUMIA_AVS_CMD1A_SIZE, &ret);
        break;
    /* v0.5.1: W10M handle+0x2FC block for CAECProperty::SetSensorInformationForPreview. */
    case 0x12:
        status = LumiaAvsCmd12Reply(Out, OutLen, &ret);
        break;
    /* v0.4.23: future sensor resolution (GetMaxCropFactor inputSize; zoom / FOV crop). */
    case 0x0E:
        status = LumiaAvsFutureResolution(context, In, InLen, Out, OutLen, &ret);
        break;
    case 0x1C:
        status = LumiaAvsModeList(Out, OutLen, &ret);
        break;
    /* v0.4.12 chromatix (SelectTuningData). ARM64 numbering; W10M ARM32 serves the same
     * tables as cmds 9/6, 8 and 0x72. 0x07 (AF, 0xBC8) and 0x21 stay 0x14 exactly like W10M. */
    case 0x09:
        status = LumiaAvsChromatix(In, InLen, Out, OutLen, 0x10,
            g_LumiaChromatixMain, LUMIA_CHROMATIX_MAIN_SIZE, TRUE, &ret);
        break;
    case 0x06:
        status = LumiaAvsChromatix(In, InLen, Out, OutLen, 0x0C,
            g_LumiaChromatixMain, LUMIA_CHROMATIX_MAIN_SIZE, TRUE, &ret);
        break;
    case 0x08:
        status = LumiaAvsChromatix(In, InLen, Out, OutLen, 0x10,
            g_LumiaChromatixVfeCommon, LUMIA_CHROMATIX_VFE_COMMON_SIZE, FALSE, &ret);
        break;
    case 0x4D:
        status = LumiaAvsChromatix(In, InLen, Out, OutLen, 0x10,
            g_LumiaChromatixCpp, LUMIA_CHROMATIX_CPP_SIZE, FALSE, &ret);
        break;
    /* v0.4.16: preview request (CPreviewConfigurer); GET keeps the command enabled, SET accepted. */
    case 0x3C:
        status = LumiaAvsPreviewRequest(context, In, InLen, Out, OutLen, &ret);
        break;
    /* v0.4.17: per-channel CSI table; feeds the VFE PIX interface frequency. 0x22 (the dual-VFE
     * split threshold, out 4) stays 0x14 like W10M: AVS then uses the VFE capability instead. */
    case 0x11:
        status = LumiaAvsChannelTable(context, In, InLen, Out, OutLen, &ret);
        break;
    default:
        status = LUMIA_AVS_STATUS_UNSUPPORTED;
        break;
    }

    if (ReturnedLen != NULL) {
        *ReturnedLen = ret;
    }
    LumiaAvsLog(context, Command, In, InLen, Out, OutLen, ReturnedLen, status);

    /* v0.4.13: once the tuning tables were served, write a flushed record of every call
     * synchronously (bounded), so the last VFE-domain state before a freeze reaches disk. */
    if (Command == 0x4D && status == LUMIA_AVS_STATUS_OK) {
        context->AvsTuningPassed = TRUE;
    }
    if (context->AvsTuningPassed && context->AvsSyncCrumbs < LUMIA_AVS_SYNC_CRUMB_MAX &&
        KeGetCurrentIrql() == PASSIVE_LEVEL) {
        ++context->AvsSyncCrumbs;
        LumiaAvsLastCallCrumb(context, Command, status);
    }
    return status;
}

/* Slots [1]/[2] of the original handle; AVStream is not known to call them. */
static
ULONG
LumiaAvsSlot1(PVOID Handle, ULONG Command, PVOID In, ULONG InLen, PVOID Out, ULONG OutLen, PULONG Ret)
{
    PLUMIA_AVS_HANDLE handle = (PLUMIA_AVS_HANDLE)Handle;
    UNREFERENCED_PARAMETER(Command);
    if (handle != NULL && handle->Context != NULL) {
        LumiaAvsLog(handle->Context, 0x7F, In, InLen, Out, OutLen, Ret, 0x1001);
    }
    return LUMIA_AVS_STATUS_UNSUPPORTED;
}

static
ULONG
LumiaAvsSlot2(PVOID Handle, ULONG Command, PVOID In, ULONG InLen, PVOID Out, ULONG OutLen, PULONG Ret)
{
    PLUMIA_AVS_HANDLE handle = (PLUMIA_AVS_HANDLE)Handle;
    UNREFERENCED_PARAMETER(Command);
    if (handle != NULL && handle->Context != NULL) {
        LumiaAvsLog(handle->Context, 0x7F, In, InLen, Out, OutLen, Ret, 0x1002);
    }
    return LUMIA_AVS_STATUS_UNSUPPORTED;
}

/* Passive-level flush of the call log into Device Parameters\Detection. */
static
VOID
LumiaAvsFlushWorkItem(
    _In_ WDFWORKITEM WorkItem
    )
{
    PLUMIA_SENSOR_DEVICE_CONTEXT context = LumiaSensorGetContext(WdfWorkItemGetParentObject(WorkItem));
    LUMIA_AVS_LOG_ENTRY *logCopy;
    LUMIA_ISPIF_SAMPLE *ispifCopy;
    ULONG (*vfeCopy)[LUMIA_VFE_DOMAIN_REGS];
    ULONG ispifCount, ispifWindows, ispifOr, ispifCloseMs;
    BOOLEAN ispifResetDone;
    ULONG countsCopy[LUMIA_AVS_CMD_BUCKETS];
    ULONG logCount, total, fnTable, flushes, lastMs;
    WDFKEY deviceKey = NULL;
    WDFKEY detectionKey = NULL;
    UNICODE_STRING name;
    NTSTATUS status;

    /*
     * v0.4.11: one flush at a time. On v0.4.10 two runs of this work item overlapped: the
     * newer one wrote AvsLogEntries=7 / IspifSampleCount=1, then the older one wrote its empty
     * AvsLog/IspifSamples and all-zero AvsCmdCounts last (read back over SSH, 2026-12-01).
     * Taking the snapshot inside the lock makes the newest snapshot land last.
     */
    WdfWaitLockAcquire(context->AvsFlushLock, NULL);
    logCopy = ExAllocatePoolZero(NonPagedPoolNx, sizeof(context->AvsLog), LUMIA_SENSOR_POOL_TAG);
    if (logCopy == NULL) {
        WdfWaitLockRelease(context->AvsFlushLock);
        return;
    }
    ispifCopy = ExAllocatePoolZero(NonPagedPoolNx, sizeof(context->IspifSamples), LUMIA_SENSOR_POOL_TAG);
    if (ispifCopy == NULL) {
        ExFreePoolWithTag(logCopy, LUMIA_SENSOR_POOL_TAG);
        WdfWaitLockRelease(context->AvsFlushLock);
        return;
    }
    vfeCopy = ExAllocatePoolZero(NonPagedPoolNx, sizeof(context->AvsVfe), LUMIA_SENSOR_POOL_TAG);
    if (vfeCopy == NULL) {
        ExFreePoolWithTag(ispifCopy, LUMIA_SENSOR_POOL_TAG);
        ExFreePoolWithTag(logCopy, LUMIA_SENSOR_POOL_TAG);
        WdfWaitLockRelease(context->AvsFlushLock);
        return;
    }

    WdfSpinLockAcquire(context->AvsLock);
    RtlCopyMemory(vfeCopy, context->AvsVfe, sizeof(context->AvsVfe));
    RtlCopyMemory(ispifCopy, context->IspifSamples, sizeof(context->IspifSamples));
    ispifCount = context->IspifSampleCount;
    ispifWindows = context->IspifWindows;
    ispifOr = context->IspifStatus0Or;
    ispifCloseMs = context->IspifLastOpenMs;
    ispifResetDone = context->IspifResetDoneSeen;
    RtlCopyMemory(logCopy, context->AvsLog, sizeof(context->AvsLog));
    RtlCopyMemory(countsCopy, context->AvsCmdCounts, sizeof(countsCopy));
    logCount = context->AvsLogCount;
    total = context->AvsCallTotal;
    fnTable = context->AvsGetFnTableCount;
    flushes = ++context->AvsFlushCount;
    lastMs = context->AvsLastCallMs;
    WdfSpinLockRelease(context->AvsLock);

    status = WdfDeviceOpenRegistryKey(
        context->Device, PLUGPLAY_REGKEY_DEVICE, KEY_WRITE, WDF_NO_OBJECT_ATTRIBUTES, &deviceKey);
    if (NT_SUCCESS(status)) {
        RtlInitUnicodeString(&name, L"Detection");
        status = WdfRegistryCreateKey(
            deviceKey, &name, KEY_WRITE, REG_OPTION_NON_VOLATILE, NULL,
            WDF_NO_OBJECT_ATTRIBUTES, &detectionKey);
    }
    if (NT_SUCCESS(status)) {
        RtlInitUnicodeString(&name, L"AvsCallTotal");
        (void)WdfRegistryAssignULong(detectionKey, &name, total);
        RtlInitUnicodeString(&name, L"AvsGetFnTableCount");
        (void)WdfRegistryAssignULong(detectionKey, &name, fnTable);
        RtlInitUnicodeString(&name, L"AvsLogEntries");
        (void)WdfRegistryAssignULong(detectionKey, &name, logCount);
        RtlInitUnicodeString(&name, L"AvsFlushCount");
        (void)WdfRegistryAssignULong(detectionKey, &name, flushes);
        RtlInitUnicodeString(&name, L"AvsLastCallMs");
        (void)WdfRegistryAssignULong(detectionKey, &name, lastMs);
        RtlInitUnicodeString(&name, L"PowerHeld");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->PowerHeld);
        RtlInitUnicodeString(&name, L"IspClockStage");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->IspClockStage);
        RtlInitUnicodeString(&name, L"IspClockStatus");
        (void)WdfRegistryAssignULong(detectionKey, &name, (ULONG)context->IspClockStatus);
        RtlInitUnicodeString(&name, L"IspClockActive");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->IspClockActive);
        RtlInitUnicodeString(&name, L"IspClockTrigger");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->IspClockTrigger);
        RtlInitUnicodeString(&name, L"IspClockMs");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->IspClockMs);
        RtlInitUnicodeString(&name, L"IspifMapStatus");
        (void)WdfRegistryAssignULong(detectionKey, &name, (ULONG)context->IspifMapStatus);
        RtlInitUnicodeString(&name, L"IspifMapped");
        (void)WdfRegistryAssignULong(detectionKey, &name,
            (context->IspifBase != NULL ? 1u : 0u) | (context->MmccCamPage != NULL ? 2u : 0u) |
            (context->CamssTop != NULL ? 4u : 0u));
        RtlInitUnicodeString(&name, L"IspifWindows");
        (void)WdfRegistryAssignULong(detectionKey, &name, ispifWindows);
        RtlInitUnicodeString(&name, L"IspifSampleCount");
        (void)WdfRegistryAssignULong(detectionKey, &name, ispifCount);
        RtlInitUnicodeString(&name, L"IspifLastOpenMs");
        (void)WdfRegistryAssignULong(detectionKey, &name, ispifCloseMs);
        RtlInitUnicodeString(&name, L"IspifStatus0Or");
        (void)WdfRegistryAssignULong(detectionKey, &name, ispifOr);
        RtlInitUnicodeString(&name, L"IspifResetDoneSeen");
        (void)WdfRegistryAssignULong(detectionKey, &name, ispifResetDone ? 1u : 0u);
        /* v0.4.9 CSI1 clock test results (set once at boot, stable afterwards). */
        RtlInitUnicodeString(&name, L"Csi1ClkApplied");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->Csi1ClkApplied ? 1u : 0u);
        RtlInitUnicodeString(&name, L"Csi1ClkOrig");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->Csi1ClkOrig), context->Csi1ClkOrig);
        RtlInitUnicodeString(&name, L"Csi1ClkAfter");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->Csi1ClkAfter), context->Csi1ClkAfter);
        RtlInitUnicodeString(&name, L"Csi1RcgCmdBefore");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->Csi1RcgCmdBefore);
        RtlInitUnicodeString(&name, L"Csi1RcgCmdAfter");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->Csi1RcgCmdAfter);
        RtlInitUnicodeString(&name, L"Csi1RcgCfg");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->Csi1RcgCfg);
        /* v0.4.11 CSI clock-mux at AVS open/close (csimux.c). Statuses are raw platform
         * Invoke returns (0 == success). Snapshots: 10 ULONGs, CAMSS top +0x20..+0x44. */
        RtlInitUnicodeString(&name, L"MuxHeld");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->MuxHeld ? 1u : 0u);
        RtlInitUnicodeString(&name, L"MuxOpenCount");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->MuxOpenCount);
        RtlInitUnicodeString(&name, L"MuxCloseCount");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->MuxCloseCount);
        RtlInitUnicodeString(&name, L"MuxOpenNested");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->MuxOpenNested);
        RtlInitUnicodeString(&name, L"MuxCloseUnmatched");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->MuxCloseUnmatched);
        RtlInitUnicodeString(&name, L"MuxSkipped");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->MuxSkipped);
        RtlInitUnicodeString(&name, L"MuxActivateStatus");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->MuxActivateStatus);
        RtlInitUnicodeString(&name, L"MuxConfigStatus");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->MuxConfigStatus);
        RtlInitUnicodeString(&name, L"MuxReleaseStatus");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->MuxReleaseStatus);
        RtlInitUnicodeString(&name, L"MuxDeactivateStatus");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->MuxDeactivateStatus);
        RtlInitUnicodeString(&name, L"MuxOpenMs");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->MuxOpenMs);
        RtlInitUnicodeString(&name, L"MuxBeforeOpen");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->MuxBeforeOpen), context->MuxBeforeOpen);
        RtlInitUnicodeString(&name, L"MuxAfterOpen");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->MuxAfterOpen), context->MuxAfterOpen);
        RtlInitUnicodeString(&name, L"MuxAfterClose");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->MuxAfterClose), context->MuxAfterClose);
        RtlInitUnicodeString(&name, L"IspifSamples");
        (void)WdfRegistryAssignValue(
            detectionKey, &name, REG_BINARY,
            ispifCount * (ULONG)sizeof(LUMIA_ISPIF_SAMPLE), ispifCopy);
        RtlInitUnicodeString(&name, L"AvsLog");
        (void)WdfRegistryAssignValue(
            detectionKey, &name, REG_BINARY,
            logCount * (ULONG)sizeof(LUMIA_AVS_LOG_ENTRY), logCopy);
        RtlInitUnicodeString(&name, L"AvsCmdCounts");
        (void)WdfRegistryAssignValue(
            detectionKey, &name, REG_BINARY, (ULONG)sizeof(countsCopy), countsCopy);
        /* v0.4.13: per-call VFE-domain snapshots, same slot order as AvsLog (24 bytes each). */
        RtlInitUnicodeString(&name, L"AvsVfe");
        (void)WdfRegistryAssignValue(
            detectionKey, &name, REG_BINARY,
            logCount * (ULONG)sizeof(vfeCopy[0]), vfeCopy);
        /* v0.4.13 MMU1 probe results (the breadcrumbs also write these, flushed, during the probe). */
        RtlInitUnicodeString(&name, L"Mmu1ProbeStage");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->Mmu1ProbeStage);
        RtlInitUnicodeString(&name, L"Mmu1Idr0");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->Mmu1Idr0);
        RtlInitUnicodeString(&name, L"Mmu1Page2Word0");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->Mmu1Page2Word0);
        RtlInitUnicodeString(&name, L"Mmu1Gate");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->Mmu1Gate), context->Mmu1Gate);
        /* v0.4.16 cmd 0x3C preview request (last SET payload, 0x28 bytes). */
        RtlInitUnicodeString(&name, L"Avs3CGetCount");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->Avs3CGetCount);
        RtlInitUnicodeString(&name, L"Avs3CSetCount");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->Avs3CSetCount);
        RtlInitUnicodeString(&name, L"Avs3CRequest");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->Avs3CRequest), context->Avs3CRequest);
        /* v0.4.18 cmd 0x16 CAMIF window actually served (+0x00..+0x1C) and counts. */
        RtlInitUnicodeString(&name, L"AvsWindowServed");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->AvsWindowServed);
        RtlInitUnicodeString(&name, L"AvsWindowZeroServed");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->AvsWindowZeroServed);
        RtlInitUnicodeString(&name, L"AvsWindow");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->AvsWindow), context->AvsWindow);
        /* v0.4.20 configured-state gating of cmd 0x15/0x16. */
        RtlInitUnicodeString(&name, L"AvsConfiguredSets");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->AvsConfiguredSets);
        RtlInitUnicodeString(&name, L"AvsGeometryGated");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->AvsGeometryGated);
        RtlInitUnicodeString(&name, L"AvsGeometryDetectionServed");   /* v0.5.4a1 */
        (void)WdfRegistryAssignULong(detectionKey, &name, context->AvsGeometryDetectionServed);
        RtlInitUnicodeString(&name, L"AvsRateGated");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->AvsRateGated);
        RtlInitUnicodeString(&name, L"AvsRateServed");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->AvsRateServed);
        /* v0.4.23 cmd 0x0E (future sensor resolution). */
        RtlInitUnicodeString(&name, L"AvsFutureResBeforeSet");   /* v0.5.2 */
        (void)WdfRegistryAssignULong(detectionKey, &name, context->AvsFutureResBeforeSet);
        RtlInitUnicodeString(&name, L"AvsFutureResAfterSet");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->AvsFutureResAfterSet);
        RtlInitUnicodeString(&name, L"AvsFutureResRequest");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->AvsFutureResRequest), context->AvsFutureResRequest);
        /* v0.5.4b mode selection (ConfigResolution per 0x3C SET): request, result, configuration. */
        {
            LUMIA_MODE_REQUEST modeRequest;
            LUMIA_MODE_RESULT modeResult;
            LUMIA_MODE_CONFIG modeConfig;
            ULONG modeCounts[12];

            WdfSpinLockAcquire(context->AvsLock);
            modeRequest = context->ModeRequest;
            modeResult = context->ModeResult;
            modeConfig = context->ModeConfig;
            modeCounts[0] = context->ModeSelected ? 1u : 0u;
            modeCounts[1] = context->ModePending ? 1u : 0u;
            modeCounts[2] = context->ModeCaptureType;
            modeCounts[3] = context->ModeSelectCount;
            modeCounts[4] = context->ModeSwitchCount;
            modeCounts[5] = context->ModeFindFailCount;
            modeCounts[6] = context->ModeConfigFailCount;
            modeCounts[7] = context->ModeUnmappedCount;
            modeCounts[8] = context->ModeNoTableCount;
            modeCounts[9] = context->ModePendingCount | (context->ModePendingResolved << 16);
            modeCounts[10] = context->ModePendingWhileStreaming;
            modeCounts[11] = context->ModeStreamStopForSet | (context->ModeConfigStatus << 16);
            WdfSpinLockRelease(context->AvsLock);
            RtlInitUnicodeString(&name, L"ModeSelected");
            (void)WdfRegistryAssignULong(detectionKey, &name, modeCounts[0]);
            RtlInitUnicodeString(&name, L"ModeSelectedDcc");
            (void)WdfRegistryAssignULong(detectionKey, &name, modeCounts[0] ? modeConfig.DccMode : 0u);
            RtlInitUnicodeString(&name, L"ModeCounts");
            (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY, (ULONG)sizeof(modeCounts), modeCounts);
            RtlInitUnicodeString(&name, L"ModeRequest");
            (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY, (ULONG)sizeof(modeRequest), &modeRequest);
            RtlInitUnicodeString(&name, L"ModeResult");
            (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY, (ULONG)sizeof(modeResult), &modeResult);
            RtlInitUnicodeString(&name, L"ModeConfig");
            (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY, (ULONG)sizeof(modeConfig), &modeConfig);
        }
        /* v0.4.15 FD power-up record (Clk order = g_LumiaFdClkOffsets: ahb, axi, core, uar). */
        RtlInitUnicodeString(&name, L"FdPowerStage");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->FdPowerStage);
        RtlInitUnicodeString(&name, L"FdGdscBefore");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->FdGdscBefore);
        RtlInitUnicodeString(&name, L"FdGdscAfter");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->FdGdscAfter);
        RtlInitUnicodeString(&name, L"FdGdscPollMs");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->FdGdscPollMs);
        RtlInitUnicodeString(&name, L"FdClkPollMs");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->FdClkPollMs);
        RtlInitUnicodeString(&name, L"FdPowerMs");
        (void)WdfRegistryAssignULong(detectionKey, &name, context->FdPowerMs);
        RtlInitUnicodeString(&name, L"FdClkBefore");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->FdClkBefore), context->FdClkBefore);
        RtlInitUnicodeString(&name, L"FdClkAfter");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->FdClkAfter), context->FdClkAfter);
        /* v0.4.14: VFE + FD domain at boot (order = g_LumiaVfeDomainOffsets). */
        RtlInitUnicodeString(&name, L"VfeDomainBoot");
        (void)WdfRegistryAssignValue(detectionKey, &name, REG_BINARY,
            (ULONG)sizeof(context->VfeDomainBoot), context->VfeDomainBoot);
        /* v0.5.0 CSI receiver + session streaming telemetry (csi.c). */
        LumiaCsiFlushValues(context, detectionKey);
        /* v0.4.13: force the hive to disk now. The v0.4.12 freeze lost every value written
         * during the Camera session because the lazy flush never ran. */
        (void)ZwFlushKey(WdfRegistryWdmGetHandle(detectionKey));
    }
    if (detectionKey != NULL) {
        WdfRegistryClose(detectionKey);
    }
    if (deviceKey != NULL) {
        WdfRegistryClose(deviceKey);
    }
    ExFreePoolWithTag(vfeCopy, LUMIA_SENSOR_POOL_TAG);
    ExFreePoolWithTag(ispifCopy, LUMIA_SENSOR_POOL_TAG);
    ExFreePoolWithTag(logCopy, LUMIA_SENSOR_POOL_TAG);
    WdfWaitLockRelease(context->AvsFlushLock);
}

/* v0.4.13: write one value into Device Parameters\Detection and flush the key (PASSIVE). */
static
VOID
LumiaAvsWriteFlushed(
    _In_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ PCWSTR Name,
    _In_ ULONG Type,
    _In_reads_bytes_(Length) PVOID Data,
    _In_ ULONG Length
    )
{
    WDFKEY deviceKey = NULL;
    WDFKEY detectionKey = NULL;
    UNICODE_STRING name;
    NTSTATUS status;

    PAGED_CODE();

    status = WdfDeviceOpenRegistryKey(
        Context->Device, PLUGPLAY_REGKEY_DEVICE, KEY_WRITE, WDF_NO_OBJECT_ATTRIBUTES, &deviceKey);
    if (NT_SUCCESS(status)) {
        RtlInitUnicodeString(&name, L"Detection");
        status = WdfRegistryCreateKey(
            deviceKey, &name, KEY_WRITE, REG_OPTION_NON_VOLATILE, NULL,
            WDF_NO_OBJECT_ATTRIBUTES, &detectionKey);
    }
    if (NT_SUCCESS(status)) {
        RtlInitUnicodeString(&name, Name);
        (void)WdfRegistryAssignValue(detectionKey, &name, Type, Length, Data);
        (void)ZwFlushKey(WdfRegistryWdmGetHandle(detectionKey));   /* on disk before returning */
    }
    if (detectionKey != NULL) {
        WdfRegistryClose(detectionKey);
    }
    if (deviceKey != NULL) {
        WdfRegistryClose(deviceKey);
    }
}

/* v0.4.13: {Sequence, TimeMs, Command, Status, VFE/FD-domain[LUMIA_VFE_DOMAIN_REGS]} of the call just logged. */
static
VOID
LumiaAvsLastCallCrumb(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG Command,
    _In_ ULONG Status
    )
{
    ULONG record[4 + LUMIA_VFE_DOMAIN_REGS];
    ULONG slot;

    PAGED_CODE();

    WdfSpinLockAcquire(Context->AvsLock);
    slot = (Context->AvsCallTotal - 1) % LUMIA_AVS_LOG_ENTRIES;
    record[0] = Context->AvsCallTotal - 1;
    record[1] = Context->AvsLastCallMs;
    record[2] = Command;
    record[3] = Status;
    RtlCopyMemory(&record[4], Context->AvsVfe[slot], sizeof(Context->AvsVfe[slot]));
    WdfSpinLockRelease(Context->AvsLock);
    LumiaAvsWriteFlushed(Context, L"AvsLastCall", REG_BINARY, record, (ULONG)sizeof(record));
}

_Use_decl_annotations_
VOID
LumiaAvsBreadcrumb(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    PCWSTR Name,
    ULONG Value
    )
{
    PAGED_CODE();
    LumiaAvsWriteFlushed(Context, Name, REG_DWORD, &Value, (ULONG)sizeof(Value));
}
_Use_decl_annotations_
NTSTATUS
LumiaAvsProbeInitialize(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    WDF_OBJECT_ATTRIBUTES attributes;
    WDF_WORKITEM_CONFIG workConfig;
    NTSTATUS status;

    PAGED_CODE();

    Context->AvsHandle.Dispatch = LumiaAvsDispatch;
    Context->AvsHandle.Slot1 = LumiaAvsSlot1;
    Context->AvsHandle.Slot2 = LumiaAvsSlot2;
    Context->AvsHandle.Context = Context;
    Context->AvsTimeBase = KeQueryPerformanceCounter(&Context->AvsPerfFrequency);

    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    attributes.ParentObject = Context->Device;
    status = WdfSpinLockCreate(&attributes, &Context->AvsLock);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    /* v0.4.11: created before the work item that uses it. */
    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    attributes.ParentObject = Context->Device;
    status = WdfWaitLockCreate(&attributes, &Context->AvsFlushLock);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    WDF_WORKITEM_CONFIG_INIT(&workConfig, LumiaAvsFlushWorkItem);
    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    attributes.ParentObject = Context->Device;
    status = WdfWorkItemCreate(&workConfig, &attributes, &Context->AvsWorkItem);
    if (!NT_SUCCESS(status)) {
        return status;
    }

    /* v0.4.11: serializes the CSI clock-mux open/close/D0Exit calls (csimux.c). */
    status = LumiaCsiMuxInitialize(Context);
    if (!NT_SUCCESS(status)) {
        return status;
    }
    /* v0.5.0: serializes session power / CSI start-stop (csi.c, sensor.c, stream.c). */
    return LumiaCsiInitialize(Context);
}

_Use_decl_annotations_
BOOLEAN
LumiaAvsProbeConsumeArm(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    WDFKEY key = NULL;
    UNICODE_STRING name;
    ULONG armed = 0;
    NTSTATUS status;

    PAGED_CODE();

    Context->AvsProbeArmedSeen = FALSE;
    status = WdfDriverOpenParametersRegistryKey(
        WdfGetDriver(), KEY_READ | KEY_WRITE, WDF_NO_OBJECT_ATTRIBUTES, &key);
    if (!NT_SUCCESS(status)) {
        Context->AvsArmReadStatus = (ULONG)status;
        return FALSE;
    }

    RtlInitUnicodeString(&name, L"AvsProbeArmed");
    status = WdfRegistryQueryULong(key, &name, &armed);
    Context->AvsArmReadStatus = (ULONG)status;
    if (NT_SUCCESS(status) && armed == 1) {
        /* One-shot: clear and FLUSH before anything can expose the interface. */
        status = WdfRegistryAssignULong(key, &name, 0);
        if (NT_SUCCESS(status)) {
            status = ZwFlushKey(WdfRegistryWdmGetHandle(key));
        }
        Context->AvsArmReadStatus = (ULONG)status;
        Context->AvsProbeArmedSeen = NT_SUCCESS(status);
    }
    WdfRegistryClose(key);
    return Context->AvsProbeArmedSeen;
}

_Use_decl_annotations_
BOOLEAN
LumiaAvsProbeHandleIoctl(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    WDFREQUEST Request,
    size_t OutputBufferLength,
    ULONG IoControlCode
    )
{
    PIRP irp;
    PVOID out;

    if (((IoControlCode >> 2) & 0xFFF) != 0x9AA) {
        return FALSE;
    }
    if (!Context->AvsProbeActive || Context->Role != LumiaSensorRear) {
        return FALSE;
    }

    /* METHOD_NEITHER internal IOCTL from a kernel caller: output is Irp->UserBuffer. */
    irp = WdfRequestWdmGetIrp(Request);
    out = irp->UserBuffer;
    if (out == NULL || OutputBufferLength < sizeof(PVOID)) {
        WdfRequestComplete(Request, STATUS_INVALID_PARAMETER);
        return TRUE;
    }

    *(PVOID *)out = &Context->AvsHandle;
    WdfSpinLockAcquire(Context->AvsLock);
    ++Context->AvsGetFnTableCount;
    WdfSpinLockRelease(Context->AvsLock);
    WdfWorkItemEnqueue(Context->AvsWorkItem);

    WdfRequestCompleteWithInformation(Request, STATUS_SUCCESS, sizeof(PVOID));

    /* v0.4.3: earliest point AVS uses us; the ISP is started by now. */
    LumiaIspClockActivate(Context, LUMIA_ISP_CLOCK_TRIGGER_GETFNTABLE);
    /* v0.4.5: map the ISPIF + MMCC camera pages now (PASSIVE) and take one baseline sample. */
    LumiaIspifProbeMap(Context);
    WdfWorkItemEnqueue(Context->AvsWorkItem);
    return TRUE;
}
