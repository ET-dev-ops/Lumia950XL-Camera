/* Independent Lumia 950 XL SMIA sensor detection driver (Stage 2). */
#pragma once

#include <wdm.h>
#include <wdf.h>
#include "lumia_modes.h"

#define LUMIA_SENSOR_POOL_TAG 'SsuL'
#define LUMIA_SENSOR_LOG_PREFIX "Lumia950XLSensor: "
#define LUMIA_SENSOR_LOG(Level, ...) \
    DbgPrintEx(DPFLTR_IHVDRIVER_ID, (Level), LUMIA_SENSOR_LOG_PREFIX __VA_ARGS__)

#define LUMIA_IOCTL_CAMERA_PLATFORM_GET_PRIVATE_INTERFACE 0x002326A7
#define LUMIA_IOCTL_CAMERA_DEVICE_GET_FUNCTION_TABLE      0x002326AB
#define LUMIA_CAMERA_COMMAND_CCI_READ                     0x0023200B
/*
 * CCI write (v0.3.0). Verified in qccamplatform8994.arm64.sys: dispatcher
 * FUN_140002260 case 0x23200F takes the request from the INPUT buffer (the read takes
 * it from the OUTPUT buffer), selects the CCI context by +0x3A exactly like the read,
 * and FUN_140003a18 converts it with the same FUN_140007b18 used for reads, then
 * FUN_1400044c0 writes +0x2A bytes from the +0x18 buffer (length must be non-zero).
 */
#define LUMIA_CAMERA_COMMAND_CCI_WRITE                    0x0023200F
#define LUMIA_CCI_WRITE_MAX_BYTES                         8

/* Stream test (stream.c). */
#define LUMIA_STREAM_SAMPLE_COUNT                         10
#define LUMIA_STREAM_SAMPLE_INTERVAL_MS                   50
#define LUMIA_STREAM_STAGE_NOT_RUN                        0
#define LUMIA_STREAM_STAGE_GATE_FAILED                    1
#define LUMIA_STREAM_STAGE_IDLE_WRITTEN                   2
#define LUMIA_STREAM_STAGE_MODE_WRITTEN                   3
#define LUMIA_STREAM_STAGE_STREAM_ON                      4
#define LUMIA_STREAM_STAGE_STOPPED                        5
#define LUMIA_STREAM_STAGE_WRITE_FAILED                   6
/* Identity gate: writes are only allowed to the exact module the tables belong to,
 * as read on hardware (log 19). */
#define LUMIA_STREAM_EXPECTED_SLAVE                       0x20
#define LUMIA_STREAM_EXPECTED_CCI_INDEX                   1
#define LUMIA_STREAM_EXPECTED_MODULE_MODEL                0xEACA
#define LUMIA_STREAM_EXPECTED_MODULE_MFR                  0x0A
#define LUMIA_STREAM_EXPECTED_MODULE_REV                  0x05
#define LUMIA_STREAM_EXPECTED_SENSOR_MODEL                0x0230
/* Qualcomm CCI status returned by the platform Invoke callback (NOT an NTSTATUS).
 * 0 = CCI_Status_OK; 1 = CCI GENERAL ERROR; bitmask errors follow. Verified in
 * qccamplatform8994.arm64.sys FUN_140007748 (status->string map). */
#define LUMIA_CAMERA_CCI_STATUS_OK                        0x00000000
#define LUMIA_CAMERA_CCI_FLAG_16_BIT_REGISTER             0x00000002
#define LUMIA_CAMERA_CCI_FLAG_8_BIT_REGISTER              0x00000004
/*
 * CCI bus speed in kHz (request +0x04). The ARM64 platform converter
 * (qccamplatform8994 FUN_140007b18) accepts 100..1000 and falls back to 400.
 * The ORIGINAL rear-sensor driver (qccamrearsensor_primarySMIApp8994.sys ARM32,
 * DAT_00460dcc = 0x190) always uses 400 kHz. Builds <= v0.2.20 sent 1000 kHz
 * (Fast-mode Plus) on every transaction; v0.2.21 matches the original: 400.
 */
#define LUMIA_CAMERA_CCI_FREQUENCY_KHZ                    400
#define LUMIA_CAMERA_CCI_RETRY_COUNT                      3

/* Platform commands, all verified in qccamplatform8994.arm64.sys FUN_140002260:
 * 0x23201B/0x23201F are ref-counted PoFx DeviceActivate/Deactivate (platform wake/idle).
 * v0.4.11 CORRECTION (reverse-engineering/reports/CSI_CLOCK_MUX_CONFIG.md): 0x232027 is
 * IOCTL_KMD_CAMERA_PLATFORM_CSI_CLK_MUX_CONFIG (named by the W10M rear sensor's own log
 * string), NOT a rail/clock power enable. The ARM64 handler takes (byte)InputBuffer[0] as the
 * owning CSID (0..3) and writes only the CAMSS-top CSI clock-mux select/enable registers
 * (0xFDA00020..0x47). 0x23202B releases that CSID's mux resources; with no other CSID owning
 * any, it writes every mux enable bit to 0. The detection sweep below still sends 0..3. */
#define LUMIA_CAMERA_COMMAND_DEVICE_ACTIVATE              0x0023201B
#define LUMIA_CAMERA_COMMAND_DEVICE_DEACTIVATE            0x0023201F
#define LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_CONFIG           0x00232027
#define LUMIA_CAMERA_COMMAND_CSI_CLK_MUX_RELEASE          0x0023202B
#define LUMIA_CAMERA_POWER_COMPONENT_COUNT                4
/* v0.4.11: the W10M rear sensor's open sends CSI_CLK_MUX_CONFIG {ULONG csid 0, ULONG mask 0}
 * (8 bytes, qccamrearsensor_primarySMIApp8994.arm.sys FUN_0041c954) and its close sends
 * CSI_CLK_MUX_RELEASE {ULONG 0} (4 bytes, FUN_0041caac). */
#define LUMIA_CSI_MUX_REAR_CSID                           0
#define LUMIA_CSI_MUX_OPEN_MASK                           0
#define LUMIA_CAMERA_POWER_SETTLE_MS                      30
/* Camera MCLK/PLL lock needs longer than a rail ramp; give the MMCC clock time to
 * stabilise after the 0x232027 sweep before the first CCI read. */
#define LUMIA_CAMERA_MCLK_SETTLE_MS                       80
#define LUMIA_CAMERA_POWER_NONE                           0xFFFFFFFF
#define LUMIA_SENSOR_MAX_CONNECTIONS                      4
/* GPIO write (verified qccamplatform8994.arm64.sys FUN_140001890): InputBuffer
 * = { ULONG gpioIndex; UCHAR value }, writes GPIO[gpioIndex]=value. gpioIndex is
 * 0-based into the platform's _CRS-ordered camera GPIO array (0..8). Reset is one
 * of these; Stage 2 sweeps them to find which releases the sensor. */
#define LUMIA_CAMERA_COMMAND_GPIO_WRITE                   0x00232017
/* One-time CCI-controller power-up/init (verified qccamplatform8994.arm64.sys
 * dispatcher FUN_140002260 case 0x23203F -> FUN_140007a58: mutex + flag-gate +
 * ~5 s ready-wait). The sensor CCI read (0x23200B) has returned CCI GENERAL ERROR
 * on every version; the real stack issues this CCI init first. No input buffer. */
#define LUMIA_CAMERA_COMMAND_CCI_INIT                     0x0023203F
/*
 * CCI HAL open/close (verified qccamplatform8994.arm64.sys). 0x232003 is the ONLY
 * writer of the CCI read contexts DAT_140023c80/c68/c78: it calls the CCI_HAL open
 * FUN_140004148 for InputBuffer {ULONG id0, ULONG id1} (id0 -> read context 0,
 * id1 -> read context 1, context c78 gets id 0); the first open also initializes the
 * CCI hardware (FUN_140006c60). Without it the CCI read 0x23200B fails its
 * "c80 && c68 non-null" guard before touching the bus -- the cause of every CCI
 * GENERAL ERROR through v0.2.21. 0x232007 releases all three (ref-counted; the last
 * close de-initializes the CCI). Ids index the platform's own CCI instance table
 * DAT_14002220c (count DAT_140022170 = 7): {master,id,1<<id,queue}:
 *   id0 = master 0 queue 0 (64), id1 = m0 q1 (16), id2 = master 1 queue 0 (64), ...
 */
#define LUMIA_CAMERA_COMMAND_CCI_OPEN                     0x00232003
#define LUMIA_CAMERA_COMMAND_CCI_CLOSE                    0x00232007
#define LUMIA_CCI_ID_MASTER0_QUEUE0                       0
#define LUMIA_CCI_ID_MASTER1_QUEUE0                       2
/* The platform's _CRS has ten camera GpioIo resources: nine SoC (GIO0) + one PMIC
 * (PM02, 0x508). Index 9 is the PMIC GPIO. */
