/*
 * v0.3.0 sensor stream test -- the FIRST build that writes sensor registers.
 *
 * Every write comes from the original stack, nothing is invented:
 *  - g_LumiaDccIdle / g_LumiaDccMode are generated at build time from the original
 *    module file 0AEACA05.dcc (tools/gen_dcc_tables.py), expanded with the rules of
 *    the original cam_drv_SMIApp_apply_register_settings (FUN_004138dc).
 *  - Order and control writes follow the original rear library
 *    (qccamrearsensor_primarySMIApp8994.sys):
 *      config:  apply IDLE block (FUN_0040c5b0)
 *      start:   apply mode block 0x1C+N (FUN_0040dc44), then unpause (FUN_00411d2c):
 *               0x0100 = 0x01 (mode_select streaming), 0x0138 = 0x01
 *      stop:    pause (FUN_00411a2c): 0x0138 = 0x00, 0x0106 = 0x00, 0x0100 = 0x00
 *  - Proof of streaming is read-only: SMIA frame_count 0x0005 (read by the original
 *    pause path) must change while streaming.
 *
 * Not done here (needs separate RE): frame/line length and exposure/gain updates
 * (cam_drv_SMIApp_update_configs), OIS, CSIPHY/CSID/VFE. The sensor streams into an
 * unconfigured CSI receiver; no frame is captured by this build.
 * (Later: v0.5.0 added the CSI receiver (csi.c), v0.5.3 the 0x0101 orientation, v0.5.4b the
 * selected mode block with its 0x0342/0x0340 line/frame length. Exposure/gain and OIS are still
 * not written.)
 */
#include "lumia_sensor.h"
#include "lumia_dcc_tables.h"

#define LUMIA_TABLE_IDLE 1u
#define LUMIA_TABLE_MODE 2u
#define LUMIA_TABLE_CTRL 3u

static
void
LumiaStreamDelayMs(
    _In_ ULONG Milliseconds
    )
{
    LARGE_INTEGER interval;
    interval.QuadPart = -(LONGLONG)Milliseconds * 10000;
    KeDelayExecutionThread(KernelMode, FALSE, &interval);
}

static
ULONG
LumiaStreamRead8(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ USHORT Register
    )
{
    UCHAR value = 0;
    if (!NT_SUCCESS(LumiaSensorCciRead(Context, LUMIA_STREAM_EXPECTED_SLAVE, Register,
            LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 1, &value))) {
        return 0xFFFFFFFF;
    }
    return value;
}

static
ULONG
LumiaStreamRead16(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ USHORT Register
    )
{
    UCHAR value[2] = { 0 };
    if (!NT_SUCCESS(LumiaSensorCciRead(Context, LUMIA_STREAM_EXPECTED_SLAVE, Register,
            LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER, 2, value))) {
        return 0xFFFFFFFF;
    }
    return ((ULONG)value[0] << 8) | value[1];
}

static
BOOLEAN
LumiaStreamWrite(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG Table,
    _In_ ULONG Index,
    _In_ USHORT Register,
    _In_ USHORT Length,
    _In_reads_bytes_(Length) const UCHAR *Data
    )
{
    ULONG cciStatus = 0xFFFFFFFF;
    if (!NT_SUCCESS(LumiaSensorCciWrite(Context, LUMIA_STREAM_EXPECTED_SLAVE, Register,
            Length, Data, &cciStatus))) {
        Context->StreamFailIndex = (Table << 16) | (Index & 0xFFFF);
        Context->StreamFailRegister = Register;
        Context->StreamFailCciStatus = cciStatus;
        return FALSE;
    }
    ++Context->StreamBurstsWritten;
    return TRUE;
}

static
BOOLEAN
LumiaStreamApplyTable(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG Table,
    _In_reads_(Count) const LUMIA_DCC_WRITE *Writes,
    _In_ ULONG Count
    )
{
    ULONG index;
    for (index = 0; index < Count; ++index) {
        if (!LumiaStreamWrite(Context, Table, index, Writes[index].Register,
                Writes[index].Length, Writes[index].Data)) {
            return FALSE;
        }
    }
    return TRUE;
}

