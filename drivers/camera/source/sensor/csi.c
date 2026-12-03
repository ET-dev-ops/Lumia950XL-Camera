/*
 * v0.5.0 CSI receiver (CSID0 + CSIPHY0) for the rear sensor, ported from the Windows 10 Mobile
 * rear sensor driver qccamrearsensor_primarySMIApp8994.arm.sys.
 * Spec and evidence: reverse-engineering/reports/CSI_RECEIVER_REGISTER_SPEC.md
 * (and REAR_SENSOR_CSI_PROGRAMMING.md, which it confirms).
 *
 * [V] = decoded from the shipped W10M binary. Nothing here is invented:
 *  - Register blocks: W10M EvtDevicePrepareHardware (FUN_0083d220) maps the node's 1st MEM resource
 *    as the CSID base and the 2nd as the CSIPHY base. For CAMS (ACPI\QCOM2434, this device) these
 *    are 0xFDA08000 and 0xFDA0AC00 [V ACPI].
 *  - Start (FUN_0041ddd4 CSID, then FUN_0041e8b4 CSIPHY default mode): reset, then the writes below
 *    in the original's order. Called before the sensor stream-on (AVS cmd 0x02, FUN_00403044).
 *  - Post start (FUN_0041ee08): CSID +0x60 = 0xFFFFFFFF, CSIPHY +0x164 = 1 (assembly-verified slot).
 *  - Stop (FUN_0041ed44, default mode): CSIPHY +0x140 = 1 then 0, CSIPHY +0x144 = 0.
 *  - Inputs (mode 4, 2672x1504 RAW10): 4 lanes [DCC], RAW10 DT 0x2B [DCC + V W10M ch0],
 *    settle 21 from the W10M ConfigResolution formula with the DCC link rate [V formula, DCC rate],
 *    no lane map / PHY 0 / default mode (the ARM64 AVS sends no 0x4F/0x50/0x51/0x52) [HW].
 *  - v0.5.4b: the settle comes from the selected mode (LumiaModesConfigure: FUN_00407bc8 DDR clock,
 *    ConfigResolution settle formula); the fixed value above when no mode is selected. Lanes and the
 *    RAW10 data type are the same for every mode of the interim RAW10 set.
 *
 * Deliberate difference: only CID 0 (the RAW10 image) is routed. W10M also routes the embedded-data
 * channels (DT 0x12 / 0x36), but their virtual channel is not evidenced; the AVS pixel path uses
 * CID 0 only (our cmd 0x11 table: one PIXEL channel, nCID 0).
 *
 * Every function here is PASSIVE_LEVEL; callers hold SessionLock. The W10M 1 us waits are minimums
 * (FUN_0041fa84 spins >= 10 us); KeDelayExecutionThread waits at least that long.
 */
#include "lumia_sensor.h"
#include "lumia_dcc_tables.h"

/* ---- values (all derived from evidence; C_ASSERTs pin them to the decoded numbers) ---------- */

#define LUMIA_CSI_LANES        LUMIA_DCC_MODE_LANES
#define LUMIA_CSI_PHY_INDEX    0u
/* W10M FUN_0041da00, no lane map: dl0..dl3 = 0, 2, 3, 4. */
#define LUMIA_CSID_CORE_CTRL0  ((LUMIA_CSI_LANES - 1u) | (0u << 4) | (2u << 8) | (3u << 12) | (4u << 16))
#define LUMIA_CSID_CORE_CTRL1  ((LUMIA_CSI_PHY_INDEX << 17) | 0x1000Fu)
/* RAW10 image: MIPI CSI-2 data type 0x2B (W10M ch0 entry +0x11C = 0x2B). */
#define LUMIA_CSI_IMAGE_DT     0x2Bu
/* W10M FUN_0041da98 for ch0: (entry+0x124 = 2) << 4 | (entry+0x128 == 2 -> bit0). */
#define LUMIA_CSID_CID0_CFG    ((2u << 4) | 1u)
/* W10M ConfigResolution: DDRClk = lane bit rate / 2; settle = ((4e9/DDR + 100) * 200e6)/1e9 + 0.5. */
#define LUMIA_CSI_DDR_MHZ      (LUMIA_DCC_MODE_LINK_MBPS / LUMIA_DCC_MODE_LANES / 2u)
#define LUMIA_CSI_SETTLE       ((((4000000u / LUMIA_CSI_DDR_MHZ) + 100000u) * 200u + 500000u) / 1000000u)
/* W10M FUN_0041dbe8(lanes=4, no map, default, enable 1, last 1): bit0 | lane bits 1..5. */
#define LUMIA_CSIPHY_LANE_EN   0x3Fu