#define LUMIA_SENSOR_GPIO_COUNT                           10
/*
 * v0.5.3: platform GPIO indices 6 (SoC GPIO 0x0C) and 7 (SoC GPIO 0x08) are the flash LED lines.
 * [V] W10M qccamflash8994.sys FUN_0040e6e8 and qccamflashtertiary8994.sys FUN_0040dae8 map flash
 * id 0 -> pin 0xC and ids 1/2 -> pin 0xB; FUN_0042fed8 / FUN_0042f2d8 turn pin 0xC into index 7 and
 * pin 0xB into index 6 for command 0x232017; state 0 -> level 1. "Enabling torch" calls (1, 0), so
 * index 6 high = torch on. The W10M rear sensor driver writes no GPIO at all. The camera session
 * therefore leaves these two low (Parameters\SessionGpioMask overrides; absent = the default).
 */
#define LUMIA_SENSOR_FLASH_GPIO_MASK                      ((1u << 6) | (1u << 7))
#define LUMIA_SENSOR_SESSION_GPIO_MASK_DEFAULT \
    (((1u << LUMIA_SENSOR_GPIO_COUNT) - 1u) & ~LUMIA_SENSOR_FLASH_GPIO_MASK)

/*
 * Documented MSM8994 MMCC (mmss) camera master-clock registers. [H] These are NOT
 * recovered from the shipped PEP/core binaries (those resolve the clock register
 * address dynamically at runtime). They are the published register map for this
 * exact SoC, taken from the mainline Linux clock driver
 * drivers/clk/qcom/mmcc-msm8994.c:
 *   mclk0_clk_src.cmd_rcgr = 0x3360  (CFG_RCGR = cmd_rcgr + 0x4 = 0x3364)
 *   camss_mclk0_clk.enable_reg/halt_reg = 0x3384 (CBCR), enable_mask = BIT(0),
 *   clk_branch2 => CLK_OFF status = BIT(31).
 * MMSS CC block base 0xFD8C0000 is the standard MSM8994 mmss base. The PEP (a
 * non-secure driver) programs these, so a non-secure READ is expected to succeed.
 * Stage 2 v0.2.17.0 only READS these registers (no writes) to verify the address
 * is a real CBCR and observe whether the sensor MCLK is running under WoA.
 */
#define LUMIA_MMCC_BASE_PA                                0x00000000FD8C0000ULL
#define LUMIA_MMCC_MCLK_PAGE_OFFSET                       0x00003000
#define LUMIA_MMCC_MAP_SIZE                               0x00001000
#define LUMIA_MMCC_MCLK0_CMD_RCGR_OFF                     0x00000360
#define LUMIA_MMCC_MCLK0_CFG_RCGR_OFF                     0x00000364
#define LUMIA_MMCC_MCLK0_CBCR_OFF                         0x00000384
/* CCI controller clocks (same MMCC page). From mmcc-msm8994.c: camss_cci_cci_clk
 * CBCR 0x3344, camss_cci_cci_ahb_clk CBCR 0x3348. If the CCI clock reads CLK_OFF
 * (bit31=1) the CCI bus is dead, which explains every CCI GENERAL ERROR. */
#define LUMIA_MMCC_CCI_CLK_CBCR_OFF                       0x00000344
#define LUMIA_MMCC_CCI_AHB_CLK_CBCR_OFF                   0x00000348

/*
 * MSM8994 TLMM (pin mux). Base 0xFD510000 is this device's own DSDT (\_SB.GIO0
 * _CRS). Layout from mainline drivers/pinctrl/qcom/pinctrl-msm8994.c:
 * GPIO_CFG(n) = base + 0x1000 + 0x10*n  (pull[1:0], FUNC_SEL[5:2], drv[8:6], OE[9])
 * GPIO_IN_OUT(n) = GPIO_CFG(n) + 4       (bit0 = pad input level, bit1 = output)
 * Camera pads: GPIO13 = cam_mclk0, GPIO17/18 = cci_i2c0, GPIO19/20 = cci_i2c1,
 * GPIO21 = cci_timer0 (all FUNC_SEL 1). The vendor PEP config in the DSDT muxes
 * 17..21 at CAMP component-0 F0 and GPIO13 at CAMS D0. v0.2.21 only READS these.
 */
#define LUMIA_TLMM_BASE_PA                                0x00000000FD510000ULL
#define LUMIA_TLMM_CFG_PAGE_OFFSET                        0x00001000
#define LUMIA_TLMM_MAP_SIZE                               0x00001000
#define LUMIA_TLMM_PIN_COUNT                              14
#define LUMIA_TLMM_SAMPLE_COUNT                           256

/* v0.2.23 read-only CCI bus survey: every 8-bit write address 0x02..0xFE on both
 * CCI masters, 1-byte read of register 0x00 with 8-BIT register addressing (so no
 * device receives a data byte -- a 16-bit-address read to an 8-bit-register device
 * would write its second address byte). Up to 16 hits recorded as
 * (master << 24) | (addr << 16) | byte. */
#define LUMIA_SENSOR_SURVEY_MAX                           16
#define LUMIA_MMCC_CBCR_ENABLE_BIT                        0x00000001
#define LUMIA_MMCC_CBCR_CLKOFF_BIT                        0x80000000

/* Recovered from ARM64 qccamplatform8994.sys GET_PVT_INTF provider. */
typedef NTSTATUS
(NTAPI *PLUMIA_PLATFORM_INVOKE)(
    _In_ PVOID Context,
    _In_ ULONG Command,
    _In_opt_ PVOID InputBuffer,
    _In_ ULONG InputBufferLength,
    _Out_opt_ PVOID OutputBuffer,
    _In_ ULONG OutputBufferLength
    );

typedef struct _LUMIA_PLATFORM_PRIVATE_INTERFACE {
    ULONG_PTR Unverified[5];
    PVOID Context;
    PLUMIA_PLATFORM_INVOKE Invoke;
} LUMIA_PLATFORM_PRIVATE_INTERFACE, *PLUMIA_PLATFORM_PRIVATE_INTERFACE;

C_ASSERT(sizeof(LUMIA_PLATFORM_PRIVATE_INTERFACE) == 56);
C_ASSERT(FIELD_OFFSET(LUMIA_PLATFORM_PRIVATE_INTERFACE, Context) == 40);
C_ASSERT(FIELD_OFFSET(LUMIA_PLATFORM_PRIVATE_INTERFACE, Invoke) == 48);

/* ARM64 CCI request layout recovered from qccamplatform8994.sys. */
typedef struct _LUMIA_CCI_REQUEST {
    ULONG Reserved00;
    ULONG FrequencyKhz;
    UCHAR SlaveAddress;
    UCHAR Reserved09[3];
    ULONG Flags;
    ULONG Reserved10[2];
    PVOID DataBuffer;
    PVOID SecondaryBuffer;
    USHORT RegisterAddress;
    USHORT DataLength;
    USHORT Result;
    UCHAR Reserved2E[12];
    USHORT CameraIndex;
    USHORT Reserved3C;
} LUMIA_CCI_REQUEST, *PLUMIA_CCI_REQUEST;

C_ASSERT(sizeof(LUMIA_CCI_REQUEST) == 64);
C_ASSERT(FIELD_OFFSET(LUMIA_CCI_REQUEST, DataBuffer) == 0x18);
C_ASSERT(FIELD_OFFSET(LUMIA_CCI_REQUEST, RegisterAddress) == 0x28);
C_ASSERT(FIELD_OFFSET(LUMIA_CCI_REQUEST, DataLength) == 0x2A);
C_ASSERT(FIELD_OFFSET(LUMIA_CCI_REQUEST, CameraIndex) == 0x3A);

/*
 * v0.4.0 AVStream sensor-contract probe (see reverse-engineering/reports/SENSOR_AVS_CONTRACT.md).
 * AVStream (qccamavs8994.arm64) opens the rear interface {5E34E1C5-...}, sends internal
 * METHOD_NEITHER IOCTL 0x2326AB (GETFNTABLE, function 0x9AA) with an 8-byte output
 * buffer and stores the returned pointer as the sensor handle. It then calls
 * (*handle)(handle, Command, In, InLen, Out, OutLen, &ReturnedLen) (FUN_1400df088).
 * The return value is a Qualcomm status: 0 OK, 0x14 unsupported, 0x0E bad size,
 * 0x1D bad pointer.
 */
typedef ULONG (*LUMIA_AVS_DISPATCH)(
    PVOID Handle,
    ULONG Command,
    PVOID In,
    ULONG InLen,
    PVOID Out,
    ULONG OutLen,
    PULONG ReturnedLen);

typedef struct _LUMIA_AVS_HANDLE {
    LUMIA_AVS_DISPATCH Dispatch;    /* [0] used by AVStream */
    LUMIA_AVS_DISPATCH Slot1;       /* [1],[2] present in the ARM32 original; logged stubs */
    LUMIA_AVS_DISPATCH Slot2;
    struct _LUMIA_SENSOR_DEVICE_CONTEXT *Context;
} LUMIA_AVS_HANDLE, *PLUMIA_AVS_HANDLE;

