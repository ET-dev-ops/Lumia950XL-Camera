/*
 * v0.5.4b: W10M sensor-mode table and FindSensorMode (modes.c).
 *
 * Ported from the shipped W10M rear sensor driver qccamrearsensor_primarySMIApp8994.arm.sys
 * (reverse-engineering/reports/SENSOR_MODE_SELECTION.md sections 3-7.1):
 *   FUN_00411f7c  mode descriptor from the DCC mode register list
 *   FUN_004128cc  frame timing (max frame rate x100)
 *   FUN_00406b20  wrapper: skip rules, derated pixel rate, op-mode bits
 *   FUN_00406a58  insertion sort (window aspect, then window pixels, descending)
 *   FUN_004068bc  zoom ratios (+0x8E0/+0x8E4/+0x8E8)
 *   FUN_004049a4  FindSensorMode
 *   FUN_00404de4  zoom rebase on the current mode (ConfigResolution step 8)
 * and the mode configuration after a successful FindSensorMode (LumiaModesConfigure):
 *   FUN_0040ae9c  usage mode and pixel-rate limit for the op mode
 *   FUN_00407544  SMIApp_SetSensorModeOffLine, real call: the cam_drv_config frame-rate request
 *   FUN_0040c5b0  cam_drv_SMIApp_config, frame-rate part: line length and wanted frame rate
 *   FUN_004128cc  calculate_frame_rate_parameters: frame length, actual frame rate, line time
 *   FUN_00407bc8  config feedback: frame interval, DDR clock
 *   FUN_00403a10  ConfigResolution: CSI settle count, channel data rate
 *
 * W10M computes the derate, the zoom ratios and the upscale factor in float32 (ARM32 VFP).
 * modes.c reproduces them bit for bit with integer IEEE-754 single arithmetic (round to
 * nearest even; conversion to integer toward zero), so the driver itself uses no FPU state.
 * Float values are stored as their IEEE-754 bit patterns.
 *
 * The header only needs the basic NT types; the kernel build includes it after <wdm.h>,
 * the PC parity test (tests/pc/modes_parity.c) after <windows.h>.
 */
#pragma once

#define LUMIA_MODES_MAX_BLOCKS        17u      /* DCC mode blocks 1-17 (block 18 RAW14 is skipped) */
#define LUMIA_MODE_NONE               0xFFFFu  /* DAT_0043f034 initial value: no current mode */

/* Op-mode bits (mode +0x94) and FindSensorMode masks [V] */
#define LUMIA_OP_PREVIEW              0x00000001u
#define LUMIA_OP_STILL                0x00000002u
#define LUMIA_OP_VIDEO_ANY            0x00000004u
#define LUMIA_OP_HS_STILL             0x00000008u
#define LUMIA_OP_VIDEO                0x20000000u
#define LUMIA_OP_HS_VIDEO             0x40000000u
#define LUMIA_OP_HQ_VIDEO             0x80000000u

/* Request op modes (ConfigResolution request +0x08) */
#define LUMIA_OPMODE_PREVIEW          1u
#define LUMIA_OPMODE_STILL            2u
#define LUMIA_OPMODE_VIDEO            4u

/* Why a block was not published */
#define LUMIA_MODE_SKIP_NONE          0u
#define LUMIA_MODE_SKIP_FORMAT        1u   /* unsupported data format [V] */
#define LUMIA_MODE_SKIP_RAW10_ONLY    2u   /* interim RAW10-only set, NOT W10M */
#define LUMIA_MODE_SKIP_LANE_MODE     3u   /* lane mode mismatch [V] */
#define LUMIA_MODE_SKIP_EXTCLK        4u   /* extclk mismatch [V] */
#define LUMIA_MODE_SKIP_LANE_RATE     5u   /* lane rate above the limit [V] */
#define LUMIA_MODE_SKIP_NO_OPS        6u   /* no op-mode bit [V] */
#define LUMIA_MODE_SKIP_BAD_BLOCK     7u   /* zero divider/size: W10M would trap, NOT W10M */