C_ASSERT(LUMIA_CSI_LANES == 4u);
C_ASSERT(LUMIA_DCC_MODE_CSI_FORMAT == 0x0A0Au);
C_ASSERT(LUMIA_CSID_CORE_CTRL0 == 0x00043203u);
C_ASSERT(LUMIA_CSID_CORE_CTRL1 == 0x0001000Fu);
C_ASSERT(LUMIA_CSID_CID0_CFG == 0x21u);
C_ASSERT(LUMIA_CSI_DDR_MHZ == 576u);
C_ASSERT(LUMIA_CSI_SETTLE == 21u);

/* W10M FUN_0041db54(1..4, default): per-lane flags at +0x068, +0x0A8, +0x0E8, +0x128. */
static const ULONG g_LumiaCsiphyLaneFlags[4] = { 0x04u, 0x28u, 0x18u, 0x08u };

static
VOID
LumiaCsiWaitUs(
    _In_ ULONG Microseconds
    )
{
    LARGE_INTEGER interval;
    interval.QuadPart = -(LONGLONG)Microseconds * 10;
    KeDelayExecutionThread(KernelMode, FALSE, &interval);
}

static
VOID
LumiaCsiW(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ volatile ULONG *Base,
    _In_ ULONG Offset,
    _In_ ULONG Value
    )
{
    WRITE_REGISTER_ULONG((volatile ULONG *)((volatile UCHAR *)Base + Offset), Value);
    ++Context->CsiWrites;
}

static
ULONG
LumiaCsiR(
    _In_ volatile ULONG *Base,
    _In_ ULONG Offset
    )
{
    return READ_REGISTER_ULONG((volatile ULONG *)((volatile UCHAR *)Base + Offset));
}

_Use_decl_annotations_
NTSTATUS
LumiaCsiInitialize(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    WDF_OBJECT_ATTRIBUTES attributes;

    PAGED_CODE();

    WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
    attributes.ParentObject = Context->Device;
    return WdfWaitLockCreate(&attributes, &Context->SessionLock);
}

_Use_decl_annotations_
VOID
LumiaCsiRecordResource(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    ULONG MemoryIndex,
    PCM_PARTIAL_RESOURCE_DESCRIPTOR Descriptor
    )
{
    PAGED_CODE();

    if (MemoryIndex < 2) {
        Context->CsiMemStart[MemoryIndex] = Descriptor->u.Memory.Start.QuadPart;
        Context->CsiMemLength[MemoryIndex] = Descriptor->u.Memory.Length;
    }
}

_Use_decl_annotations_
VOID
LumiaCsiMapResources(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PHYSICAL_ADDRESS physical;

    PAGED_CODE();

    Context->CsiMapStatus = STATUS_NOT_SUPPORTED;
    if (Context->Role != LumiaSensorRear) {
        return;
    }
    if (Context->CsiMemStart[0] == 0 || Context->CsiMemStart[1] == 0 ||
        Context->CsiMemLength[0] < LUMIA_CSI_MIN_CSID_LENGTH ||
        Context->CsiMemLength[1] < LUMIA_CSI_MIN_CSIPHY_LENGTH) {
        Context->CsiMapStatus = STATUS_DEVICE_CONFIGURATION_ERROR;
        return;
    }
    physical.QuadPart = Context->CsiMemStart[0];
    Context->CsidBase = (volatile ULONG *)MmMapIoSpace(physical, Context->CsiMemLength[0], MmNonCached);
    physical.QuadPart = Context->CsiMemStart[1];
    Context->CsiphyBase = (volatile ULONG *)MmMapIoSpace(physical, Context->CsiMemLength[1], MmNonCached);
    if (Context->CsidBase == NULL || Context->CsiphyBase == NULL) {
        LumiaCsiUnmapResources(Context);
        Context->CsiMapStatus = STATUS_INSUFFICIENT_RESOURCES;
        return;
    }
    Context->CsiMapStatus = STATUS_SUCCESS;
    LUMIA_SENSOR_LOG(DPFLTR_INFO_LEVEL, "CSI mapped: CSID 0x%I64X/0x%X CSIPHY 0x%I64X/0x%X\n",
        Context->CsiMemStart[0], Context->CsiMemLength[0],
        Context->CsiMemStart[1], Context->CsiMemLength[1]);
}