static
ULONG
LumiaStreamGate(
    _In_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    if (Context->Role != LumiaSensorRear) return 1;
    if (!Context->Identity.Detected) return 2;
    if (Context->FoundCciIndex != LUMIA_STREAM_EXPECTED_CCI_INDEX) return 3;
    if (Context->Identity.ScanAddress != LUMIA_STREAM_EXPECTED_SLAVE) return 4;
    if (Context->Identity.ModelId != LUMIA_STREAM_EXPECTED_MODULE_MODEL) return 5;
    if (Context->Identity.Manufacturer != LUMIA_STREAM_EXPECTED_MODULE_MFR) return 6;
    if (Context->Identity.Revision != LUMIA_STREAM_EXPECTED_MODULE_REV) return 7;
    if (Context->Identity.SensorModelId != LUMIA_STREAM_EXPECTED_SENSOR_MODEL) return 8;
    return 0;
}

_Use_decl_annotations_
void
LumiaSensorStreamTest(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    static const UCHAR one = 0x01;
    static const UCHAR zero = 0x00;
    BOOLEAN streamOnAttempted = FALSE;
    BOOLEAN savedOverride;
    USHORT savedIndex;
    ULONG sample;

    PAGED_CODE();

    Context->StreamStage = LUMIA_STREAM_STAGE_NOT_RUN;
    Context->StreamBurstsWritten = 0;
    Context->StreamFailIndex = 0xFFFFFFFF;
    Context->StreamFailRegister = 0;
    Context->StreamFailCciStatus = 0;
    Context->StreamStopStatus = 0xFFFFFFFF;
    RtlFillMemory(Context->StreamFrameCount, sizeof(Context->StreamFrameCount), 0xFF);

    Context->StreamGateReason = LumiaStreamGate(Context);
    if (Context->StreamGateReason != 0) {
        Context->StreamStage = LUMIA_STREAM_STAGE_GATE_FAILED;
        LUMIA_SENSOR_LOG(DPFLTR_INFO_LEVEL, "Stream test skipped: gate %lu\n",
            Context->StreamGateReason);
        return;
    }

    savedOverride = Context->UseCciIndexOverride;
    savedIndex = Context->CciIndexOverride;
    Context->UseCciIndexOverride = TRUE;
    Context->CciIndexOverride = (USHORT)LUMIA_STREAM_EXPECTED_CCI_INDEX;

    /* The sensor must not already be streaming (power-on default of 0x0100 is 0). */
    Context->StreamModeSelectBefore = LumiaStreamRead8(Context, 0x0100);
    if (Context->StreamModeSelectBefore != 0) {
        Context->StreamGateReason = 9;
        Context->StreamStage = LUMIA_STREAM_STAGE_GATE_FAILED;
        goto Restore;
    }

    if (!LumiaStreamApplyTable(Context, LUMIA_TABLE_IDLE, g_LumiaDccIdle,
            (ULONG)LUMIA_DCC_IDLE_COUNT)) {
        Context->StreamStage = LUMIA_STREAM_STAGE_WRITE_FAILED;
        goto Restore;
    }
    Context->StreamStage = LUMIA_STREAM_STAGE_IDLE_WRITTEN;

    if (!LumiaStreamApplyTable(Context, LUMIA_TABLE_MODE, g_LumiaDccMode,
            (ULONG)LUMIA_DCC_MODE_COUNT)) {
        Context->StreamStage = LUMIA_STREAM_STAGE_WRITE_FAILED;
        goto Restore;
    }
    Context->StreamStage = LUMIA_STREAM_STAGE_MODE_WRITTEN;

    Context->StreamFrameLength = LumiaStreamRead16(Context, 0x0340);
    Context->StreamLineLength = LumiaStreamRead16(Context, 0x0342);
    Context->StreamCoarseIntegration = LumiaStreamRead16(Context, 0x0202);
    Context->StreamFrameCountBefore = LumiaStreamRead8(Context, 0x0005);

    /* Unpause exactly as the original does for module 0x0A/0xEACA. */
    streamOnAttempted = TRUE;
    if (!LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 0, 0x0100, 1, &one) ||
        !LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 1, 0x0138, 1, &one)) {
        Context->StreamStage = LUMIA_STREAM_STAGE_WRITE_FAILED;
        goto Stop;
    }
    Context->StreamStage = LUMIA_STREAM_STAGE_STREAM_ON;

    for (sample = 0; sample < LUMIA_STREAM_SAMPLE_COUNT; ++sample) {
        LumiaStreamDelayMs(LUMIA_STREAM_SAMPLE_INTERVAL_MS);
        Context->StreamFrameCount[sample] = LumiaStreamRead8(Context, 0x0005);
    }
    Context->StreamModeSelectOn = LumiaStreamRead8(Context, 0x0100);