/* v0.4.16: sensor cmd 0x3C preview request size [V qccamavs8994 FUN_14003fa90/FUN_14003fac8]. */
#define LUMIA_AVS_PREVIEW_REQ_SIZE 0x28

/* v0.4.18 (VFE_OPERATION_CONFIG.md, VFE_CAMIF_SENSOR_GEOMETRY.md) [V]:
 *  - cmd 0x10 = {interface, CSID}; W10M ctx+0x6C = 3 (MIPI CSI gate) -> FUN_1400c6790 accepts 1..4.
 *  - cmd 0x16 (ARM64 0x44 B): CAMIF window, layout == W10M for +0x00..+0x1C.
 *  - cmd 0x17 (0x38 B): W10M {1, mode+0x84 (=1), mode+0x88 (=2), mode+0x8C (=2), 0...}. */
#define LUMIA_AVS_SENSOR_IF_SIZE      0x08
#define LUMIA_AVS_SENSOR_IF_MIPI      3u
#define LUMIA_AVS_GEOMETRY_SIZE       0x44
#define LUMIA_AVS_GEOMETRY_WINDOW     8u      /* ULONGs +0x00..+0x1C filled; rest zero */
#define LUMIA_AVS_SYNC_SIZE           0x38
#define LUMIA_AVS_OUTPUT_RATE_SIZE    0x14    /* v0.4.19 cmd 0x15 */
#define LUMIA_AVS_CMD1A_SIZE          0x18    /* v0.4.22 cmd 0x1A (SENSOR_CMD_1A_CHANNEL_GAIN.md) */
#define LUMIA_AVS_CMD12_SIZE          0x24    /* v0.5.1 cmd 0x12 (CPP_TEMPORAL_BF_AEC_SENSORINFO.md section 2) */
#define LUMIA_AVS_FUTURE_RES_IN_SIZE  0x14    /* v0.4.23 cmd 0x0E request (SENSOR_CMD_0E_ZOOM.md) */
#define LUMIA_AVS_FUTURE_RES_OUT_SIZE 0x38    /* v0.4.23 cmd 0x0E reply */

/* v0.5.0 CSI receiver + AVS session streaming (csi.c, CSI_RECEIVER_REGISTER_SPEC.md). */
#define LUMIA_CSI_MIN_CSID_LENGTH     0x0A0u  /* CSID writes/reads reach +0x9C (counters +0x68..+0x98) */
#define LUMIA_CSI_MIN_CSIPHY_LENGTH   0x1F0u  /* CSIPHY writes reach +0x1EC */
#define LUMIA_CSI_CSID_STATUS_WORDS   13u     /* CSID +0x68..+0x98 (W10M FUN_0041ee08 diagnostics) */
#define LUMIA_CSI_PHY_STATUS_WORDS    8u      /* CSIPHY +0x18C..+0x1A8 */
#define LUMIA_CSI_READBACK_WORDS      8u
#define LUMIA_SESSION_FRAME_SAMPLES   3u
/* Why an AVS cmd 0x02 did not touch hardware (0 = it did). */
#define LUMIA_SESSION_GATE_OK              0u
#define LUMIA_SESSION_GATE_NOT_REAR        1u
#define LUMIA_SESSION_GATE_NOT_POWERED     2u
#define LUMIA_SESSION_GATE_IDENTITY        3u
#define LUMIA_SESSION_GATE_NOT_CONFIGURED  4u
#define LUMIA_SESSION_GATE_CSI_UNMAPPED    5u
#define LUMIA_SESSION_GATE_ALREADY_ON      6u
#define LUMIA_SESSION_GATE_SENSOR_BUSY     7u   /* 0x0100 != 0 before our writes */
/* Session start stages. */
#define LUMIA_SESSION_STAGE_NONE           0u
#define LUMIA_SESSION_STAGE_IDLE_WRITTEN   1u
#define LUMIA_SESSION_STAGE_CSI_STARTED    2u
#define LUMIA_SESSION_STAGE_MODE_WRITTEN   3u
#define LUMIA_SESSION_STAGE_STREAMING      4u
#define LUMIA_SESSION_STAGE_FAILED         5u
#define LUMIA_SESSION_STAGE_STOPPED        6u

/* v0.4.18 SMIA++ frame-format descriptor read (frameformat.c, port of W10M FUN_004107d8).
 * Info[] mirrors W10M sensor-info bytes +0x00..+0x1B; u32 flags at +0x04/+0x0C/+0x14. */
#define LUMIA_FF_INFO_SIZE            0x1C
#define LUMIA_FF_MAX_DESCRIPTORS      30u     /* 15 columns + 15 rows (0x0041 nibbles) */

/* v0.5.4a READ-ONLY SMIA++ static information (sensor.c LumiaSensorReadStaticInfo; register set of
 * W10M cam_drv_SMIApp_read_static_information FUN_0040f1a8 -> FUN_0040f93c, SENSOR_MODE_SELECTION.md).
 * Buffers are register images: byte n holds register Base + n. */
#define LUMIA_STATIC_INFO_1120_BASE   0x1120u
#define LUMIA_STATIC_INFO_1120_SIZE   0x70u   /* 0x1120..0x118F */
#define LUMIA_STATIC_INFO_1700_BASE   0x1700u
#define LUMIA_STATIC_INFO_1700_SIZE   0x10u   /* 0x1700..0x170F */
#define LUMIA_STATIC_INFO_1A00_BASE   0x1A00u
#define LUMIA_STATIC_INFO_1A00_SIZE   0x02u   /* 0x1A00 (W10M "Min RDY") */
#define LUMIA_DATA_FORMAT_00C0_BASE   0x00C0u
#define LUMIA_DATA_FORMAT_00C0_SIZE   0x40u   /* 0x00C0..0x00FF */
#define LUMIA_STATIC_INFO_MAX_FAILS   4u      /* stop after this many failed reads */
#define LUMIA_FF_STAGE_READ_TYPE      1u
#define LUMIA_FF_STAGE_READ_DESC      2u
#define LUMIA_FF_STAGE_DONE           3u
#define LUMIA_FF_STAGE_UNSUPPORTED    4u      /* 0x0040 not 1/2: W10M returns with zero counts */

#define LUMIA_AVS_LOG_ENTRIES     128
#define LUMIA_AVS_LOG_INPUT_BYTES 40
#define LUMIA_AVS_CMD_BUCKETS     128

typedef struct _LUMIA_AVS_LOG_ENTRY {
    ULONG Sequence;
    ULONG TimeMs;                   /* v0.4.2: ms since LumiaAvsProbeInitialize */
    ULONG Command;
    ULONG InLen;
    ULONG OutLen;
    ULONG Status;
    ULONG ReturnedLen;
    UCHAR Irql;
    UCHAR HasIn;
    UCHAR HasOut;
    UCHAR HasRetLen;
    UCHAR In[LUMIA_AVS_LOG_INPUT_BYTES];
} LUMIA_AVS_LOG_ENTRY;
C_ASSERT(sizeof(LUMIA_AVS_LOG_ENTRY) == 72);

/*
 * v0.4.4 read-only ISPIF status probe (ispifprobe.c).
 * [V ACPI] base = first QCOM2432 memory resource 0xFDA0A000, length 0xC00.
 * [V qccamisp8994 FUN_14001e390] status0/1/2 at +0x21C/+0x220/+0x224 (VFE0),
 * status0 bit 27 = "Ispif Reset Irq"; IRQ mask written at +0x208 before reset.
 */
#define LUMIA_ISPIF_BASE_PA              0xFDA0A000ULL
#define LUMIA_ISPIF_MAP_SIZE             0xC00
#define LUMIA_ISPIF_IRQ_MASK0_OFF        0x208
#define LUMIA_ISPIF_STATUS0_OFF          0x21C
#define LUMIA_ISPIF_STATUS1_OFF          0x220
#define LUMIA_ISPIF_STATUS2_OFF          0x224
#define LUMIA_ISPIF_STATUS0_RESET_DONE   (1UL << 27)
/*
 * v0.4.5 timing [HW v0.4.4 + corrected trace clock]: AVS sends sensor OPEN (cmd 0x00)
 * ~45 ms before ISPIF_CMD_ID_RESET, whose wait is a hard-coded 2000 ms
 * [V qccamisp8994 FUN_14001ee40]; CLOSE comes only after the timeout. Window starts at
 * open: +50 ms, then every 100 ms, 20 samples (+50..+1950 ms).
 */
#define LUMIA_ISPIF_FIRST_DELAY_MS       50
#define LUMIA_ISPIF_PERIOD_MS            100
#define LUMIA_ISPIF_SAMPLES_PER_WINDOW   20
#define LUMIA_ISPIF_MAX_WINDOWS          3
/* +1: window 0 = one baseline sample at the first GETFNTABLE (boot). */
#define LUMIA_ISPIF_MAX_SAMPLES          (LUMIA_ISPIF_SAMPLES_PER_WINDOW * LUMIA_ISPIF_MAX_WINDOWS + 1)