/* FindSensorMode status (W10M return values) */
#define LUMIA_FIND_OK                 0u
#define LUMIA_FIND_NOT_FOUND          1u

#define LUMIA_F32_ZERO                0x00000000u
#define LUMIA_F32_ONE                 0x3F800000u

/*
 * Inputs of the mode builder. Defaults (LumiaModesDefaultLimits) are the W10M constants and the
 * sensor values read at detection on the phone (v0.5.4a [HW]); LumiaModesLimitsFromStaticInfo
 * replaces the sensor values with the ones read at this boot.
 */
typedef struct _LUMIA_MODE_LIMITS {
    ULONG ExtClkX100;          /* DAT_0083b380 default extclk x100 (960) [V] */
    ULONG ExpectedExtClkX100;  /* DAT_00460d80 (0x3C0) [V] */
    ULONG LaneMode;            /* DAT_004524f4 (3) [V] */
    ULONG MaxLaneMbps;         /* DAT_00460d84 (0x514 = 1300) [V] */
    ULONG HqLimitKhz;          /* DAT_00449ca4 (0x140) x 1000 [V] */
    BOOLEAN DpcmSupported;     /* camera details formats bit 2 (sensor 0x00C0.. lists 0x0A08) */
    BOOLEAN Derate;            /* SoC class not 0x10/0x17 (MSM8994) [V] */
    BOOLEAN LaneClockTree;     /* sensor 0x1138 = 1 [HW] */
    BOOLEAN Raw10Only;         /* interim v0.5.4b set: drop non-RAW10 blocks, NOT W10M */
    ULONG VtLanes;             /* sensor 0x1139 [HW] */
    ULONG OpLanes;             /* lane mode + 1 [V] */
    ULONG MinFll;              /* sensor 0x1140 [HW] */
    ULONG MinFblank;           /* sensor 0x114A [HW] */
    ULONG BinMinFll;           /* sensor 0x1700 [HW] */
    ULONG BinMinFblank;        /* = 0x114A (FUN_0040f93c copies it into the binned set) [V] */
    /* Used by LumiaModesConfigure only (FUN_0040c5b0 picks the set by the binning byte) */
    ULONG MaxFll;              /* sensor 0x1142 [HW] (sensor info +0xCE) */
    ULONG MaxLineLength;       /* sensor 0x1146 [HW] (sensor info +0xD2) */
    ULONG BinMaxFll;           /* sensor 0x1702 [HW] */
    ULONG BinMaxLineLength;    /* sensor 0x1706 [HW] */
    ULONG ExtraColumns;        /* sensor info +0x168: frame-format extra columns (descriptor +0x9A) */
    ULONG ExtraRows;           /* sensor info +0x16A: frame-format extra rows (descriptor +0x9C) */
} LUMIA_MODE_LIMITS;