Stop:
    if (streamOnAttempted) {
        BOOLEAN ok = TRUE;
        /* Pause, slow path, as the original: 0x0138=0, 0x0106=0, 0x0100=0. */
        ok &= LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 2, 0x0138, 1, &zero);
        ok &= LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 3, 0x0106, 1, &zero);
        ok &= LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 4, 0x0100, 1, &zero);
        Context->StreamStopStatus = ok ? 0 : 1;
        LumiaStreamDelayMs(100);
        Context->StreamModeSelectAfterStop = LumiaStreamRead8(Context, 0x0100);
        Context->StreamFrameCountAfterStop = LumiaStreamRead8(Context, 0x0005);
        if (ok && Context->StreamStage == LUMIA_STREAM_STAGE_STREAM_ON) {
            Context->StreamStage = LUMIA_STREAM_STAGE_STOPPED;
        }
    }

Restore:
    Context->UseCciIndexOverride = savedOverride;
    Context->CciIndexOverride = savedIndex;
    LUMIA_SENSOR_LOG(
        DPFLTR_INFO_LEVEL,
        "Stream test: stage=%lu bursts=%lu fail=0x%lX frameBefore=0x%lX first=0x%lX last=0x%lX\n",
        Context->StreamStage,
        Context->StreamBurstsWritten,
        Context->StreamFailIndex,
        Context->StreamFrameCountBefore,
        Context->StreamFrameCount[0],
        Context->StreamFrameCount[LUMIA_STREAM_SAMPLE_COUNT - 1]);
}

/*
 * v0.5.0 AVS session streaming (cmd 0x02 / 0x03), W10M order (SENSOR_STREAMING_W10M.md,
 * CSI_RECEIVER_REGISTER_SPEC.md):
 *   start (FUN_00403044): [IDLE block - W10M applies it before start, at configure]
 *                         CSI start (FUN_0041ddd4) -> mode block (FUN_004138dc 0x1C+n)
 *                         -> unpause (FUN_00411d2c: 0x0100 = 1, 0x0138 = 1) -> FUN_0041ee08 clears.
 *   stop  (FUN_0040323c): pause (FUN_00411a2c: 0x0138 = 0, 0x0106 = 0, 0x0100 = 0)
 *                         -> 1000 us -> CSI stop (FUN_0041ed44).
 * The sensor writes are the v0.3.0 tables and controls (streaming verified on the device).
 * W10M's update-configs / exposure steps (FUN_00411064, FUN_004163b8, FUN_004154c0) are not done:
 * the sensor streams with the mode block's own frame length / exposure (v0.3.0 [HW]).
 * Caller holds SessionLock; PASSIVE_LEVEL (AVS issues sensor commands at PASSIVE [HW]).
 */