/*
 * v0.4.5 read-only MMCC clock/power-domain status (reverse-engineering/reports/
 * ISPIF_CLOCK_REQUIREMENTS.md). Page 0xFD8C3000 (MMCC base + 0x3000), the same page
 * read on hardware in v0.2.17/v0.2.20. Offsets [S] Linux mmcc-msm8994.c, cross-checked:
 * mclk0 0x3384 and cci 0x3344/0x3348 from that file read live on this phone.
 * Clock ownership [V DSDT PEP0 CPXC/CPCC]. Offsets below are page-relative.
 * CBCR: bit0 CLK_ENABLE, bit31 CLK_OFF. GDSCR: bit31 PWR_ON [S].
 */
#define LUMIA_MMCC_CAM_PAGE_PA           (LUMIA_MMCC_BASE_PA + 0x3000)
#define LUMIA_MMCC_CAM_PAGE_SIZE         0x1000
/* v0.4.6: +12 CBCRs (CSI1-3 core/RDI/pix, VFE1 core, CPP) appended after the v0.4.5 17,
 * and +3 ISPIF words (+0x000, and the reset-command registers +0x008/+0x00C written by
 * DAL_ispif_reset [V ARM32 FUN_00415adc / ARM64 FUN_14001ee40]). Gate indexes unchanged. */
#define LUMIA_MMCC_PROBE_REGS            29
#define LUMIA_ISPIF_PROBE_REGS           7
#define LUMIA_ISPIF_WORD0_OFF            0x000      /* purpose unverified [H]; read only */
/* v0.4.8: the v0.4.7 full-window ISPIF snapshot was removed; it hung the bus on hardware. */

/*
 * v0.4.9 CSI1 clock test (user-approved hardware WRITE, 2026-12-01). Hypothesis [H]: the
 * ISPIF reset needs the CSI1 clock domain (the only camera clocks found OFF in v0.4.6/0.4.8).
 * The ONLY writes: set CLK_ENABLE (bit 0) in these four branch CBCRs (page-relative offsets,
 * [S] mmcc-msm8994.c, read live on this phone in v0.4.6), from the armed boot until D0Exit,
 * which writes the original values back. The CSI1 RCG (cmd 0x100 / cfg 0x104) is READ only.
 */
/*
 * v0.4.10 ISPIF write-landing test: done (writes land, XPU/VMIDMT blocking refuted on
 * hardware 2026-12-01) and RETIRED in v0.4.11. No direct MMIO write is left except the
 * no-op CSI1 restore guard.
 *
 * v0.4.11 READ-ONLY CSI clock-mux sampling (CSI_CLOCK_MUX_CONFIG.md section 4).
 * [V ACPI] CAMP (QCOM245E) memory resource 2 = 0xFDA00000, _CRS length 0x47 (the platform's
 * CAMSS_BASE mapping, DAT_14002af40). [V ARM32+ARM64 platform] select registers +0x20/+0x28/
 * +0x30/+0x38/+0x40 and enable registers +0x24/+0x2C/+0x34/+0x3C/+0x44, written by the
 * platform for 0x232027/0x23202B. The platform never reads them (shadow copies), so these
 * reads are new; they are taken only behind the same CAMSS AHB clock gate as the ISPIF.
 */
#define LUMIA_CAMSS_TOP_BASE_PA          0xFDA00000ULL
#define LUMIA_CAMSS_TOP_MAP_SIZE         0x48       /* covers +0x44..+0x47 */
#define LUMIA_CAMSS_MUX_REGS             10

#define LUMIA_CSI1_CLK_COUNT             4
#define LUMIA_CSI1_RCG_CMD_OFF           0x100      /* csi1_clk_src CMD_RCGR (read only) */
#define LUMIA_CSI1_RCG_CFG_OFF           0x104      /* csi1_clk_src CFG_RCGR (read only) */
#define LUMIA_ISPIF_RST_CMD0_OFF         0x008      /* reset write 0xF1FFF [V] */
#define LUMIA_ISPIF_RST_CMD1_OFF         0x00C      /* reset write 0xF1FF9 [V] */
/* Indexes into g_LumiaMmccProbeOffsets used by the ISPIF read safety gate. */
#define LUMIA_MMCC_IDX_ISPIF_AHB         0
#define LUMIA_MMCC_IDX_TOP_AHB           10
#define LUMIA_MMCC_IDX_CAMSS_AHB         11
/* v0.4.13: further indexes (same table) used by the MMU1 probe gate. */
#define LUMIA_MMCC_IDX_VFE_AHB           13     /* 0x6B8 camss_vfe_vfe_ahb_clk */
#define LUMIA_MMCC_IDX_VFE_AXI           14     /* 0x6BC camss_vfe_vfe_axi_clk */
#define LUMIA_MMCC_IDX_VFE_GDSC          16     /* 0x6A4 vfe_gdsc GDSCR       */
#define LUMIA_MMCC_GDSC_PWR_ON_BIT       0x80000000

/*
 * v0.4.13 diagnostic (reverse-engineering/reports/VCM_SMMU_ACTIVATION_CRASH.md section 6).
 * One-shot READ-ONLY probe of the camera SMMU MMU1 at the armed boot. [V ACPI] MMU1 =
 * QCOM2400 UID 1, 0xFDA44000/0xB000; [V qcsmmu8994 OFFI] page 0 = GR0, page 2 = the
 * implementation page whose +0x0 read raised the v0.4.12 SError. [S ARM SMMUv2] GR0+0x20 =
 * IDR0. Read only when top_ahb, camss_ahb, vfe_ahb and vfe_axi report CLK_OFF clear AND
 * vfe_gdsc reports PWR_ON (MMU1 lives in VDD_CAMSS_VFE, DSDT \_SB.VFE0 component 0).
 * Each read is preceded by a flushed registry breadcrumb, so a bus abort still leaves the
 * stage on disk. Nothing in MMU1 is ever written.
 */
#define LUMIA_MMU1_BASE_PA               0xFDA44000ULL
#define LUMIA_MMU1_MAP_SIZE              0x3000     /* pages 0..2 only */
#define LUMIA_MMU1_IDR0_OFF              0x0020     /* GR0 IDR0 */
#define LUMIA_MMU1_PAGE2_OFF             0x2000     /* implementation page +0x0 */
#define LUMIA_MMU1_GATE_REGS             5
#define LUMIA_MMU1_STAGE_NONE            0
#define LUMIA_MMU1_STAGE_BEFORE_IDR0     1          /* breadcrumb: about to read IDR0  */
#define LUMIA_MMU1_STAGE_BEFORE_PAGE2    2          /* breadcrumb: IDR0 read, about to read page 2 */
#define LUMIA_MMU1_STAGE_DONE            3          /* both reads returned */
#define LUMIA_MMU1_STAGE_GATE_CLOSED     0x10       /* a VFE-domain clock/power was off: skipped */
#define LUMIA_MMU1_STAGE_MAP_FAILED      0x11

/* v0.4.13: VFE-domain status sampled on EVERY AVS call (MMCC page only; the clock controller
 * is always readable). Order = g_LumiaVfeDomainOffsets: top_ahb, camss_ahb, vfe_ahb, vfe_axi,
 * vfe0, vfe_gdsc.
 * v0.4.14 READ-ONLY: + the face-detection (FD) domain that powers MMU6 (VCM_SMMU_ACTIVATION_CRASH.md
 * section 9): fd_gdsc GDSCR 0x3B64, fd_core 0x3B68, fd_core_uar 0x3B6C, fd_axi 0x3B70,
 * fd_ahb 0x3B74 (branch CBCRs) and fd_core_clk_src CMD_RCGR 0x3B00. [S, recalled] Linux
 * mmcc-msm8994.c; NOT yet verified on hardware - this build only reads them so their shape can
 * be checked (CBCR: bit31 CLK_OFF, bit0 EN; GDSCR: bit31 PWR_ON, bit0 SW_COLLAPSE). */
#define LUMIA_VFE_DOMAIN_REGS            12
#define LUMIA_VFE_IDX_FD_GDSC            6

/*
 * v0.4.15 FD power-up (USER-APPROVED hardware WRITE, 2026-12-01; VCM_SMMU_ACTIVATION_CRASH.md
 * sections 7-10). Root cause [HW+V]: the WOA ARM64 AVS enables MMU6 (0xFD864000, FD SMMU) on
 * MSM8994; this firmware leaves the FD domain collapsed and unclocked [HW v0.4.14: fd_gdsc
 * 0x00282001, FD CBCRs CLK_OFF], so the first MMU6 access aborts the bus (bugcheck 0x3D).
 * The ONLY writes, once per driver load at the first AVS sensor open (before ActivateVcm):
 *   fd_gdsc GDSCR (page 0xB64): clear SW_COLLAPSE (bit 0) only, then poll PWR_ON (bit 31);
 *   fd_ahb/fd_axi/fd_core/fd_core_uar CBCRs (0xB74/0xB70/0xB68/0xB6C): set CLK_ENABLE (bit 0)
 *   only, then poll CLK_OFF (bit 31) clear.
 * Offsets [S] mmcc-msm8994.c, shape verified on hardware in v0.4.14. FD stays powered until the
 * next reboot: collapsing it while the SMMU driver still has MMU6 enabled would recreate the abort.
 */