typedef struct _LUMIA_MODE {
    /* Descriptor (FUN_00411f7c / FUN_004128cc) */
    UCHAR DccMode;             /* 1-based DCC mode number */
    UCHAR CdccIndex;           /* W10M CDCC index */
    UCHAR Format;              /* 0 RAW10, 1 RAW8, 2 RAW10->8 DPCM, 0xFF unsupported */
    UCHAR FormatCode;          /* mode +0x878: 2 RAW10, 1 RAW8, 7 DPCM, 4 */
    UCHAR Bpp;
    UCHAR LaneMode;            /* 0x0114, or the default when absent */
    UCHAR Binning;             /* 0x0901 when 0x0900 = 1, else 0x11 */
    UCHAR Subsample;           /* ((0x0387+1)/2) | ((0x0383+1)/2) << 4 */
    USHORT FormatReg;          /* 0x0112 */
    USHORT WoiWidth;           /* 0x0348 - 0x0344 + 1 (mode +0x8D4) */
    USHORT WoiHeight;          /* 0x034A - 0x0346 + 1 (mode +0x8D6) */
    USHORT OutWidth;           /* 0x034C (mode +0x880) */
    USHORT OutHeight;          /* 0x034E (mode +0x884) */
    USHORT LineLength;         /* 0x0342 */
    USHORT ScaleM;             /* 0x0404 */
    USHORT LinkMbps;           /* 0x0820, for the CSI settings (not part of the W10M descriptor) */
    ULONG ExtClkX100;          /* (0x0136 x 100) >> 8, or the default when 0 */
    ULONG VtKhz;               /* descriptor +0x6C */
    ULONG OpKhz;               /* descriptor +0x70 (mode +0x7C = OpKhz x 1000) */
    ULONG ActiveLines;
    ULONG Fll;                 /* max(active + min frame blank, min frame length) */
    ULONG Fps100;              /* descriptor +0x94 */
    ULONG Usage;               /* descriptor +0x60 usage restrictions */
    /* Wrapper (FUN_00406b20, FUN_004068bc) */
    ULONG Skip;                /* LUMIA_MODE_SKIP_* */
    ULONG LaneMbps;
    ULONG OpLineLength;
    ULONG PixDeratedKhz;
    ULONG Ops;                 /* mode +0x94 */
    ULONG MinIntervalUs;       /* mode +0x8A8 = 100,000,000 / Fps100 */
    ULONG Aspect;              /* window W x 100 / H (sort key, ctx+0x2B3C0) */
    ULONG OutAspect;           /* output W x 100 / H (mode +0x8DC) */
    ULONG Wrapper;             /* wrapper index, or LUMIA_MODE_NONE */
    ULONG ZoomX;               /* mode +0x8E0, float32 bits */
    ULONG ZoomY;               /* mode +0x8E4, float32 bits */
    ULONG Zoom;                /* mode +0x8E8, float32 bits */
    ULONG LineTimeNs;          /* mode +0x8CC: descriptor +0x74 at build, then the last config feedback */
} LUMIA_MODE;

typedef struct _LUMIA_MODE_TABLE {
    ULONG BlockCount;
    LUMIA_MODE Block[LUMIA_MODES_MAX_BLOCKS];   /* one per DCC block, in CDCC order */
    ULONG Count;                                /* published modes (ctx+0x2B77C) */
    UCHAR Wrapper[LUMIA_MODES_MAX_BLOCKS];      /* wrapper index -> Block index */
    UCHAR Order[LUMIA_MODES_MAX_BLOCKS];        /* search order (ctx+0x2B3B8): wrapper indices */
    BOOLEAN HqVideoSupported;                   /* ctx+0x2E738 */
    ULONG Current;                              /* DAT_0043f034: wrapper index or LUMIA_MODE_NONE */
    LUMIA_MODE_LIMITS Limits;                   /* the limits the table was built with */
} LUMIA_MODE_TABLE;

/* Usage modes (FUN_0040ae9c, CAM_DRV_USAGE_MODE_*) [V] */
#define LUMIA_USAGE_VF                0u
#define LUMIA_USAGE_STILL             2u
#define LUMIA_USAGE_VIDEO             5u
#define LUMIA_USAGE_HQ_VIDEO          7u
#define LUMIA_USAGE_HS_VIDEO          8u
#define LUMIA_USAGE_HS_STILL          9u

/* LumiaModesConfigure status */
#define LUMIA_CONFIG_OK               0u
#define LUMIA_CONFIG_BAD_MODE         1u   /* no such wrapper index */
#define LUMIA_CONFIG_BAD_OP           2u   /* FUN_0040ae9c: invalid op mode (W10M fails the call) */
#define LUMIA_CONFIG_TRAP             3u   /* W10M would divide by zero (udf trap), NOT W10M guard */