_Use_decl_annotations_
VOID
LumiaCsiUnmapResources(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PAGED_CODE();

    if (Context->CsidBase != NULL) {
        MmUnmapIoSpace((PVOID)Context->CsidBase, Context->CsiMemLength[0]);
        Context->CsidBase = NULL;
    }
    if (Context->CsiphyBase != NULL) {
        MmUnmapIoSpace((PVOID)Context->CsiphyBase, Context->CsiMemLength[1]);
        Context->CsiphyBase = NULL;
    }
}

_Use_decl_annotations_
ULONG
LumiaCsiStart(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    ULONG SettleCount
    )
{
    volatile ULONG *csid = Context->CsidBase;
    volatile ULONG *phy = Context->CsiphyBase;
    ULONG offset;
    ULONG group;
    ULONG settle = SettleCount != 0 ? SettleCount : LUMIA_CSI_SETTLE;

    PAGED_CODE();

    Context->CsiWrites = 0;

    /* ---- CSID (FUN_0041d958 reset, then FUN_0041ddd4) ---- */
    LumiaCsiW(Context, csid, 0x0C, 0xFFFFFFFFu);
    LumiaCsiWaitUs(10);
    LumiaCsiW(Context, csid, 0x0C, 1u);
    LumiaCsiW(Context, csid, 0x04, LUMIA_CSID_CORE_CTRL0);
    LumiaCsiW(Context, csid, 0x08, LUMIA_CSID_CORE_CTRL1);
    /* VC0..VC3 CID->DT LUT: VC0 byte0 = image DT, everything else unrouted (see header comment). */
    LumiaCsiW(Context, csid, 0x10, LUMIA_CSI_IMAGE_DT);
    LumiaCsiW(Context, csid, 0x14, 0u);
    LumiaCsiW(Context, csid, 0x18, 0u);
    LumiaCsiW(Context, csid, 0x1C, 0u);
    /* CID 0..15 configuration words. */
    LumiaCsiW(Context, csid, 0x20, LUMIA_CSID_CID0_CFG);
    for (offset = 0x24; offset <= 0x5C; offset += 4) {
        LumiaCsiW(Context, csid, offset, 0u);
    }

    /* ---- CSIPHY default mode (FUN_0041dae8 reset, then FUN_0041e8b4 in its write order) ---- */
    LumiaCsiW(Context, phy, 0x140, 1u);
    LumiaCsiWaitUs(10);
    LumiaCsiW(Context, phy, 0x140, 0u);
    LumiaCsiW(Context, phy, 0x028, 0u);
    LumiaCsiW(Context, phy, 0x068, g_LumiaCsiphyLaneFlags[0]);
    LumiaCsiW(Context, phy, 0x0A8, g_LumiaCsiphyLaneFlags[1]);
    LumiaCsiW(Context, phy, 0x0E8, g_LumiaCsiphyLaneFlags[2]);
    LumiaCsiW(Context, phy, 0x128, g_LumiaCsiphyLaneFlags[3]);
    for (group = 0; group < 5; ++group) {
        ULONG base = group * 0x40u;
        LumiaCsiW(Context, phy, base + 0x00, 0u);
        LumiaCsiW(Context, phy, base + 0x04, 0x3Fu);
        LumiaCsiW(Context, phy, base + 0x08, settle);
        LumiaCsiW(Context, phy, base + 0x0C, 0xFFu);
        LumiaCsiW(Context, phy, base + 0x10, 0x22u);
    }
    LumiaCsiW(Context, phy, 0x144, LUMIA_CSIPHY_LANE_EN);
    LumiaCsiW(Context, phy, 0x1EC, 1u);
    for (group = 0; group < 5; ++group) {
        LumiaCsiW(Context, phy, group * 0x40u + 0x1C, 0x17u);
    }

    /* Read-only confirmation that the writes landed (diagnostic). */
    Context->CsiReadback[0] = LumiaCsiR(csid, 0x04);
    Context->CsiReadback[1] = LumiaCsiR(csid, 0x08);
    Context->CsiReadback[2] = LumiaCsiR(csid, 0x10);
    Context->CsiReadback[3] = LumiaCsiR(csid, 0x20);
    Context->CsiReadback[4] = LumiaCsiR(phy, 0x08);
    Context->CsiReadback[5] = LumiaCsiR(phy, 0x144);
    Context->CsiReadback[6] = LumiaCsiR(phy, 0x1EC);
    Context->CsiReadback[7] = LumiaCsiR(phy, 0x1C);
    return settle;
}