#define LUMIA_FD_GDSC_OFF                0xB64
#define LUMIA_FD_CLK_COUNT               4
#define LUMIA_GDSC_SW_COLLAPSE_BIT       0x00000001
#define LUMIA_FD_POLL_MS                 50         /* per step, 1 ms granularity */
#define LUMIA_FD_STAGE_NONE              0
#define LUMIA_FD_STAGE_BEFORE_GDSC       1          /* breadcrumb: about to un-collapse the GDSC */
#define LUMIA_FD_STAGE_BEFORE_CLOCKS     2          /* breadcrumb: GDSC on, about to enable clocks */
#define LUMIA_FD_STAGE_DONE              3          /* GDSC on and all four clocks report running */
#define LUMIA_FD_STAGE_GDSC_TIMEOUT      0x20       /* PWR_ON never set: clocks NOT touched */
#define LUMIA_FD_STAGE_CLK_TIMEOUT       0x21       /* at least one CBCR still CLK_OFF */
#define LUMIA_FD_STAGE_NOT_MAPPED        0x22
#define LUMIA_AVS_SYNC_CRUMB_MAX         256        /* per driver load */
/* Recorded instead of an ISPIF value when the gate found a CAMSS AHB clock off. */
#define LUMIA_ISPIF_SKIPPED_UNCLOCKED    0xDEADC10CUL

typedef struct _LUMIA_ISPIF_SAMPLE {
    ULONG Window;                   /* 0 = boot baseline, 1.. = open windows */
    ULONG Index;                    /* sample index within the window */
    ULONG TimeMs;                   /* same time base as AvsLog TimeMs */
    ULONG Ispif[LUMIA_ISPIF_PROBE_REGS];   /* status0, status1, status2, mask0, +0x0, rst0, rst1 */
    ULONG Mmcc[LUMIA_MMCC_PROBE_REGS];     /* order = g_LumiaMmccProbeOffsets */
    ULONG Mux[LUMIA_CAMSS_MUX_REGS];       /* v0.4.11: CAMSS top +0x20..+0x44 (g_LumiaCamssMuxOffsets) */
} LUMIA_ISPIF_SAMPLE;
C_ASSERT(sizeof(LUMIA_ISPIF_SAMPLE) == 196);

typedef enum _LUMIA_SENSOR_ROLE {
    LumiaSensorUnknown = 0,
    LumiaSensorRear,
    LumiaSensorFront,
    LumiaSensorTertiary
} LUMIA_SENSOR_ROLE;

typedef struct _LUMIA_SENSOR_IDENTITY {
    USHORT ModelId;
    UCHAR Revision;
    UCHAR Manufacturer;
    UCHAR ModuleType;               /* legacy field; no longer read (v0.2.24) */
    UCHAR SensorType;               /* legacy field; no longer read (v0.2.24) */
    /*
     * v0.2.24: SMIA++ identification block, all read with 16-bit register
     * addressing (public SMIA++ register map: 0x0004 smia_version, 0x0016
     * sensor_model_id, 0x0018 sensor_revision, 0x0019 sensor_manufacturer_id,
     * 0x001A sensor_firmware_version, 0x001C serial_number u32).
     */
    UCHAR SmiaVersion;
    USHORT SensorModelId;
    UCHAR SensorRevision;
    UCHAR SensorManufacturer;
    UCHAR SensorFirmware;
    ULONG SerialNumber;
    UCHAR PixelOrder;               /* v0.4.1: SMIA++ 0x0006 pixel_order (read-only) */
    UCHAR ScanAddress;
    USHORT ScanRegister;
    USHORT ScanValue;
    BOOLEAN Detected;
} LUMIA_SENSOR_IDENTITY, *PLUMIA_SENSOR_IDENTITY;