/* LUMIA_MODE_CONFIG.Flags: which FUN_004128cc branches ran */
#define LUMIA_CONFIG_F_PIXEL_RATE     0x01u   /* pixel-rate limit below op clock: line length check */
#define LUMIA_CONFIG_F_LL_STRETCHED   0x02u   /* ... and the line length was raised */
#define LUMIA_CONFIG_F_FASTEST        0x04u   /* required < minimum: fastest frame rate */
#define LUMIA_CONFIG_F_MAX_FLL        0x08u   /* required > max frame length: line length = max */
#define LUMIA_CONFIG_F_FLL_CLAMPED    0x10u   /* ... and the frame length clamped to the max */
#define LUMIA_CONFIG_F_HFR            0x20u   /* HS video: fixed frame rate request (+0x0A) */
#define LUMIA_CONFIG_F_CLIENT_BLANK   0x40u   /* min frame blank from the client limit, not the sensor */

/*
 * One mode configuration, as W10M's ConfigResolution -> SetSensorModeOffLine real call ->
 * cam_drv_SMIApp_config -> FUN_004128cc -> FUN_00407bc8 computes it [V]. The registers are written
 * at the next stream start from these values (cam_drv_SMIApp_update_configs FUN_00411064).
 */
typedef struct _LUMIA_MODE_CONFIG {
    ULONG Status;              /* LUMIA_CONFIG_* */
    ULONG Wrapper;
    ULONG DccMode;
    ULONG OpMode;              /* mode +0xA0 (request +0x08) */
    ULONG IntervalUs;          /* mode +0x8D8 (request +0x1C); ConfigResolution copies it to +0x8D0 */
    ULONG Usage;               /* LUMIA_USAGE_* */
    ULONG PixelRateLimitMhz;   /* "Pixel rate limit = %d MHz" */
    ULONG RequestFps100;       /* frame_rate +0x0C */
    ULONG FixedFps100;         /* frame_rate +0x0A (HS video only) */
    ULONG MinFrameBlankUs;     /* frame_rate +0x00 = 32.5 line times */
    ULONG UserLineLength;      /* frame_rate +0x08 = output width + 32 */
    ULONG WantedFps100;        /* descriptor +0x92 before FUN_004128cc */
    ULONG LineLength;          /* descriptor +0x7E -> 0x0342 */
    ULONG FrameLength;         /* descriptor +0x8A -> 0x0340 */
    ULONG MinFrameLength;      /* "Minimum frame length with this output mode" */
    ULONG RequiredFrameLength; /* "Required frame length to get wanted FPS" */
    ULONG MaxLineLengthPck;    /* descriptor +0x80 */
    ULONG Fps100;              /* descriptor +0x92 after: actual frame rate x100 */
    ULONG OpLineLength;        /* descriptor +0x82 */
    ULONG LineTimeNs;          /* descriptor +0x74 -> mode +0x8CC */
    ULONG FrameIntervalUs;     /* feedback +0x8D0 = 100,000,000 / Fps100 */
    ULONG VtHz;                /* mode +0x874 */
    ULONG OpHz;                /* mode +0x7C */
    ULONG DdrClkHz;            /* mode +0x98 */
    ULONG SettleCount;         /* ConfigResolution MIPISettleCount */
    ULONG ChannelRatePps;      /* nPIDataRatePPS before the derate: (DDR / bpp) x lanes x 2 */
    ULONG Flags;               /* LUMIA_CONFIG_F_* */
} LUMIA_MODE_CONFIG;

/* ConfigResolution's FindSensorMode arguments (FUN_00403a10 -> FUN_004049a4) [V] */
typedef struct _LUMIA_MODE_REQUEST {
    ULONG OpMode;              /* request +0x08 */
    ULONG Width;               /* request +0x00 */
    ULONG Height;              /* request +0x04 */
    ULONG MinWidth;            /* request +0x28 */
    ULONG MinHeight;           /* request +0x2C */
    ULONG IntervalUs;          /* request +0x1C */
    ULONG ZoomBits;            /* s0, float32 bits: cmd 0x3D passes 0.0f, cmd 0x5B the request zoom */
    ULONG Flags;               /* ctx+0x2E500 (bit 0x10 skips the HQ checks) */
    LONG Ctx74;                /* ctx+0x74 (HQ needs >= 720 or 0) */
    BOOLEAN KeepStreaming;     /* ctx+0x2B778 bSensorModeKeepStreaming */
} LUMIA_MODE_REQUEST;