_Use_decl_annotations_
VOID
LumiaCsiSnapshot(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    ULONG *CsidStatus,
    ULONG *PhyStatus
    )
{
    ULONG index;

    PAGED_CODE();

    for (index = 0; index < LUMIA_CSI_CSID_STATUS_WORDS; ++index) {
        CsidStatus[index] = LumiaCsiR(Context->CsidBase, 0x68 + index * 4);
    }
    for (index = 0; index < LUMIA_CSI_PHY_STATUS_WORDS; ++index) {
        PhyStatus[index] = LumiaCsiR(Context->CsiphyBase, 0x18C + index * 4);
    }
}

_Use_decl_annotations_
VOID
LumiaCsiPostStart(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PAGED_CODE();

    /* FUN_0041ee08 order: CSID status clear, CSIPHY status read (diagnostic), CSIPHY +0x164 = 1. */
    LumiaCsiW(Context, Context->CsidBase, 0x60, 0xFFFFFFFFu);
    LumiaCsiSnapshot(Context, Context->CsiCsidStatusStart, Context->CsiPhyStatusStart);
    LumiaCsiW(Context, Context->CsiphyBase, 0x164, 1u);
}

_Use_decl_annotations_
VOID
LumiaCsiStop(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PAGED_CODE();

    LumiaCsiW(Context, Context->CsiphyBase, 0x140, 1u);
    LumiaCsiWaitUs(10);
    LumiaCsiW(Context, Context->CsiphyBase, 0x140, 0u);
    LumiaCsiW(Context, Context->CsiphyBase, 0x144, 0u);
}

static
VOID
LumiaCsiPutULong(
    _In_ WDFKEY Key,
    _In_ PCWSTR Name,
    _In_ ULONG Value
    )
{
    UNICODE_STRING name;
    RtlInitUnicodeString(&name, Name);
    (void)WdfRegistryAssignULong(Key, &name, Value);
}

static
VOID
LumiaCsiPutBinary(
    _In_ WDFKEY Key,
    _In_ PCWSTR Name,
    _In_reads_bytes_(Length) PVOID Data,
    _In_ ULONG Length
    )
{
    UNICODE_STRING name;
    RtlInitUnicodeString(&name, Name);
    (void)WdfRegistryAssignValue(Key, &name, REG_BINARY, Length, Data);
}