static
ULONG
LumiaSessionNowMs(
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

static
VOID
LumiaSessionRecordWrites(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    Context->SessionBursts = Context->StreamBurstsWritten;
    Context->SessionFailIndex = Context->StreamFailIndex;
    Context->SessionFailRegister = Context->StreamFailRegister;
    Context->SessionFailCciStatus = Context->StreamFailCciStatus;
}

/*
 * v0.5.3 image orientation, a port of the W10M rear sensor (CAMERA_ORIENTATION.md):
 *  - FUN_00408528: registry SOFTWARE\OEM\MMO\Camera\RFC\Rotation FlipMirror == 1 -> rotation flag
 *    ctx+0x2E728 = 3. W10M's camcalibration.inf installs FlipMirror = 1 for the rear camera (RFC).
 *    The phone's WOA image has no such key, so our driver keeps the value in its own Parameters key
 *    and uses 1 when it is absent.
 *  - FUN_0040abd8: an extra XOR 3 only for sensor models 0x3BB / 0x7A3 (rev 1). Not this module
 *    (0xEACA, enforced by LumiaStreamGate).
 *  - FUN_00407554 (SMIApp_SetSensorModeOffLine): o = client orientation (ctx+0x3C, sensor cmd 0x52;
 *    W10M's PrepareHardware sends 0, the ARM64 AVS never sends 0x52) XOR the rotation flag; the
 *    config request carries o with its two bits swapped (o.bit0 -> 2, o.bit1 -> 1).
 *  - FUN_0040c5b0 -> FUN_00411064: SMIA++ 0x0101 (image_orientation) = that value & 3.
 * For FlipMirror = 1 the value is 3 (horizontal mirror + vertical flip, a 180-degree turn).
 */
_Use_decl_annotations_
VOID
LumiaSensorReadOrientationConfig(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    WDFKEY key = NULL;
    UNICODE_STRING name;
    ULONG flipMirror = 1;
    ULONG rotation;
    NTSTATUS status;

    PAGED_CODE();

    status = WdfDriverOpenParametersRegistryKey(
        WdfGetDriver(), KEY_READ, WDF_NO_OBJECT_ATTRIBUTES, &key);
    if (NT_SUCCESS(status)) {
        ULONG value = 0;
        RtlInitUnicodeString(&name, L"FlipMirror");
        status = WdfRegistryQueryULong(key, &name, &value);
        if (NT_SUCCESS(status)) {
            flipMirror = value;
        }
        WdfRegistryClose(key);
    }
    Context->FlipMirrorReadStatus = (ULONG)status;
    Context->FlipMirror = flipMirror;

    /* FUN_00408528; XOR with the client orientation (cmd 0x52), which is 0 here. */
    rotation = (flipMirror == 1) ? 3u : 0u;
    Context->ImageOrientation = ((rotation & 1u) << 1) | ((rotation & 2u) >> 1);   /* FUN_00407554 */
}

/*
 * W10M FUN_00406b20: Bayer format for the mode records, indexed by the readout orientation and the
 * sensor's pixel order. The table equals map[pixel_order XOR 0x0101] with SMIA++ pixel_order codes
 * (0 GRBG, 1 RGGB, 2 BGGR, 3 GBRG) and map = {3, 4, 2, 1}. The ARM64 AVS turns cmd 0x14 format 1..4
 * into the VFE pixel pattern 3..0 (VFE_OPERATION_CONFIG.md), i.e. 1 GBRG, 2 BGGR, 3 GRBG, 4 RGGB.
 * v0.5.2 and earlier sent pixel_order + 1 (= 2 for this sensor's RGGB) with 0x0101 = 0: red and blue
 * were swapped in the saved frames (CAMERA_ORIENTATION.md).
 */
_Use_decl_annotations_
ULONG
LumiaSensorBayerFormat(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    static const ULONG map[4] = { 3, 4, 2, 1 };
    return map[((ULONG)Context->Identity.PixelOrder ^ Context->ImageOrientation) & 3u];
}

static
VOID
LumiaSessionPause(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    static const UCHAR zero = 0x00;
    (void)LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 2, 0x0138, 1, &zero);
    (void)LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 3, 0x0106, 1, &zero);
    (void)LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 4, 0x0100, 1, &zero);
}

/*
 * v0.5.4b Phase 1: the selected mode (avsprobe.c ConfigResolution) when there is one, else exactly
 * the v0.5.4a1 fixed mode 4 (no 0x0340/0x0342 write). W10M stream start (cam_drv_SMIApp_mode_control
 * STREAMING, FUN_0040dc44): apply mode block 0x1C+mode (FUN_004138dc), then update_configs
 * (FUN_00411064): 0x0101 orientation, 0x0342 = descriptor +0x7E (its cache is reset at start, so it
 * is always written), 0x0340 = +0x8A (written when it differs from the last write; we write it at
 * every start - same register state), then the unpause. No 0x0104 hold at start: W10M holds only
 * when it reconfigures a streaming entry (FUN_0040c5b0). Exposure/gain (0x0202/0x0204/0x020E..) are
 * not written: AEC is not ported (the DCC values stay, as in v0.5.4a1).
 */