typedef struct _LUMIA_SENSOR_DEVICE_CONTEXT {
    WDFDEVICE Device;
    WDFIOTARGET PlatformTarget;
    LUMIA_PLATFORM_PRIVATE_INTERFACE PlatformInterface;
    LUMIA_SENSOR_ROLE Role;
    LUMIA_SENSOR_IDENTITY Identity;
    const GUID *SensorInterfaceGuid;
    ULONG MemoryResourceCount;
    ULONG InterruptResourceCount;
    ULONG ConnectionResourceCount;
    BOOLEAN InterfaceCreated;
    BOOLEAN InterfaceEnabled;
    BOOLEAN PlatformReady;
    NTSTATUS PlatformStatus;
    ULONG PlatformStage;
    ULONG PlatformQueryFlags;
    NTSTATUS LastCciStatus;
    USHORT LastCciResult;
    UCHAR LastCciAddress;
    USHORT LastCciRegister;
    ULONG CciAttempts;
    ULONG PoweredComponent;
    NTSTATUS PowerActivateStatus;
    USHORT CompModelId[LUMIA_CAMERA_POWER_COMPONENT_COUNT];
    NTSTATUS CompCciStatus[LUMIA_CAMERA_POWER_COMPONENT_COUNT];
    ULONG ConnKind[LUMIA_SENSOR_MAX_CONNECTIONS];
    ULONG ConnIdLow[LUMIA_SENSOR_MAX_CONNECTIONS];
    ULONG ConnIdHigh[LUMIA_SENSOR_MAX_CONNECTIONS];
    ULONG ResetGpioIndex;
    USHORT GpioModelId[LUMIA_SENSOR_GPIO_COUNT];
    NTSTATUS GpioCciStatus[LUMIA_SENSOR_GPIO_COUNT];
    NTSTATUS RailEnableStatus[LUMIA_CAMERA_POWER_COMPONENT_COUNT];
    NTSTATUS GpioWriteStatus;
    NTSTATUS Ps0Status;
    NTSTATUS CciOpenStatus;
    NTSTATUS CciCloseStatus;
    NTSTATUS CciInitStatus;
    NTSTATUS MclkMapStatus;
    ULONG Mclk0Cbcr;
    ULONG Mclk0CmdRcgr;
    ULONG Mclk0CfgRcgr;
    ULONG CciClkCbcr;
    ULONG CciAhbCbcr;
    BOOLEAN UseCciIndexOverride;
    USHORT CciIndexOverride;
    ULONG FoundCciIndex;
    NTSTATUS TlmmMapStatus;
    ULONG TlmmCfg[LUMIA_TLMM_PIN_COUNT];
    ULONG TlmmIo[LUMIA_TLMM_PIN_COUNT];
    ULONG Mclk13Ones;
    ULONG Sda17Ones;
    ULONG Scl18Ones;
    BOOLEAN CciSingleShot;
    ULONG SurveyCount;
    ULONG SurveyHit[LUMIA_SENSOR_SURVEY_MAX];
    ULONG ModelIdReread;
    ULONG IdReg0016;
    ULONG IdReg0004;
    /*
     * v0.3.0 stream test (FIRST SENSOR REGISTER WRITES). Sequence recovered from the
     * original rear library; tables generated from 0AEACA05.dcc. See stream.c.
     */
    ULONG StreamStage;              /* LUMIA_STREAM_STAGE_* */
    ULONG StreamGateReason;         /* 0 = gate passed */
    ULONG StreamBurstsWritten;
    ULONG StreamFailIndex;          /* 0xFFFFFFFF = none; else (table<<16)|index */
    ULONG StreamFailRegister;
    ULONG StreamFailCciStatus;
    ULONG StreamModeSelectBefore;
    ULONG StreamFrameLength;        /* 0x0340 read back after the mode block */
    ULONG StreamLineLength;         /* 0x0342 */
    ULONG StreamCoarseIntegration;  /* 0x0202 */
    ULONG StreamFrameCountBefore;   /* 0x0005 */
    ULONG StreamFrameCount[LUMIA_STREAM_SAMPLE_COUNT];
    ULONG StreamModeSelectOn;       /* 0x0100 read while streaming */
    ULONG StreamModeSelectAfterStop;
    ULONG StreamFrameCountAfterStop;
    ULONG StreamStopStatus;
    /* v0.4.0 AVStream contract probe (avsprobe.c). Rear node only, one-shot armed. */
    BOOLEAN AvsProbeArmedSeen;
    BOOLEAN AvsProbeActive;
    ULONG AvsArmReadStatus;
    LUMIA_AVS_HANDLE AvsHandle;
    WDFSPINLOCK AvsLock;
    WDFWORKITEM AvsWorkItem;
    ULONG AvsGetFnTableCount;
    ULONG AvsCallTotal;
    ULONG AvsLogCount;              /* valid entries (<= LUMIA_AVS_LOG_ENTRIES) */
    LUMIA_AVS_LOG_ENTRY AvsLog[LUMIA_AVS_LOG_ENTRIES];  /* v0.4.2: ring, slot = Sequence % N */
    ULONG AvsCmdCounts[LUMIA_AVS_CMD_BUCKETS];
    /*
     * v0.4.2 hold-power test. When the one-shot arm is consumed, the boot-time power-up
     * (PS0 + DeviceActivate + 0x232027 CSIDs 0..3 + CCI open + reset GPIOs, all verified on
     * device in v0.2.24/v0.3.0) is NOT torn down. It stays held until D0Exit. Hypothesis
     * under test: the ISP's ISPIF reset needs this camera-platform power/clock state.
     */
    BOOLEAN AvsHoldPower;
    BOOLEAN PowerHeld;
    ULONG PowerHeldReleases;
    LARGE_INTEGER AvsTimeBase;
    LARGE_INTEGER AvsPerfFrequency;
    ULONG AvsFlushCount;
    ULONG AvsLastCallMs;
    /* v0.4.3 ISP clock activation test (ispclock.c). */
    WDFIOTARGET IspTarget;
    ULONG IspClockAttempted;        /* guarded by AvsLock */
    BOOLEAN IspClockActive;
    ULONG IspClockStage;            /* 1 enum, 2 create, 3 open, 4 ioctl, 5 active */
    ULONG IspClockTrigger;          /* LUMIA_ISP_CLOCK_TRIGGER_* */
    ULONG IspClockMs;               /* same time base as AvsLog TimeMs */
    NTSTATUS IspClockStatus;
    NTSTATUS IspClockReleaseStatus;
    /* v0.4.4 read-only ISPIF status probe (ispifprobe.c). Sample fields guarded by AvsLock. */
    volatile ULONG *IspifBase;
    volatile ULONG *MmccCamPage;    /* v0.4.5, read-only */
    WDFTIMER IspifTimer;
    BOOLEAN IspifMapAttempted;
    NTSTATUS IspifMapStatus;
    BOOLEAN IspifWindowActive;
    BOOLEAN IspifResetDoneSeen;
    ULONG IspifWindows;
    ULONG IspifWindowSamples;
    ULONG IspifLastOpenMs;
    ULONG IspifStatus0Or;
    ULONG IspifSampleCount;
    LUMIA_ISPIF_SAMPLE IspifSamples[LUMIA_ISPIF_MAX_SAMPLES];
    /* v0.4.9 CSI1 clock test (ispifprobe.c). */
    BOOLEAN Csi1ClkApplied;
    ULONG Csi1ClkOrig[LUMIA_CSI1_CLK_COUNT];
    ULONG Csi1ClkAfter[LUMIA_CSI1_CLK_COUNT];
    ULONG Csi1RcgCmdBefore;
    ULONG Csi1RcgCmdAfter;
    ULONG Csi1RcgCfg;
    ULONG Csi1ClkRestored;          /* 1 once D0Exit wrote the originals back */
    /* v0.4.11: serializes LumiaAvsFlushWorkItem (v0.4.10 showed two flushes overlapping, so a
     * stale snapshot's binary values were written last). */
    WDFWAITLOCK AvsFlushLock;
    /* v0.4.11 CSI clock-mux at AVS open/close (csimux.c); MuxLock serializes those calls. */
    volatile ULONG *CamssTop;       /* read-only mapping of 0xFDA00000 (ispifprobe.c) */
    WDFWAITLOCK MuxLock;
    BOOLEAN MuxHeld;                /* open sent 0x23201B + 0x232027, close not yet sent */
    BOOLEAN MuxShutdown;            /* set in D0Exit: no new open after the release */
    ULONG MuxOpenCount;
    ULONG MuxCloseCount;
    ULONG MuxOpenNested;            /* open while already held (no second config sent) */
    ULONG MuxCloseUnmatched;        /* close without a held mux (nothing sent) */
    ULONG MuxSkipped;               /* open/close not at PASSIVE or platform not ready */
    ULONG MuxActivateStatus;        /* raw platform Invoke returns (0 == success) */
    ULONG MuxConfigStatus;
    ULONG MuxReleaseStatus;
    ULONG MuxDeactivateStatus;
    ULONG MuxOpenMs;                /* same time base as AvsLog TimeMs */
    ULONG MuxBeforeOpen[LUMIA_CAMSS_MUX_REGS];  /* first open, just before the config */
    ULONG MuxAfterOpen[LUMIA_CAMSS_MUX_REGS];   /* first open, just after the config */
    ULONG MuxAfterClose[LUMIA_CAMSS_MUX_REGS];  /* first close, just after the release */
    /* v0.4.13 diagnostic: one-shot read-only MMU1 probe (ispifprobe.c). */
    ULONG Mmu1ProbeStage;           /* LUMIA_MMU1_STAGE_* */
    ULONG Mmu1Idr0;
    ULONG Mmu1Page2Word0;
    ULONG Mmu1Gate[LUMIA_MMU1_GATE_REGS];   /* top_ahb, camss_ahb, vfe_ahb, vfe_axi, vfe_gdsc */
    /* v0.4.13: VFE-domain snapshot per AVS call, slot-aligned with AvsLog (guarded by AvsLock). */
    ULONG AvsVfe[LUMIA_AVS_LOG_ENTRIES][LUMIA_VFE_DOMAIN_REGS];
    /* v0.4.13: after the first successful 0x4D (tuning tables served), every AVS call writes a
     * flushed "AvsLastCall" record synchronously (bounded), so the state just before a freeze
     * survives. */
    BOOLEAN AvsTuningPassed;
    ULONG AvsSyncCrumbs;
    /* v0.4.14: VFE/FD-domain snapshot taken once at the boot baseline (read-only). */
    ULONG VfeDomainBoot[LUMIA_VFE_DOMAIN_REGS];
    /* v0.4.15 FD power-up (ispifprobe.c). Order of Clk arrays = g_LumiaFdClkOffsets. */
    ULONG FdPowerStage;             /* LUMIA_FD_STAGE_* */
    ULONG FdGdscBefore;
    ULONG FdGdscAfter;
    ULONG FdGdscPollMs;
    ULONG FdClkBefore[LUMIA_FD_CLK_COUNT];
    ULONG FdClkAfter[LUMIA_FD_CLK_COUNT];
    ULONG FdClkPollMs;
    ULONG FdPowerMs;                /* same time base as AvsLog TimeMs */
    /* v0.4.16 sensor cmd 0x3C (CPreviewConfigurer preview request; VIDEO_CONFIG_PREVIEW_CONFIGURER.md). */
    ULONG Avs3CGetCount;
    ULONG Avs3CSetCount;
    ULONG Avs3CRequest[LUMIA_AVS_PREVIEW_REQ_SIZE / sizeof(ULONG)];   /* last SET payload */
    /* v0.4.18 SMIA++ frame format (read-only CCI at detection; frameformat.c). */
    NTSTATUS FrameFormatStatus;
    ULONG FrameFormatStage;
    UCHAR FrameFormatModelType;     /* 0x0040 */
    UCHAR FrameFormatSubtype;       /* 0x0041: high nibble columns, low nibble rows */
    USHORT FrameFormatFailedRegister;
    ULONG FrameFormatDescriptorCount;
    ULONG FrameFormatDescriptors[LUMIA_FF_MAX_DESCRIPTORS];
    UCHAR FrameFormatInfo[LUMIA_FF_INFO_SIZE];
    USHORT FrameFormatSumColumns;   /* W10M +0x168 */
    USHORT FrameFormatSumRows;      /* W10M +0x16A */
    volatile LONG FrameFormatValid;
    /* v0.5.4a READ-ONLY SMIA++ static information (detection only; nothing uses it yet). */
    NTSTATUS StaticInfoStatus;      /* first failed read, STATUS_SUCCESS, or NOT_SUPPORTED (not rear) */
    USHORT StaticInfoFailedRegister;
    USHORT StaticInfoReadCount;     /* successful CCI reads */
    ULONG StaticInfoFailCount;
    UCHAR StaticInfo1120[LUMIA_STATIC_INFO_1120_SIZE];
    UCHAR StaticInfo1700[LUMIA_STATIC_INFO_1700_SIZE];
    UCHAR StaticInfo1A00[LUMIA_STATIC_INFO_1A00_SIZE];
    UCHAR StaticInfo1B04;           /* W10M: bit0 mechanical shutter, bit1 OIS */
    UCHAR DataFormat00C0[LUMIA_DATA_FORMAT_00C0_SIZE];
    /* v0.4.18 CAMIF replies served (last cmd 0x16 window, counts). */
    ULONG AvsWindow[LUMIA_AVS_GEOMETRY_WINDOW];
    ULONG AvsWindowServed;
    ULONG AvsWindowZeroServed;
    /* v0.4.20: W10M serves cmd 0x15/0x16 as zeros from open (FUN_00404790) until ConfigResolution.
     * ARM64 equivalent: the first successful cmd 0x3C SET of the session; reset at cmd 0x00 open.
     * Guarded by AvsLock. */
    BOOLEAN AvsSensorConfigured;
    ULONG AvsConfiguredSets;        /* 0x3C SETs that (re)armed the configured state */
    ULONG AvsGeometryGated;         /* cmd 0x16 answered with open-state zeros */
    ULONG AvsRateGated;             /* cmd 0x15 answered with open-state zeros */
    ULONG AvsRateServed;            /* cmd 0x15 answered with the configured frame interval */
    /* v0.5.4a1 (SENSOR_MODE_SELECTION.md 11.6): TRUE from cmd 0x00 open to cmd 0x01 close. Outside a
     * session (boot detection) cmd 0x16 carries the max still size at +0x2C/+0x30. Guarded by AvsLock. */
    BOOLEAN AvsSessionOpen;
    ULONG AvsGeometryDetectionServed;   /* cmd 0x16 answered outside a session with the max still size */
    ULONG AvsFutureResBeforeSet;    /* v0.5.2 cmd 0x0E answered (mode record) before the session's 0x3C SET */
    ULONG AvsFutureResAfterSet;     /* v0.5.2 cmd 0x0E answered (mode record) after the 0x3C SET */
    ULONG AvsFutureResRequest[LUMIA_AVS_FUTURE_RES_IN_SIZE / sizeof(ULONG)];   /* last request */
    /* v0.5.0 CSI receiver (CAMS MEM[0] = CSID0, MEM[1] = CSIPHY0; W10M PrepareHardware FUN_0083d220)
     * and AVS session sensor power/streaming. Serialized by SessionLock (PASSIVE). */
    LONGLONG CsiMemStart[2];
    ULONG CsiMemLength[2];
    volatile ULONG *CsidBase;
    volatile ULONG *CsiphyBase;
    NTSTATUS CsiMapStatus;
    WDFWAITLOCK SessionLock;
    BOOLEAN SessionPowered;
    BOOLEAN SessionStreaming;
    BOOLEAN SessionSavedOverride;
    USHORT SessionSavedIndex;
    ULONG SessionPowerStage;        /* 1 PS0, 2 CCI open, 3 CCI init, 4 GPIOs, 5 identity OK, 0xE identity bad */
    NTSTATUS SessionPs0Status;
    NTSTATUS SessionCciOpenStatus;
    NTSTATUS SessionCciInitStatus;
    ULONG SessionGpioCount;         /* GPIOs driven high by the last session power-up */
    ULONG SessionGpioMask;          /* v0.5.3 bit n = drive GPIO index n in a session (flash 6/7 off) */
    ULONG SessionGpioMaskReadStatus;   /* v0.5.3 NTSTATUS of the Parameters\SessionGpioMask query */
    ULONG SessionModelId;
    ULONG SessionPowerCount;
    ULONG SessionPowerDownCount;
    ULONG SessionGate;              /* LUMIA_SESSION_GATE_* of the last cmd 0x02 */
    ULONG SessionStartCount;
    ULONG SessionStopCount;
    ULONG SessionStartStage;        /* LUMIA_SESSION_STAGE_* */
    ULONG SessionStartMs;
    ULONG SessionStopMs;
    ULONG SessionBursts;            /* sensor CCI writes made by the last start */
    ULONG SessionFailIndex;
    ULONG SessionFailRegister;
    ULONG SessionFailCciStatus;
    ULONG SessionModeSelectBefore;
    ULONG SessionModeSelectOn;
    ULONG FlipMirror;               /* v0.5.3 Parameters\FlipMirror as used (absent = 1) */
    ULONG FlipMirrorReadStatus;     /* v0.5.3 NTSTATUS of the FlipMirror query */
    ULONG ImageOrientation;         /* v0.5.3 SMIA++ 0x0101 value: bit0 h-mirror, bit1 v-flip */
    ULONG SessionOrientationReadback;  /* v0.5.3 0x0101 read back after the session-start write */
    ULONG SessionFrameCount[LUMIA_SESSION_FRAME_SAMPLES];
    ULONG SessionFrameCountAtStop;
    ULONG CsiWrites;                /* MMIO writes issued by the last start/stop */
    ULONG CsiReadback[LUMIA_CSI_READBACK_WORDS];   /* CSID 04,08,10,20; CSIPHY 08,144,1EC,1C */
    ULONG CsiCsidStatusStart[LUMIA_CSI_CSID_STATUS_WORDS];
    ULONG CsiPhyStatusStart[LUMIA_CSI_PHY_STATUS_WORDS];
    ULONG CsiCsidStatusStop[LUMIA_CSI_CSID_STATUS_WORDS];
    ULONG CsiPhyStatusStop[LUMIA_CSI_PHY_STATUS_WORDS];
    /* v0.5.4b Phase 1 (modes.c): the W10M mode table, built at detection from the static
     * information and rebuilt at every cmd 0x00 open (W10M library init FUN_00408f64). Guarded by
     * AvsLock after detection. ModeTableStatus says why the fixed mode 4 stays in use (not rear,
     * static-info read failed); ModeTableLimits keeps the limits for the rebuild. */
    NTSTATUS ModeTableStatus;
    LUMIA_MODE_TABLE ModeTable;
    LUMIA_MODE_LIMITS ModeTableLimits;
    /* v0.5.4b Phase 1 steps 4-9 (avsprobe.c, AvsLock): W10M ConfigResolution per cmd 0x3C SET.
     * With no selection the stream and every answer stay exactly v0.5.4a1 (fixed DCC 4). */
    BOOLEAN ModeSelected;           /* ModeConfig is the configured selected mode */
    BOOLEAN ModePending;            /* 0x3C SET with W or H 0: W/H/interval from the next 0x0E (NOT W10M) */
    ULONG ModePendingOpMode;
    ULONG ModeCaptureType;          /* last 0x3C SET +0x08 */
    LUMIA_MODE_REQUEST ModeRequest; /* last FindSensorMode request */
    LUMIA_MODE_RESULT ModeResult;   /* its result */
    LUMIA_MODE_CONFIG ModeConfig;   /* the selected mode (valid while ModeSelected) */
    ULONG ModeConfigStatus;         /* LUMIA_CONFIG_* of the last LumiaModesConfigure */
    ULONG ModeSelectCount;          /* successful selections */
    ULONG ModeSwitchCount;          /* selections that changed the DCC mode */
    ULONG ModeFindFailCount;        /* FindSensorMode found nothing (status 0 answered, NOT W10M) */
    ULONG ModeConfigFailCount;
    ULONG ModeUnmappedCount;        /* capture type without an op-mode mapping */
    ULONG ModeNoTableCount;         /* SET with no mode table */
    ULONG ModePendingCount;         /* 0x0 SETs */
    ULONG ModePendingResolved;      /* pending SETs resolved by a 0x0E */
    ULONG ModePendingWhileStreaming;   /* 0x0E with a size while streaming: left pending */
    ULONG ModeStreamStopForSet;     /* streams stopped by a selecting SET (W10M FUN_0040323c) */
    /* v0.5.4b (stream.c, SessionLock): what the last stream start programmed. */
    ULONG SessionDccMode;           /* DCC mode block streamed */
    ULONG SessionModeSelected;      /* 1 = from the selection, 0 = v0.5.4a1 fixed mode */
    ULONG SessionSettleCount;       /* CSIPHY settle written */
    ULONG SessionLineLengthWritten;    /* 0x0342 (0 = not written) */
    ULONG SessionFrameLengthWritten;   /* 0x0340 (0 = not written) */
    ULONG SessionLineLengthReadback;
    ULONG SessionFrameLengthReadback;
    ULONG SessionCoarseReadback;       /* 0x0202 */
} LUMIA_SENSOR_DEVICE_CONTEXT, *PLUMIA_SENSOR_DEVICE_CONTEXT;