_Use_decl_annotations_
VOID
LumiaCsiFlushValues(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    WDFKEY DetectionKey
    )
{
    PAGED_CODE();

    LumiaCsiPutULong(DetectionKey, L"CsiMapStatus", (ULONG)Context->CsiMapStatus);
    LumiaCsiPutBinary(DetectionKey, L"CsiMem", Context->CsiMemStart, sizeof(Context->CsiMemStart));
    LumiaCsiPutBinary(DetectionKey, L"CsiMemLength", Context->CsiMemLength, sizeof(Context->CsiMemLength));
    LumiaCsiPutULong(DetectionKey, L"SessionPowered", Context->SessionPowered ? 1u : 0u);
    LumiaCsiPutULong(DetectionKey, L"SessionStreaming", Context->SessionStreaming ? 1u : 0u);
    LumiaCsiPutULong(DetectionKey, L"SessionPowerStage", Context->SessionPowerStage);
    LumiaCsiPutULong(DetectionKey, L"SessionPs0Status", (ULONG)Context->SessionPs0Status);
    LumiaCsiPutULong(DetectionKey, L"SessionCciOpenStatus", (ULONG)Context->SessionCciOpenStatus);
    LumiaCsiPutULong(DetectionKey, L"SessionCciInitStatus", (ULONG)Context->SessionCciInitStatus);
    LumiaCsiPutULong(DetectionKey, L"SessionGpioCount", Context->SessionGpioCount);
    LumiaCsiPutULong(DetectionKey, L"SessionGpioMask", Context->SessionGpioMask);
    LumiaCsiPutULong(DetectionKey, L"SessionGpioMaskReadStatus", Context->SessionGpioMaskReadStatus);
    LumiaCsiPutULong(DetectionKey, L"SessionModelId", Context->SessionModelId);
    LumiaCsiPutULong(DetectionKey, L"SessionPowerCount", Context->SessionPowerCount);
    LumiaCsiPutULong(DetectionKey, L"SessionPowerDownCount", Context->SessionPowerDownCount);
    LumiaCsiPutULong(DetectionKey, L"SessionGate", Context->SessionGate);
    LumiaCsiPutULong(DetectionKey, L"SessionStartCount", Context->SessionStartCount);
    LumiaCsiPutULong(DetectionKey, L"SessionStopCount", Context->SessionStopCount);
    LumiaCsiPutULong(DetectionKey, L"SessionStartStage", Context->SessionStartStage);
    LumiaCsiPutULong(DetectionKey, L"SessionStartMs", Context->SessionStartMs);
    LumiaCsiPutULong(DetectionKey, L"SessionStopMs", Context->SessionStopMs);
    LumiaCsiPutULong(DetectionKey, L"SessionBursts", Context->SessionBursts);
    LumiaCsiPutULong(DetectionKey, L"SessionFailIndex", Context->SessionFailIndex);
    LumiaCsiPutULong(DetectionKey, L"SessionFailRegister", Context->SessionFailRegister);
    LumiaCsiPutULong(DetectionKey, L"SessionFailCciStatus", Context->SessionFailCciStatus);
    LumiaCsiPutULong(DetectionKey, L"SessionModeSelectBefore", Context->SessionModeSelectBefore);
    LumiaCsiPutULong(DetectionKey, L"SessionModeSelectOn", Context->SessionModeSelectOn);
    LumiaCsiPutULong(DetectionKey, L"FlipMirror", Context->FlipMirror);
    LumiaCsiPutULong(DetectionKey, L"FlipMirrorReadStatus", Context->FlipMirrorReadStatus);
    LumiaCsiPutULong(DetectionKey, L"ImageOrientation", Context->ImageOrientation);
    LumiaCsiPutULong(DetectionKey, L"SessionOrientationReadback", Context->SessionOrientationReadback);
    LumiaCsiPutULong(DetectionKey, L"BayerFormat", LumiaSensorBayerFormat(Context));
    LumiaCsiPutBinary(DetectionKey, L"SessionFrameCount", Context->SessionFrameCount, sizeof(Context->SessionFrameCount));
    LumiaCsiPutULong(DetectionKey, L"SessionFrameCountAtStop", Context->SessionFrameCountAtStop);
    LumiaCsiPutULong(DetectionKey, L"CsiWrites", Context->CsiWrites);
    LumiaCsiPutBinary(DetectionKey, L"CsiReadback", Context->CsiReadback, sizeof(Context->CsiReadback));
    LumiaCsiPutBinary(DetectionKey, L"CsiCsidStatusStart", Context->CsiCsidStatusStart, sizeof(Context->CsiCsidStatusStart));
    LumiaCsiPutBinary(DetectionKey, L"CsiPhyStatusStart", Context->CsiPhyStatusStart, sizeof(Context->CsiPhyStatusStart));
    LumiaCsiPutBinary(DetectionKey, L"CsiCsidStatusStop", Context->CsiCsidStatusStop, sizeof(Context->CsiCsidStatusStop));
    LumiaCsiPutBinary(DetectionKey, L"CsiPhyStatusStop", Context->CsiPhyStatusStop, sizeof(Context->CsiPhyStatusStop));
    /* v0.5.4b: what the last stream start programmed (stream.c). */
    LumiaCsiPutULong(DetectionKey, L"SessionDccMode", Context->SessionDccMode);
    LumiaCsiPutULong(DetectionKey, L"SessionModeSelected", Context->SessionModeSelected);
    LumiaCsiPutULong(DetectionKey, L"SessionSettleCount", Context->SessionSettleCount);
    LumiaCsiPutULong(DetectionKey, L"SessionLineLengthWritten", Context->SessionLineLengthWritten);
    LumiaCsiPutULong(DetectionKey, L"SessionFrameLengthWritten", Context->SessionFrameLengthWritten);
    LumiaCsiPutULong(DetectionKey, L"SessionLineLengthReadback", Context->SessionLineLengthReadback);
    LumiaCsiPutULong(DetectionKey, L"SessionFrameLengthReadback", Context->SessionFrameLengthReadback);
    LumiaCsiPutULong(DetectionKey, L"SessionCoarseReadback", Context->SessionCoarseReadback);
}