_Use_decl_annotations_
ULONG
LumiaSensorSessionStreamStart(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    BOOLEAN Configured,
    const LUMIA_MODE_CONFIG *Mode
    )
{
    static const UCHAR one = 0x01;
    const LUMIA_DCC_BLOCK *block = NULL;
    const LUMIA_DCC_WRITE *modeWrites = g_LumiaDccMode;
    ULONG modeCount = (ULONG)LUMIA_DCC_MODE_COUNT;
    ULONG sample;

    PAGED_CODE();

    ++Context->SessionStartCount;
    Context->SessionStartMs = LumiaSessionNowMs(Context);

    if (Context->Role != LumiaSensorRear) {
        Context->SessionGate = LUMIA_SESSION_GATE_NOT_REAR;
    } else if (!Context->SessionPowered || Context->SessionPowerStage != 5) {
        Context->SessionGate = LUMIA_SESSION_GATE_NOT_POWERED;
    } else if (LumiaStreamGate(Context) != 0) {
        Context->SessionGate = LUMIA_SESSION_GATE_IDENTITY;
    } else if (!Configured) {
        Context->SessionGate = LUMIA_SESSION_GATE_NOT_CONFIGURED;
    } else if (Context->CsidBase == NULL || Context->CsiphyBase == NULL) {
        Context->SessionGate = LUMIA_SESSION_GATE_CSI_UNMAPPED;
    } else if (Context->SessionStreaming) {
        Context->SessionGate = LUMIA_SESSION_GATE_ALREADY_ON;
    } else {
        Context->SessionGate = LUMIA_SESSION_GATE_OK;
    }
    if (Context->SessionGate != LUMIA_SESSION_GATE_OK) {
        /* Same answer as the v0.4.x probe: acknowledged, no hardware touched. */
        return 0;
    }

    Context->StreamBurstsWritten = 0;
    Context->StreamFailIndex = 0xFFFFFFFF;
    Context->StreamFailRegister = 0;
    Context->StreamFailCciStatus = 0;
    RtlFillMemory(Context->SessionFrameCount, sizeof(Context->SessionFrameCount), 0xFF);
    Context->SessionStartStage = LUMIA_SESSION_STAGE_NONE;

    Context->SessionModeSelectBefore = LumiaStreamRead8(Context, 0x0100);
    if (Context->SessionModeSelectBefore != 0) {
        Context->SessionGate = LUMIA_SESSION_GATE_SENSOR_BUSY;
        return 0;
    }

    /* v0.5.4b: the selected mode's DCC block (the generated g_LumiaDccBlocks entry). */
    if (Mode != NULL && Mode->Status == LUMIA_CONFIG_OK) {
        block = LumiaModesDccBlock(Mode->DccMode);
    }
    if (block != NULL && block->Writes != NULL && block->WriteCount != 0 &&
        Mode->LineLength != 0 && Mode->LineLength <= 0xFFFFu &&
        Mode->FrameLength != 0 && Mode->FrameLength <= 0xFFFFu) {
        modeWrites = block->Writes;
        modeCount = block->WriteCount;
        Context->SessionDccMode = block->DccMode;
        Context->SessionModeSelected = 1;
    } else {
        block = NULL;
        Context->SessionDccMode = LUMIA_DCC_MODE_NUMBER;
        Context->SessionModeSelected = 0;
    }
    Context->SessionLineLengthWritten = 0;
    Context->SessionFrameLengthWritten = 0;
    Context->SessionLineLengthReadback = 0xFFFFFFFF;
    Context->SessionFrameLengthReadback = 0xFFFFFFFF;
    Context->SessionCoarseReadback = 0xFFFFFFFF;

    if (!LumiaStreamApplyTable(Context, LUMIA_TABLE_IDLE, g_LumiaDccIdle,
            (ULONG)LUMIA_DCC_IDLE_COUNT)) {
        Context->SessionStartStage = LUMIA_SESSION_STAGE_FAILED;
        LumiaSessionRecordWrites(Context);
        return 1;
    }
    Context->SessionStartStage = LUMIA_SESSION_STAGE_IDLE_WRITTEN;

    Context->SessionSettleCount = LumiaCsiStart(Context, block != NULL ? Mode->SettleCount : 0);
    Context->SessionStartStage = LUMIA_SESSION_STAGE_CSI_STARTED;

    if (!LumiaStreamApplyTable(Context, LUMIA_TABLE_MODE, modeWrites, modeCount)) {
        LumiaCsiStop(Context);
        Context->SessionStartStage = LUMIA_SESSION_STAGE_FAILED;
        LumiaSessionRecordWrites(Context);
        return 1;
    }
    Context->SessionStartStage = LUMIA_SESSION_STAGE_MODE_WRITTEN;

    /*
     * v0.5.3: image orientation (W10M update_configs FUN_00411064, 8-bit 0x0101). The sensor is still
     * in standby here (0x0100 = 0), so the value takes effect with the first frame; W10M's 0x0104
     * grouped-parameter hold around it is only needed for changes while streaming. The DCC tables
     * never write 0x0101.
     */
    {
        UCHAR orientation = (UCHAR)(Context->ImageOrientation & 3u);
        if (!LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 5, 0x0101, 1, &orientation)) {
            LumiaCsiStop(Context);
            Context->SessionStartStage = LUMIA_SESSION_STAGE_FAILED;
            LumiaSessionRecordWrites(Context);
            return 1;
        }
        Context->SessionOrientationReadback = LumiaStreamRead8(Context, 0x0101);
    }

    /* v0.5.4b: update_configs line length then frame length (16-bit big-endian, SMIA++). */
    if (block != NULL) {
        UCHAR lineLength[2];
        UCHAR frameLength[2];

        lineLength[0] = (UCHAR)(Mode->LineLength >> 8);
        lineLength[1] = (UCHAR)Mode->LineLength;
        frameLength[0] = (UCHAR)(Mode->FrameLength >> 8);
        frameLength[1] = (UCHAR)Mode->FrameLength;
        if (!LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 6, 0x0342, 2, lineLength) ||
            !LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 7, 0x0340, 2, frameLength)) {
            LumiaCsiStop(Context);
            Context->SessionStartStage = LUMIA_SESSION_STAGE_FAILED;
            LumiaSessionRecordWrites(Context);
            return 1;
        }
        Context->SessionLineLengthWritten = Mode->LineLength;
        Context->SessionFrameLengthWritten = Mode->FrameLength;
    }
    /* Read-only: what the sensor will stream with (both paths). */
    Context->SessionFrameLengthReadback = LumiaStreamRead16(Context, 0x0340);
    Context->SessionLineLengthReadback = LumiaStreamRead16(Context, 0x0342);
    Context->SessionCoarseReadback = LumiaStreamRead16(Context, 0x0202);

    if (!LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 0, 0x0100, 1, &one) ||
        !LumiaStreamWrite(Context, LUMIA_TABLE_CTRL, 1, 0x0138, 1, &one)) {
        LumiaSessionPause(Context);
        LumiaCsiStop(Context);
        Context->SessionStartStage = LUMIA_SESSION_STAGE_FAILED;
        LumiaSessionRecordWrites(Context);
        return 1;
    }
    Context->SessionStreaming = TRUE;
    Context->SessionStartStage = LUMIA_SESSION_STAGE_STREAMING;

    LumiaCsiPostStart(Context);

    /* Read-only proof of streaming: SMIA frame_count 0x0005 must advance. */
    for (sample = 0; sample < LUMIA_SESSION_FRAME_SAMPLES; ++sample) {
        LumiaStreamDelayMs(40);
        Context->SessionFrameCount[sample] = LumiaStreamRead8(Context, 0x0005);
    }
    Context->SessionModeSelectOn = LumiaStreamRead8(Context, 0x0100);
    LumiaSessionRecordWrites(Context);
    LUMIA_SENSOR_LOG(DPFLTR_INFO_LEVEL, "Session stream on: csiWrites=%lu bursts=%lu frames=%lx,%lx,%lx\n",
        Context->CsiWrites, Context->SessionBursts, Context->SessionFrameCount[0],
        Context->SessionFrameCount[1], Context->SessionFrameCount[2]);
    return 0;
}

_Use_decl_annotations_
VOID
LumiaSensorSessionStreamStop(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    LARGE_INTEGER interval;

    PAGED_CODE();

    ++Context->SessionStopCount;
    if (!Context->SessionStreaming) {
        return;
    }
    Context->SessionStopMs = LumiaSessionNowMs(Context);
    /* Read-only: CSI receiver counters after streaming, before anything is stopped. */
    LumiaCsiSnapshot(Context, Context->CsiCsidStatusStop, Context->CsiPhyStatusStop);
    Context->SessionFrameCountAtStop = LumiaStreamRead8(Context, 0x0005);

    LumiaSessionPause(Context);
    interval.QuadPart = -1000 * 10;   /* W10M FUN_0041fa84(1000) */
    KeDelayExecutionThread(KernelMode, FALSE, &interval);
    LumiaCsiStop(Context);

    Context->SessionStreaming = FALSE;
    Context->SessionStartStage = LUMIA_SESSION_STAGE_STOPPED;
}