typedef struct _LUMIA_MODE_RESULT {
    ULONG Status;              /* LUMIA_FIND_* */
    ULONG Wrapper;             /* selected wrapper index, or LUMIA_MODE_NONE */
    ULONG Mask;                /* op-mode mask searched */
    ULONG IntervalUs;          /* interval used (HS still caps it at 15 fps) */
    BOOLEAN PixelRateCriterion;
    BOOLEAN Upscaled;
    ULONG UpscaleX1000;        /* as logged: u32(factor x 1000.0f) */
} LUMIA_MODE_RESULT;

struct _LUMIA_DCC_BLOCK;

VOID
LumiaModesDefaultLimits(
    _Out_ LUMIA_MODE_LIMITS *Limits);

/* Fills the sensor fields from the static information read at detection
 * (Info1120 = registers 0x1120.., Info1700 = 0x1700..). Returns FALSE and leaves the
 * limits unchanged when a needed value is zero or the buffers are too short. */
BOOLEAN
LumiaModesLimitsFromStaticInfo(
    _Inout_ LUMIA_MODE_LIMITS *Limits,
    _In_reads_bytes_(Size1120) const UCHAR *Info1120,
    ULONG Size1120,
    _In_reads_bytes_(Size1700) const UCHAR *Info1700,
    ULONG Size1700);

/* FUN_00411f7c + FUN_00406b20 + FUN_00406a58 + FUN_004068bc over the DCC blocks.
 * Returns the number of published modes. */
ULONG
LumiaModesBuild(
    _Out_ LUMIA_MODE_TABLE *Table,
    _In_reads_(BlockCount) const struct _LUMIA_DCC_BLOCK *Blocks,
    ULONG BlockCount,
    _In_ const LUMIA_MODE_LIMITS *Limits);

/* LumiaModesBuild over the generated g_LumiaDccBlocks (DCC mode blocks 1-17). */
ULONG
LumiaModesBuildFromDcc(
    _Out_ LUMIA_MODE_TABLE *Table,
    _In_ const LUMIA_MODE_LIMITS *Limits);

/* FUN_004049a4 */
VOID
LumiaModesFind(
    _In_ const LUMIA_MODE_TABLE *Table,
    _In_ const LUMIA_MODE_REQUEST *Request,
    _Out_ LUMIA_MODE_RESULT *Result);

/* ConfigResolution after a successful FindSensorMode: the result becomes the current mode
 * (DAT_0043f034); while the sensor is not streaming, FUN_00404de4 rebases the zoom ratios. */
VOID
LumiaModesSetCurrent(
    _Inout_ LUMIA_MODE_TABLE *Table,
    ULONG Wrapper,
    BOOLEAN Streaming);

/* The descriptor of a wrapper index, or NULL. */
const LUMIA_MODE *
LumiaModesGet(
    _In_ const LUMIA_MODE_TABLE *Table,
    ULONG Wrapper);

/* ConfigResolution after FindSensorMode: configure the frame rate of a wrapper mode for an op mode
 * and the requested max frame interval. Updates the mode's line time (+0x8CC) like W10M's feedback.
 * Returns Config->Status == LUMIA_CONFIG_OK on success. */
ULONG
LumiaModesConfigure(
    _Inout_ LUMIA_MODE_TABLE *Table,
    ULONG Wrapper,
    ULONG OpMode,
    ULONG IntervalUs,
    BOOLEAN KeepStreaming,
    _Out_ LUMIA_MODE_CONFIG *Config);

/* The generated DCC mode block of a 1-based DCC mode number, or NULL. */
const struct _LUMIA_DCC_BLOCK *
LumiaModesDccBlock(
    ULONG DccMode);

/* (float)A / (float)B in float32 bits (W10M handle+0x388/+0x38C crop/output ratios). */
ULONG
LumiaModesRatioBits(
    ULONG A,
    ULONG B);

#ifdef LUMIA_MODES_USER_TEST
ULONG
LumiaModesTestF32(ULONG Op, ULONG A, ULONG B);
#endif