/* qccamisp8994 internal IOCTLs (FUN_1400070c0, verified): no input/output buffers. */
#define LUMIA_ISP_IOCTL_ACTIVATE_CLOCKS    0x00232007
#define LUMIA_ISP_IOCTL_DEACTIVATE_CLOCKS  0x0023200B
#define LUMIA_ISP_CLOCK_TRIGGER_GETFNTABLE 1
#define LUMIA_ISP_CLOCK_TRIGGER_OPEN       2

/* Pins read by the TLMM probe, in telemetry order (see platform.c). */
extern const ULONG g_LumiaTlmmPins[LUMIA_TLMM_PIN_COUNT];

WDF_DECLARE_CONTEXT_TYPE_WITH_NAME(
    LUMIA_SENSOR_DEVICE_CONTEXT,
    LumiaSensorGetContext)

DRIVER_INITIALIZE DriverEntry;
EVT_WDF_DRIVER_DEVICE_ADD LumiaSensorEvtDeviceAdd;
EVT_WDF_DEVICE_PREPARE_HARDWARE LumiaSensorEvtPrepareHardware;
EVT_WDF_DEVICE_RELEASE_HARDWARE LumiaSensorEvtReleaseHardware;
EVT_WDF_DEVICE_D0_ENTRY LumiaSensorEvtD0Entry;
EVT_WDF_DEVICE_D0_EXIT LumiaSensorEvtD0Exit;
EVT_WDF_IO_QUEUE_IO_INTERNAL_DEVICE_CONTROL LumiaSensorEvtInternalIoControl;

LUMIA_SENSOR_ROLE
LumiaSensorGetRole(
    _In_ WDFDEVICE Device
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaSensorAcquirePlatform(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
void
LumiaSensorReleasePlatform(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaSensorCciRead(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ UCHAR SlaveAddress,
    _In_ USHORT RegisterAddress,
    _In_ ULONG RegisterFlags,
    _In_ USHORT DataLength,
    _Out_writes_bytes_(DataLength) UCHAR *Data
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaSensorProbe(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaSensorPlatformCommand(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG Command,
    _In_ ULONG Argument,
    _In_ BOOLEAN HasArgument
    );

/* Opens the platform CCI HAL: 0x232003 with {Id0, Id1} (see command comment). */
_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaSensorCciOpen(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG Id0,
    _In_ ULONG Id1
    );

/* Returns the raw CCI status (0 == OK) in *CciStatus. Only stream.c may call this. */
_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaSensorCciWrite(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ UCHAR SlaveAddress,
    _In_ USHORT RegisterAddress,
    _In_ USHORT DataLength,
    _In_reads_bytes_(DataLength) const UCHAR *Data,
    _Out_ ULONG *CciStatus
    );

/* v0.4.2: undo the ProbeWithPower power-up if it is still held (sensor.c). */
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaSensorReleasePower(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* v0.4.3: one-shot ISP clock activation (ispclock.c). No-op unless PASSIVE_LEVEL. */
VOID
LumiaIspClockActivate(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG Trigger
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaIspClockRelease(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* v0.4.4: read-only ISPIF status probe (ispifprobe.c). Map is a no-op unless PASSIVE. */
VOID
LumiaIspifProbeMap(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

_IRQL_requires_max_(DISPATCH_LEVEL)
VOID
LumiaIspifProbeOnOpen(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaIspifProbeRelease(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* v0.4.11: read-only snapshot of the ten CAMSS-top CSI clock-mux registers, behind the CAMSS
 * AHB clock gate (0xFFFFFFFF = not mapped, LUMIA_ISPIF_SKIPPED_UNCLOCKED = gate closed). */
_IRQL_requires_max_(DISPATCH_LEVEL)
VOID
LumiaCamssMuxSnapshot(
    _In_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _Out_writes_(LUMIA_CAMSS_MUX_REGS) ULONG *Values
    );

/* v0.4.13: VFE-domain MMCC snapshot (6 values). Caller holds AvsLock (the mapping is torn down
 * under that lock). Safe at <= DISPATCH_LEVEL. */
_IRQL_requires_max_(DISPATCH_LEVEL)
VOID
LumiaVfeDomainSnapshot(
    _In_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _Out_writes_(LUMIA_VFE_DOMAIN_REGS) ULONG *Values
    );

/* v0.4.15: one-shot FD domain power-up (GDSC + 4 CBCRs) at the first AVS sensor open. No-op
 * unless PASSIVE, rear node, armed probe, MMCC page mapped. */
VOID
LumiaFdDomainPowerUp(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* v0.4.18: read the SMIA++ frame-format descriptors (0x0040, 0x0041, descriptors) READ-ONLY and
 * parse them exactly like W10M FUN_004107d8. Rear node, PASSIVE, sensor already detected. */
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaFrameFormatRead(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ UCHAR SlaveAddress
    );

/* v0.4.18: W10M cmd 0x16 +0x00..+0x1C for the streamed mode from the parsed frame format.
 * v0.5.4b: for the given mode (output W/H, frame length, op line length).
 * Returns FALSE (Window zeroed) when no valid frame format was read. Any IRQL. */
BOOLEAN
LumiaFrameFormatWindow(
    _In_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG OutWidth,
    _In_ ULONG OutHeight,
    _In_ ULONG FrameLength,
    _In_ ULONG LineLength,
    _Out_writes_(LUMIA_AVS_GEOMETRY_WINDOW) ULONG *Window
    );

/* v0.4.13: write one DWORD into Device Parameters\Detection and FLUSH the key to disk
 * (crash-proof breadcrumb). PASSIVE only; rear node. */
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaAvsBreadcrumb(
    _In_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ PCWSTR Name,
    _In_ ULONG Value
    );

/* v0.4.11 CSI clock-mux at AVS sensor open/close, mirroring the W10M rear sensor (csimux.c). */
_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaCsiMuxInitialize(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* No-op unless PASSIVE_LEVEL, rear node, armed probe. */
VOID
LumiaCsiMuxOnOpen(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

VOID
LumiaCsiMuxOnClose(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* D0Exit: release a still-held mux and block further opens. Safe on every node. */
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaCsiMuxRelease(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* 0x232027 with the 8-byte W10M input {Csid, Mask} (platform.c). Returns the raw status. */
_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaSensorCsiClkMuxConfig(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG Csid,
    _In_ ULONG Mask
    );

/* v0.4.0 AVStream contract probe (avsprobe.c). */
_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaAvsProbeInitialize(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* Reads and CLEARS (with flush) Services\Lumia950XLSensor\Parameters\AvsProbeArmed. */
_IRQL_requires_max_(PASSIVE_LEVEL)
BOOLEAN
LumiaAvsProbeConsumeArm(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* Handles GETFNTABLE (function 0x9AA). Returns FALSE if the request is not ours. */
BOOLEAN
LumiaAvsProbeHandleIoctl(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ WDFREQUEST Request,
    _In_ size_t OutputBufferLength,
    _In_ ULONG IoControlCode
    );

/* v0.3.0 stream test; requires power on, CCI open and a passed identity gate. */
_IRQL_requires_max_(PASSIVE_LEVEL)
void
LumiaSensorStreamTest(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaSensorGpioWrite(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG Index,
    _In_ UCHAR Value
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaSensorForcePs0(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* READ-ONLY: maps the documented MSM8994 MMCC mclk0 register page and reads the
 * CBCR + RCG registers. Performs no writes. */
_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaSensorReadMclkRegisters(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* READ-ONLY: maps the TLMM GPIO_CFG page and reads the camera pad mux/levels,
 * plus samples GPIO13 (MCLK0) and GPIO17/18 (CCI0 SDA/SCL) inputs. No writes. */
_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaSensorReadTlmm(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
void
LumiaSensorRecordIdentity(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ NTSTATUS ProbeStatus
    );

/* ---- v0.5.0 CSI receiver + AVS session streaming ---------------------------------------- */

/* PrepareHardware: record and map the first two MEM resources (rear: CSID0, CSIPHY0). */
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaCsiRecordResource(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG MemoryIndex,
    _In_ PCM_PARTIAL_RESOURCE_DESCRIPTOR Descriptor
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaCsiMapResources(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaCsiUnmapResources(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
NTSTATUS
LumiaCsiInitialize(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* W10M FUN_0041ddd4 (CSID) + FUN_0041e8b4 (CSIPHY default mode), exact order.
 * v0.5.4b: SettleCount from the selected mode's DDR clock (ConfigResolution); 0 = the fixed
 * DCC 4 value (21). Returns the settle written. */
_IRQL_requires_max_(PASSIVE_LEVEL)
ULONG
LumiaCsiStart(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ ULONG SettleCount
    );

/* W10M FUN_0041ee08 after the sensor stream-on: CSID +0x60 clear, CSIPHY +0x164 = 1. */
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaCsiPostStart(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* W10M FUN_0041ed44 default mode: CSIPHY reset, lanes off. */
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaCsiStop(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* Read-only status snapshot (CSID +0x68..+0x98, CSIPHY +0x18C..+0x1A8). */
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaCsiSnapshot(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _Out_writes_(LUMIA_CSI_CSID_STATUS_WORDS) ULONG *CsidStatus,
    _Out_writes_(LUMIA_CSI_PHY_STATUS_WORDS) ULONG *PhyStatus
    );

/* Writes the CSI/session telemetry into the open Detection key (called by the AVS flush). */
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaCsiFlushValues(
    _In_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ WDFKEY DetectionKey
    );

/* AVS cmd 0x00 / 0x01: hold / release the verified detection power state (sensor.c). */
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaSensorSessionPowerUp(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaSensorSessionPowerDown(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* AVS cmd 0x02 / 0x03 (stream.c). Start returns the AVS status (0 ok, 1 failed).
 * v0.5.4b: Mode = a copy of the selected mode's configuration, or NULL for the v0.5.4a1 fixed mode. */
_IRQL_requires_max_(PASSIVE_LEVEL)
ULONG
LumiaSensorSessionStreamStart(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ BOOLEAN Configured,
    _In_opt_ const LUMIA_MODE_CONFIG *Mode
    );

_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaSensorSessionStreamStop(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/*
 * v0.5.3 image orientation (stream.c; reverse-engineering/reports/CAMERA_ORIENTATION.md).
 * Reads Parameters\FlipMirror once (absent = 1, the value W10M's camcalibration.inf installs for
 * the rear camera) and sets Context->ImageOrientation, the value written to SMIA++ 0x0101.
 */
_IRQL_requires_max_(PASSIVE_LEVEL)
VOID
LumiaSensorReadOrientationConfig(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );

/* AVS cmd 0x14 Bayer format (1..4) for the readout orientation: W10M FUN_00406b20 table. */
ULONG
LumiaSensorBayerFormat(
    _In_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    );
