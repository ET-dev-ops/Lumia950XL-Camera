/*
 * v0.5.4b: W10M sensor-mode table and FindSensorMode, ported from the shipped W10M rear sensor
 * driver qccamrearsensor_primarySMIApp8994.arm.sys (see include/lumia_modes.h for the function
 * map and reverse-engineering/reports/SENSOR_MODE_SELECTION.md sections 3-7.1 for the evidence).
 *
 * Integer arithmetic is unsigned 32-bit as in the binary. The float32 steps (derate, zoom ratios,
 * upscale factor) use the integer IEEE-754 single routines below, so the results match the ARM32
 * VFP code bit for bit without touching FPU state. The reference model is
 * reverse-engineering/dcc/dcc_mode_descriptors.py; tests/pc/modes_parity.c compares the two.
 *
 * LumiaModesConfigure ports the frame-rate configuration W10M runs after FindSensorMode
 * (ConfigResolution -> SetSensorModeOffLine -> cam_drv_SMIApp_config -> FUN_004128cc -> feedback).
 *
 * Deviations from W10M are labelled NOT W10M: the interim RAW10-only filter, the guards that
 * replace W10M's divide-by-zero traps (never reached with the shipped DCC), the exposure clause of
 * the wanted frame rate (no AEC yet) and the channel rate without the MSM8994 derate.
 *
 * Pure computation: no I/O, no allocation, no register access. Callable at any IRQL.
 */
#ifdef LUMIA_MODES_USER_TEST
#include <windows.h>
#else
#include <wdm.h>
#endif
#include "lumia_modes.h"
#include "lumia_dcc_tables.h"

/* ------------------------------------------------------------------------------------------ */
/* IEEE-754 single precision, integer only (round to nearest even, like the VFP default mode) */
/* ------------------------------------------------------------------------------------------ */

#define F32_SIGN        0x80000000u
#define F32_INF         0x7F800000u
#define F32_DEFAULT_NAN 0x7FC00000u
#define F32_1000        0x447A0000u   /* 1000.0f (FindSensorMode log factor) */
#define F32_1E9         0x4E6E6B28u   /* 1e9f (FindSensorMode initial upscale factor) */

static BOOLEAN
F32IsNan(ULONG a)
{
    return (a & 0x7FFFFFFFu) > F32_INF;
}

static BOOLEAN
F32IsInf(ULONG a)
{
    return (a & 0x7FFFFFFFu) == F32_INF;
}

static BOOLEAN
F32IsZero(ULONG a)
{
    return (a & 0x7FFFFFFFu) == 0;
}

/* Significand with the hidden bit (bit 23) and biased exponent; denormals are normalized. */
static VOID
F32Unpack(ULONG a, ULONG *mant, LONG *exp)
{
    ULONG e = (a >> 23) & 0xFFu;
    ULONG m = a & 0x7FFFFFu;

    if (e == 0) {
        e = 1;
        while ((m & 0x800000u) == 0) {
            m <<= 1;
            --e;   /* may go to zero or below; only the difference matters */
        }
        *exp = (LONG)e;
    } else {
        m |= 0x800000u;
        *exp = (LONG)e;
    }
    *mant = m;
}

/* Value has its leading one at bit (23 + Shift), Shift >= 1. Rounds to 24 bits. */
static ULONG
F32Round(ULONGLONG value, ULONG shift, BOOLEAN sticky, LONG *exp)
{
    ULONGLONG mant = value >> shift;
    ULONGLONG rem = value & ((1ull << shift) - 1);
    ULONGLONG half = 1ull << (shift - 1);

    if (rem > half || (rem == half && (sticky || (mant & 1)))) {
        ++mant;
        if (mant == (1ull << 24)) {
            mant >>= 1;
            ++*exp;
        }
    }
    return (ULONG)mant;
}

static ULONG
F32Make(ULONG sign, LONG exp, ULONG mant)
{
    if (exp >= 0xFF) {
        return sign | F32_INF;
    }
    if (exp <= 0) {
        return sign;   /* underflow; no W10M input comes near it */
    }
    return sign | ((ULONG)exp << 23) | (mant & 0x7FFFFFu);
}

/* vcvt.f32.u32 */
static ULONG
F32FromU32(ULONG v)
{
    ULONG top = 31;
    LONG exp;

    if (v == 0) {
        return 0;
    }
    while ((v & (1u << top)) == 0) {
        --top;
    }
    exp = 127 + (LONG)top;
    if (top <= 23) {
        return F32Make(0, exp, v << (23 - top));
    }
    return F32Make(0, exp, F32Round(v, top - 23, FALSE, &exp));
}

/* vcvt.f32.s32 */
static ULONG
F32FromS32(LONG v)
{
    if (v < 0) {
        return F32_SIGN | F32FromU32(0u - (ULONG)v);
    }
    return F32FromU32((ULONG)v);
}

/* vcvt.u32.f32: toward zero, saturating; NaN -> 0 */
static ULONG
F32ToU32(ULONG a)
{
    ULONG mant;
    LONG exp;

    if (F32IsNan(a) || (a & F32_SIGN) || F32IsZero(a)) {
        return 0;
    }
    if (F32IsInf(a)) {
        return 0xFFFFFFFFu;
    }
    F32Unpack(a, &mant, &exp);
    exp -= 127;
    if (exp < 0) {
        return 0;
    }
    if (exp >= 32) {
        return 0xFFFFFFFFu;
    }
    return exp >= 23 ? mant << (exp - 23) : mant >> (23 - exp);
}

/* vdiv.f32 */
static ULONG
F32Div(ULONG a, ULONG b)
{
    ULONG sign = (a ^ b) & F32_SIGN;
    ULONG ma, mb;
    LONG ea, eb, exp;
    ULONGLONG n, q;
    ULONG shift;

    if (F32IsNan(a) || F32IsNan(b) || (F32IsInf(a) && F32IsInf(b)) || (F32IsZero(a) && F32IsZero(b))) {
        return F32_DEFAULT_NAN;
    }
    if (F32IsInf(a) || F32IsZero(b)) {
        return sign | F32_INF;
    }
    if (F32IsInf(b) || F32IsZero(a)) {
        return sign;
    }
    F32Unpack(a, &ma, &ea);
    F32Unpack(b, &mb, &eb);
    n = (ULONGLONG)ma << 40;       /* ma < 2^24 */
    q = n / mb;                    /* ma/mb in (0.5, 2) -> q in (2^39, 2^41) */
    exp = ea - eb + 127;
    if (q >= (1ull << 40)) {
        shift = 17;
    } else {
        shift = 16;
        --exp;
    }
    return F32Make(sign, exp, F32Round(q, shift, (n % mb) != 0, &exp));
}

/* vmul.f32 */
static ULONG
F32Mul(ULONG a, ULONG b)
{
    ULONG sign = (a ^ b) & F32_SIGN;
    ULONG ma, mb;
    LONG ea, eb, exp;
    ULONGLONG p;
    ULONG shift;

    if (F32IsNan(a) || F32IsNan(b) || (F32IsInf(a) && F32IsZero(b)) || (F32IsZero(a) && F32IsInf(b))) {
        return F32_DEFAULT_NAN;
    }
    if (F32IsInf(a) || F32IsInf(b)) {
        return sign | F32_INF;
    }
    if (F32IsZero(a) || F32IsZero(b)) {
        return sign;
    }
    F32Unpack(a, &ma, &ea);
    F32Unpack(b, &mb, &eb);
    p = (ULONGLONG)ma * mb;        /* in [2^46, 2^48) */
    exp = ea + eb - 127;
    if (p >= (1ull << 47)) {
        shift = 24;
        ++exp;
    } else {
        shift = 23;
    }
    return F32Make(sign, exp, F32Round(p, shift, FALSE, &exp));
}

/* Ordered comparisons (a NaN operand makes every one FALSE), +0 == -0. */
static LONG
F32Key(ULONG a)
{
    return (a & F32_SIGN) ? -(LONG)(a & 0x7FFFFFFFu) : (LONG)(a & 0x7FFFFFFFu);
}

static BOOLEAN
F32Lt(ULONG a, ULONG b)
{
    return !F32IsNan(a) && !F32IsNan(b) && F32Key(a) < F32Key(b);
}

static BOOLEAN
F32Gt(ULONG a, ULONG b)
{
    return !F32IsNan(a) && !F32IsNan(b) && F32Key(a) > F32Key(b);
}

static BOOLEAN
F32Ge(ULONG a, ULONG b)
{
    return !F32IsNan(a) && !F32IsNan(b) && F32Key(a) >= F32Key(b);
}

static BOOLEAN
F32Eq(ULONG a, ULONG b)
{
    return !F32IsNan(a) && !F32IsNan(b) && F32Key(a) == F32Key(b);
}

static ULONG
AbsDiff(ULONG a, ULONG b)
{
    LONG d = (LONG)(a - b);   /* W10M: eor/sub sign trick on the u32 difference */

    return d < 0 ? 0u - (ULONG)d : (ULONG)d;
}

/* ------------------------------------------------------------------------------------------ */
/* Limits                                                                                     */
/* ------------------------------------------------------------------------------------------ */

VOID
LumiaModesDefaultLimits(
    _Out_ LUMIA_MODE_LIMITS *Limits)
{
    RtlZeroMemory(Limits, sizeof(*Limits));
    Limits->ExtClkX100 = 960;
    Limits->ExpectedExtClkX100 = 960;
    Limits->LaneMode = 3;
    Limits->MaxLaneMbps = 1300;
    Limits->HqLimitKhz = 320 * 1000;
    Limits->DpcmSupported = TRUE;
    Limits->Derate = TRUE;
    Limits->LaneClockTree = TRUE;
    Limits->Raw10Only = FALSE;
    Limits->VtLanes = 4;
    Limits->OpLanes = 4;
    Limits->MinFll = 234;
    Limits->MinFblank = 86;
    Limits->BinMinFll = 234;
    Limits->BinMinFblank = 86;
    Limits->MaxFll = 65535;
    Limits->MaxLineLength = 32752;
    Limits->BinMaxFll = 65535;
    Limits->BinMaxLineLength = 32752;
    Limits->ExtraColumns = 0;
    Limits->ExtraRows = 0;
}

BOOLEAN
LumiaModesLimitsFromStaticInfo(
    _Inout_ LUMIA_MODE_LIMITS *Limits,
    _In_reads_bytes_(Size1120) const UCHAR *Info1120,
    ULONG Size1120,
    _In_reads_bytes_(Size1700) const UCHAR *Info1700,
    ULONG Size1700)
{
    /* SMIA++ registers are big-endian; the buffers hold register 0x1120.. / 0x1700.. in order. */
    if (Info1120 == NULL || Info1700 == NULL || Size1120 < 0x2Cu || Size1700 < 8u) {
        return FALSE;
    }
    Limits->LaneClockTree = Info1120[0x1138 - 0x1120] == 1;          /* 0x1138 */
    Limits->VtLanes = Info1120[0x1139 - 0x1120];                    /* 0x1139 */
    Limits->MinFll = ((ULONG)Info1120[0x20] << 8) | Info1120[0x21]; /* 0x1140 */
    Limits->MaxFll = ((ULONG)Info1120[0x22] << 8) | Info1120[0x23]; /* 0x1142 */
    Limits->MaxLineLength = ((ULONG)Info1120[0x26] << 8) | Info1120[0x27]; /* 0x1146 */
    Limits->MinFblank = ((ULONG)Info1120[0x2A] << 8) | Info1120[0x2B]; /* 0x114A */
    Limits->BinMinFll = ((ULONG)Info1700[0] << 8) | Info1700[1];    /* 0x1700 */
    Limits->BinMaxFll = ((ULONG)Info1700[2] << 8) | Info1700[3];    /* 0x1702 */
    Limits->BinMaxLineLength = ((ULONG)Info1700[6] << 8) | Info1700[7]; /* 0x1706 */
    Limits->BinMinFblank = Limits->MinFblank;                       /* W10M copy (FUN_0040f93c) */
    Limits->OpLanes = Limits->LaneMode + 1;
    return TRUE;
}

/* ------------------------------------------------------------------------------------------ */
/* Descriptor (FUN_00411f7c, FUN_004128cc)                                                    */
/* ------------------------------------------------------------------------------------------ */

/* Register slots the W10M mode builder captures from the mode register list (DAT_0083a438),
 * plus the link rate 0x0820..0x0823 (CSI only, not part of the W10M descriptor). */
#define CAP_COUNT 46u

static LONG
CaptureSlot(ULONG reg)
{
    if (reg >= 0x0300 && reg <= 0x030F) {
        return (LONG)(reg - 0x0300);            /* 0..15: PLL dividers/multipliers */
    }
    if (reg >= 0x0344 && reg <= 0x034F) {
        return 24 + (LONG)(reg - 0x0344);       /* 24..35: window and output size */
    }
    if (reg >= 0x0820 && reg <= 0x0823) {
        return 42 + (LONG)(reg - 0x0820);       /* 42..45: link bit rate (CSI) */
    }
    switch (reg) {
    case 0x0342: return 16;
    case 0x0343: return 17;
    case 0x0404: return 18;
    case 0x0405: return 19;
    case 0x0900: return 20;
    case 0x0901: return 21;
    case 0x0383: return 22;
    case 0x0387: return 23;
    case 0x0112: return 36;
    case 0x0113: return 37;
    case 0x0136: return 38;
    case 0x0137: return 39;
    case 0x0114: return 40;
    case 0x3123: return 41;
    default: return -1;
    }
}

typedef struct _CAPTURE {
    UCHAR Value[CAP_COUNT];
    ULONGLONG Present;
} CAPTURE;

static BOOLEAN
CapHas(const CAPTURE *c, ULONG reg)
{
    LONG slot = CaptureSlot(reg);

    return slot >= 0 && (c->Present & (1ull << slot)) != 0;
}

static ULONG
CapGet(const CAPTURE *c, ULONG reg, ULONG def)
{
    return CapHas(c, reg) ? c->Value[CaptureSlot(reg)] : def;
}

/* u16 from two captured bytes, 0 for an absent byte (or the W10M initial value) */
static ULONG
CapU16(const CAPTURE *c, ULONG hi)
{
    return (CapGet(c, hi, 0) << 8) | CapGet(c, hi + 1, hi + 1 == 0x0405 ? 0x10u : 0u);
}

static VOID
CaptureBlock(const LUMIA_DCC_BLOCK *block, CAPTURE *c)
{
    ULONG i, j;

    RtlZeroMemory(c, sizeof(*c));
    for (i = 0; i < block->WriteCount; ++i) {
        const LUMIA_DCC_WRITE *w = &block->Writes[i];

        for (j = 0; j < w->Length && j < 8; ++j) {
            LONG slot = CaptureSlot((ULONG)w->Register + j);

            if (slot >= 0) {
                c->Value[slot] = w->Data[j];    /* last write wins */
                c->Present |= 1ull << slot;
            }
        }
    }
}

static VOID
BuildDescriptor(const LUMIA_DCC_BLOCK *block, const LUMIA_MODE_LIMITS *lim, LUMIA_MODE *m)
{
    CAPTURE c;
    ULONG x0, y0, x1, y1, ext, pre, mult, vtPix, vtSys, opPix, opSys, opPre, opMult;
    ULONG vtDiv, opDiv, ysub, minFll, minFblank;

    RtlZeroMemory(m, sizeof(*m));
    m->DccMode = block->DccMode;
    m->CdccIndex = block->CdccIndex;
    m->Wrapper = LUMIA_MODE_NONE;
    CaptureBlock(block, &c);

    x0 = CapU16(&c, 0x0344);
    y0 = CapU16(&c, 0x0346);
    x1 = CapU16(&c, 0x0348);
    y1 = CapU16(&c, 0x034A);
    m->WoiWidth = (USHORT)(x1 - x0 + 1);
    m->WoiHeight = (USHORT)(y1 - y0 + 1);
    m->OutWidth = (USHORT)CapU16(&c, 0x034C);
    m->OutHeight = (USHORT)CapU16(&c, 0x034E);
    m->FormatReg = (USHORT)CapU16(&c, 0x0112);
    switch (m->FormatReg) {
    case 0x0A0A: m->Format = 0; m->FormatCode = 2; m->Bpp = 10; break;
    case 0x0808: m->Format = 1; m->FormatCode = 1; m->Bpp = 8; break;
    case 0x0A08: m->Format = 2; m->FormatCode = 7; m->Bpp = 8; break;
    default:     m->Format = 0xFF; break;
    }
    ext = CapU16(&c, 0x0136);
    m->ExtClkX100 = ext ? (ext * 100) >> 8 : lim->ExtClkX100;
    m->LaneMode = (UCHAR)CapGet(&c, 0x0114, lim->LaneMode);
    m->LinkMbps = (USHORT)CapU16(&c, 0x0820);

    pre = CapU16(&c, 0x0304);
    mult = CapU16(&c, 0x0306);
    vtPix = CapU16(&c, 0x0300);
    vtSys = CapU16(&c, 0x0302);
    opPix = CapU16(&c, 0x0308);
    opSys = CapU16(&c, 0x030A);
    opPre = CapU16(&c, 0x030C);
    opMult = CapU16(&c, 0x030E);
    if (opMult == 0) {
        opMult = mult;
    }
    if (opPre == 0) {
        opPre = pre;
    }
    vtDiv = pre * vtSys * vtPix;
    opDiv = opSys * opPix * opPre;
    m->LineLength = (USHORT)CapU16(&c, 0x0342);
    m->ScaleM = (USHORT)CapU16(&c, 0x0404);
    m->Binning = (UCHAR)(CapGet(&c, 0x0900, 0) == 1 ? CapGet(&c, 0x0901, 0x11) : 0x11);
    m->Subsample = (UCHAR)(((CapGet(&c, 0x0387, 1) + 1) / 2) | (((CapGet(&c, 0x0383, 1) + 1) / 2) << 4));
    ysub = (m->Subsample & 0xFu) * (m->Binning & 0xFu);
    if (vtDiv == 0 || opDiv == 0 || ysub == 0 || m->LineLength == 0 || m->OutHeight == 0 ||
        m->WoiHeight == 0) {
        m->Skip = LUMIA_MODE_SKIP_BAD_BLOCK;   /* NOT W10M: it would divide by zero */
        return;
    }
    /* vt/op = pll_mult x extclk(x100) x 10 / dividers, x lanes for a lane-based clock tree [V] */
    m->VtKhz = (mult * lim->ExtClkX100 * 10) / vtDiv;
    m->OpKhz = (opMult * lim->ExtClkX100 * 10) / opDiv;
    if (lim->LaneClockTree) {
        m->VtKhz *= lim->VtLanes;
        m->OpKhz *= lim->OpLanes;
    }
    /* Frame timing (FUN_004128cc): binned modes use the binned limits [V] */
    if (m->Binning != 0x11) {
        minFll = lim->BinMinFll;
        minFblank = lim->BinMinFblank;
    } else {
        minFll = lim->MinFll;
        minFblank = lim->MinFblank;
    }
    m->ActiveLines = m->WoiHeight / ysub;
    m->Fll = m->ActiveLines + minFblank;
    if (m->Fll < minFll) {
        m->Fll = minFll;
    }
    if (m->Fll == 0) {
        m->Skip = LUMIA_MODE_SKIP_BAD_BLOCK;
        return;
    }
    m->Fps100 = ((m->VtKhz * 1000) / m->Fll * 100) / m->LineLength;
    /* usage restrictions (descriptor +0x60) [V] */
    m->Usage = m->Fps100 < 1200 ? 0x200u : 0u;
    if (m->Subsample != 0x11 || m->Binning != 0x11) {
        m->Usage |= 0x9Cu;
    }
}

/* ------------------------------------------------------------------------------------------ */
/* Wrapper (FUN_00406b20)                                                                     */
/* ------------------------------------------------------------------------------------------ */

static VOID
InitializeSensorMode(const LUMIA_MODE_LIMITS *lim, LUMIA_MODE *m)
{
    ULONG pix, nu, ops = 0;

    if (m->Skip != LUMIA_MODE_SKIP_NONE) {
        return;
    }
    if (m->Format == 0xFF) {
        m->Skip = LUMIA_MODE_SKIP_FORMAT;
        return;
    }
    if (lim->Raw10Only && m->Format != 0) {
        m->Skip = LUMIA_MODE_SKIP_RAW10_ONLY;   /* NOT W10M: interim v0.5.4b set */
        return;
    }
    m->LaneMbps = (m->Bpp * m->OpKhz) / ((ULONG)m->LaneMode + 1) / 1000;
    if (m->LaneMode != lim->LaneMode) {
        m->Skip = LUMIA_MODE_SKIP_LANE_MODE;
        return;
    }
    if (m->ExtClkX100 != lim->ExpectedExtClkX100) {
        m->Skip = LUMIA_MODE_SKIP_EXTCLK;
        return;
    }
    if (m->LaneMbps > lim->MaxLaneMbps) {
        m->Skip = LUMIA_MODE_SKIP_LANE_RATE;
        return;
    }
    pix = m->OpKhz;
    if (lim->Derate) {
        /* op line length = ll x (op/100) / (vt/100) (FUN_004128cc); derate in float32 [V]:
         * u32((float)(W + 32) / (float)op_ll * (float)op_kHz)  (asm 0x406e26..0x406e44) */
        if (m->VtKhz / 100 == 0) {
            m->Skip = LUMIA_MODE_SKIP_BAD_BLOCK;
            return;
        }
        m->OpLineLength = ((ULONG)m->LineLength * (m->OpKhz / 100)) / (m->VtKhz / 100);
        pix = F32ToU32(F32Mul(F32Div(F32FromS32((LONG)m->OutWidth + 0x20), F32FromS32((LONG)m->OpLineLength)),
                              F32FromU32(m->OpKhz)));
    }
    m->PixDeratedKhz = pix;
    nu = ~m->Usage;
    if (m->FormatCode == 2) {
        if ((nu & (4 | 8 | 0x10)) && pix < 0x7C061) {
            ops |= LUMIA_OP_STILL;
        }
        if ((nu & 0x200) && pix < 0x71869) {
            ops |= LUMIA_OP_HS_STILL;
        }
    }
    if (m->FormatCode == 7 || !lim->DpcmSupported) {
        if ((nu & 0x200) && pix < 0x71869) {
            ops |= LUMIA_OP_HS_STILL;
        }
        if ((nu & 1) && pix < 0x71869) {
            ops |= LUMIA_OP_PREVIEW;
        }
        if (((nu & 0x20) || (nu & 0x40)) && pix < 0x71869) {
            ops |= LUMIA_OP_VIDEO | LUMIA_OP_VIDEO_ANY;
        }
        if ((nu & 0x100) && pix < 0x71869) {
            ops |= LUMIA_OP_HS_VIDEO | LUMIA_OP_VIDEO_ANY;
        }
        if ((nu & 0x80) && pix <= lim->HqLimitKhz) {
            ops |= LUMIA_OP_HQ_VIDEO | LUMIA_OP_VIDEO_ANY;
        }
    }
    m->Ops = ops;
    /* +0x8A8 = 100,000,000 / fps x100 (W10M traps on 0; the model uses 0) */
    m->MinIntervalUs = m->Fps100 ? 100000000u / m->Fps100 : 0;
    /* +0x8CC = descriptor +0x74, the op line time in ns from the build-time FUN_004128cc run (mode line
     * length, no pixel-rate limit: DAT_0083b39c is 0 at first power-up [H]):
     * op_ll = ll x (op/100) / (vt/100); t = op_ll x 10000 / (op/100). 0 where W10M would trap. */
    if (m->VtKhz / 100 != 0 && m->OpKhz / 100 != 0) {
        ULONG opll = (((ULONG)m->LineLength * (m->OpKhz / 100)) / (m->VtKhz / 100)) & 0xFFFFu;

        m->LineTimeNs = (opll * 10000u) / (m->OpKhz / 100);
    }
    m->Aspect = ((ULONG)m->WoiWidth * 100) / m->WoiHeight;
    m->OutAspect = ((ULONG)m->OutWidth * 100) / m->OutHeight;
    if (ops == 0) {
        m->Skip = LUMIA_MODE_SKIP_NO_OPS;
    }
}

/* ------------------------------------------------------------------------------------------ */
/* Zoom ratios (FUN_004068bc, FUN_00404de4)                                                   */
/* ------------------------------------------------------------------------------------------ */

static LUMIA_MODE *
ModeAt(LUMIA_MODE_TABLE *t, ULONG sortedIndex)
{
    return &t->Block[t->Wrapper[t->Order[sortedIndex]]];
}

static VOID
SetZoom(LUMIA_MODE *m, ULONG refW, ULONG refH)
{
    /* +0x8E0 = (float)W / (float)ref, +0x8E4 likewise, +0x8E8 = 1.0f / +0x8E0 */
    m->ZoomX = F32Div(F32FromS32(m->WoiWidth), F32FromU32(refW));
    m->ZoomY = F32Div(F32FromS32(m->WoiHeight), F32FromU32(refH));
    m->Zoom = F32Div(LUMIA_F32_ONE, m->ZoomX);
}

static VOID
ZoomInitial(LUMIA_MODE_TABLE *t)
{
    ULONG i, j, groupAspect = 0, gw = 1, gh = 1;

    for (i = 0; i < t->Count; ++i) {
        LUMIA_MODE *m = ModeAt(t, i);

        if (AbsDiff(groupAspect, m->Aspect) > 6) {
            gw = m->WoiWidth;
            gh = m->WoiHeight;
            groupAspect = m->Aspect;
            for (j = i + 1; j < t->Count; ++j) {
                LUMIA_MODE *e = ModeAt(t, j);

                if (AbsDiff(m->Aspect, e->Aspect) > 6) {
                    break;
                }
                if (gw < e->WoiWidth) {
                    gw = e->WoiWidth;
                }
                if (gh < e->WoiHeight) {
                    gh = e->WoiHeight;
                }
            }
        }
        SetZoom(m, gw, gh);
    }
}

static VOID
ZoomRebase(LUMIA_MODE_TABLE *t)
{
    LUMIA_MODE *cur;
    ULONG i, aspect;

    if (t->Current > 0x4F || t->Current >= t->Count) {
        return;   /* W10M: no current mode yet (0xFFFF) */
    }
    cur = &t->Block[t->Wrapper[t->Current]];
    aspect = ((ULONG)cur->WoiWidth * 100) / cur->WoiHeight;
    for (i = 0; i < t->Count; ++i) {
        LUMIA_MODE *e = ModeAt(t, i);

        if (AbsDiff(aspect, e->Aspect) < 8) {
            SetZoom(e, cur->WoiWidth, cur->WoiHeight);
        }
    }
    cur->ZoomX = LUMIA_F32_ONE;
    cur->ZoomY = LUMIA_F32_ONE;
    cur->Zoom = LUMIA_F32_ONE;
}

/* ------------------------------------------------------------------------------------------ */
/* Table                                                                                      */
/* ------------------------------------------------------------------------------------------ */

ULONG
LumiaModesBuild(
    _Out_ LUMIA_MODE_TABLE *Table,
    _In_reads_(BlockCount) const struct _LUMIA_DCC_BLOCK *Blocks,
    ULONG BlockCount,
    _In_ const LUMIA_MODE_LIMITS *Limits)
{
    ULONG b;

    RtlZeroMemory(Table, sizeof(*Table));
    Table->Current = LUMIA_MODE_NONE;
    Table->Limits = *Limits;
    if (BlockCount > LUMIA_MODES_MAX_BLOCKS) {
        BlockCount = LUMIA_MODES_MAX_BLOCKS;
    }
    Table->BlockCount = BlockCount;
    for (b = 0; b < BlockCount; ++b) {
        LUMIA_MODE *m = &Table->Block[b];
        ULONG k;
        ULONGLONG px;

        BuildDescriptor(&Blocks[b], Limits, m);
        InitializeSensorMode(Limits, m);
        if (m->Skip != LUMIA_MODE_SKIP_NONE) {
            continue;
        }
        /* Published: next wrapper index, then the insertion sort (FUN_00406a58) [V]. A new entry
         * stops behind an entry of the same aspect (|diff| < 7) with >= window pixels, or behind
         * an entry with a larger aspect. */
        m->Wrapper = Table->Count;
        Table->Wrapper[Table->Count] = (UCHAR)b;
        px = (ULONGLONG)m->WoiWidth * m->WoiHeight;
        k = Table->Count;
        while (k > 0) {
            const LUMIA_MODE *p = &Table->Block[Table->Wrapper[Table->Order[k - 1]]];

            if (AbsDiff(m->Aspect, p->Aspect) < 7) {
                if (px <= (ULONGLONG)p->WoiWidth * p->WoiHeight) {
                    break;
                }
            } else if (m->Aspect < p->Aspect) {
                break;
            }
            Table->Order[k] = Table->Order[k - 1];
            --k;
        }
        Table->Order[k] = (UCHAR)m->Wrapper;
        ++Table->Count;
        /* bHqVideoSupported: an HQ mode reaching 30 fps (FUN_00406b20) [V] */
        if ((m->Ops & LUMIA_OP_HQ_VIDEO) && m->Fps100 >= 3000) {
            Table->HqVideoSupported = TRUE;
        }
    }
    ZoomInitial(Table);
    return Table->Count;
}

ULONG
LumiaModesBuildFromDcc(
    _Out_ LUMIA_MODE_TABLE *Table,
    _In_ const LUMIA_MODE_LIMITS *Limits)
{
    return LumiaModesBuild(Table, g_LumiaDccBlocks, LUMIA_DCC_BLOCK_COUNT, Limits);
}

const LUMIA_MODE *
LumiaModesGet(
    _In_ const LUMIA_MODE_TABLE *Table,
    ULONG Wrapper)
{
    if (Wrapper >= Table->Count) {
        return NULL;
    }
    return &Table->Block[Table->Wrapper[Wrapper]];
}

VOID
LumiaModesSetCurrent(
    _Inout_ LUMIA_MODE_TABLE *Table,
    ULONG Wrapper,
    BOOLEAN Streaming)
{
    Table->Current = Wrapper;
    if (!Streaming) {
        ZoomRebase(Table);
    }
}

/* ------------------------------------------------------------------------------------------ */
/* FindSensorMode (FUN_004049a4, asm 0x4049a4..0x404d72) [V]                                  */
/* ------------------------------------------------------------------------------------------ */

VOID
LumiaModesFind(
    _In_ const LUMIA_MODE_TABLE *Table,
    _In_ const LUMIA_MODE_REQUEST *Request,
    _Out_ LUMIA_MODE_RESULT *Result)
{
    const ULONG z = Request->ZoomBits;
    ULONG aspect, mask, interval, l90, l88, l8c, i;
    ULONG f20 = LUMIA_F32_ZERO;   /* s16: zoom of the covering pick */
    ULONG f21 = F32_1E9;          /* s17: upscale factor of the upscale pick */
    ULONG f22 = LUMIA_F32_ZERO;   /* s19: zoom of the upscale pick */
    ULONG fw, fh;
    LONG rw, rh;
    BOOLEAN rate = FALSE, hqOk;

    RtlZeroMemory(Result, sizeof(*Result));
    Result->Wrapper = LUMIA_MODE_NONE;
    Result->Status = LUMIA_FIND_NOT_FOUND;
    if (Request->Height == 0) {
        return;   /* ConfigResolution never calls with W or H = 0; W10M would trap */
    }
    /* aspect from the original request size (before 800x448 -> 1280x720) */
    aspect = (Request->Width * 100) / Request->Height;
    rw = (LONG)Request->Width;
    rh = (LONG)Request->Height;
    mask = Request->OpMode;
    interval = Request->IntervalUs;
    if (Request->KeepStreaming) {
        /* "bSensorModeKeepStreaming is set, look for sensor mode with that support HS still" */
        mask = LUMIA_OP_HS_STILL;
        if (interval < 0x1046A) {
            interval = 0x1046A;   /* "faster than 15 fps HS_STILL, cap at 15fps" */
        }
    } else if (Request->OpMode == LUMIA_OPMODE_VIDEO) {
        if (Request->Width == 800 && Request->Height == 448) {
            rw = 1280;
            rh = 720;
        }
        mask = LUMIA_OP_VIDEO;
        hqOk = rh > 720 && (Request->Ctx74 >= 720 || Request->Ctx74 == 0);
        if (interval <= 0x7A11) {
            mask = LUMIA_OP_HS_VIDEO;   /* "faster than 32 fps video, treated as HS video" */
        } else if (Request->Flags & 0x10) {
            rate = TRUE;
        } else if (interval < 0x963D) {
            if (Table->HqVideoSupported && aspect > 169 && hqOk) {
                mask = LUMIA_OP_HQ_VIDEO;   /* ">26fps >=720 resolution 16:9 video" */
            } else {
                rate = TRUE;
            }
        } else if (hqOk) {
            mask = LUMIA_OP_HQ_VIDEO;       /* "26fps or slower + >=720 resolution video" */
        } else {
            rate = TRUE;
        }
    } else {
        rate = mask == LUMIA_OP_VIDEO || mask == LUMIA_OP_PREVIEW;
    }
    Result->Mask = mask;
    Result->IntervalUs = interval;
    Result->PixelRateCriterion = rate;

    /* local_90: 0xFFFFFFFF = "Pixel rate is valid criteria, mode with lower pixel rate is
     * preferred"; both branches share it. */
    l90 = rate ? 0xFFFFFFFFu : 0u;
    l88 = l8c = LUMIA_MODE_NONE;
    fw = F32FromS32(rw);
    fh = F32FromS32(rh);
    for (i = 0; i < Table->Count; ++i) {
        const ULONG wrapper = Table->Order[i];
        const LUMIA_MODE *m = &Table->Block[Table->Wrapper[wrapper]];
        const ULONG f = m->Zoom;
        const ULONG clk = m->OpKhz * 1000;   /* mode +0x7C */

        if (AbsDiff(aspect, m->OutAspect) > 7) {
            continue;
        }
        if (!(m->MinIntervalUs <= interval || mask == LUMIA_OP_STILL)) {
            continue;
        }
        if ((m->Ops & mask) == 0) {
            continue;
        }
        if ((LONG)m->OutWidth >= rw && (LONG)m->OutHeight >= rh) {
            /* covering mode */
            if (F32Eq(f20, LUMIA_F32_ZERO) && (F32Eq(z, LUMIA_F32_ZERO) || F32Eq(z, f))) {
                l88 = wrapper;
                if (l90 == 0) {
                    break;
                }
                l90 = clk;
                f20 = f;
            }
            if ((F32Ge(z, f) && F32Lt(f20, f)) || (F32Eq(f20, f) && clk < l90)) {
                l90 = clk;
                l88 = wrapper;
                f20 = f;
            }
        } else if ((LONG)m->OutWidth >= (LONG)Request->MinWidth &&
                   (LONG)m->OutHeight >= (LONG)Request->MinHeight) {
            /* upscale candidate: factor = max(reqW / W, reqH / H) in float32 */
            ULONG fx = F32Div(fw, F32FromS32((LONG)m->OutWidth));
            ULONG fy = F32Div(fh, F32FromS32((LONG)m->OutHeight));
            ULONG fac = F32Gt(fx, fy) ? fx : fy;

            if (F32Lt(fac, f21) || (F32Eq(fac, f21) && clk < l90)) {
                if (F32Eq(f22, LUMIA_F32_ZERO) && (F32Eq(z, LUMIA_F32_ZERO) || F32Eq(z, f))) {
                    l8c = wrapper;
                    f22 = f;
                    l90 = clk;
                    f21 = fac;
                }
                if (F32Ge(z, f) && F32Lt(f22, f)) {
                    l90 = clk;
                    l8c = wrapper;
                    f21 = fac;
                    f22 = f;
                }
            }
        }
    }
    if (l88 < Table->Count) {
        Result->Status = LUMIA_FIND_OK;
        Result->Wrapper = l88;
    } else if (l8c < Table->Count) {
        /* "FindSensorMode: Upscaling sensor mode %d by %d/1000" */
        Result->Status = LUMIA_FIND_OK;
        Result->Wrapper = l8c;
        Result->Upscaled = TRUE;
        Result->UpscaleX1000 = F32ToU32(F32Mul(f21, F32_1000));
    }
}

/* ------------------------------------------------------------------------------------------ */
/* Mode configuration (FUN_0040ae9c, FUN_00407544, FUN_0040c5b0, FUN_004128cc, FUN_00407bc8,   */
/* FUN_00403a10) [V]                                                                          */
/* ------------------------------------------------------------------------------------------ */

#define LUMIA_PIXEL_RATE_LIMIT_MHZ        0x1D1u   /* 465: VF, video, HS video, HS still [V] */
#define LUMIA_PIXEL_RATE_LIMIT_STILL_MHZ  0x1FCu   /* 508: still [V] */
#define LUMIA_HS_VIDEO_INTERVAL_US        0x7A12u  /* HS video below this interval [V] */

static ULONG
ConfigTrap(LUMIA_MODE_CONFIG *c)
{
    c->Status = LUMIA_CONFIG_TRAP;   /* NOT W10M: it would execute udf (divide by zero) */
    return c->Status;
}

ULONG
LumiaModesConfigure(
    _Inout_ LUMIA_MODE_TABLE *Table,
    ULONG Wrapper,
    ULONG OpMode,
    ULONG IntervalUs,
    BOOLEAN KeepStreaming,
    _Out_ LUMIA_MODE_CONFIG *Config)
{
    const LUMIA_MODE_LIMITS *lim = &Table->Limits;
    LUMIA_MODE *m;
    ULONG minFll, maxFll, maxLl, minFblank;
    ULONG ll, wanted, mhz, fblank, c, minf, t1, req, fll, x, fps, opll, bits, ddrKhz;

    RtlZeroMemory(Config, sizeof(*Config));
    Config->Wrapper = Wrapper;
    Config->OpMode = OpMode;
    Config->IntervalUs = IntervalUs;
    if (Wrapper >= Table->Count) {
        Config->Status = LUMIA_CONFIG_BAD_MODE;
        return Config->Status;
    }
    m = &Table->Block[Table->Wrapper[Wrapper]];
    Config->DccMode = m->DccMode;

    /* FUN_0040ae9c: usage mode and pixel-rate limit by op mode (mode +0xA0) */
    switch (OpMode) {
    case LUMIA_OPMODE_PREVIEW:
        Config->Usage = KeepStreaming ? LUMIA_USAGE_HS_STILL : LUMIA_USAGE_VF;
        Config->PixelRateLimitMhz = LUMIA_PIXEL_RATE_LIMIT_MHZ;
        break;
    case LUMIA_OPMODE_STILL:
        Config->Usage = LUMIA_USAGE_STILL;
        Config->PixelRateLimitMhz = LUMIA_PIXEL_RATE_LIMIT_STILL_MHZ;
        break;
    case LUMIA_OPMODE_VIDEO:
        if (IntervalUs < LUMIA_HS_VIDEO_INTERVAL_US && (m->Ops & LUMIA_OP_HS_VIDEO)) {
            Config->Usage = LUMIA_USAGE_HS_VIDEO;
            Config->PixelRateLimitMhz = LUMIA_PIXEL_RATE_LIMIT_MHZ;
        } else if (!(m->Ops & LUMIA_OP_HQ_VIDEO)) {
            Config->Usage = LUMIA_USAGE_VIDEO;
            Config->PixelRateLimitMhz = LUMIA_PIXEL_RATE_LIMIT_MHZ;
        } else {
            Config->Usage = LUMIA_USAGE_HQ_VIDEO;
            Config->PixelRateLimitMhz = lim->HqLimitKhz / 1000;   /* DAT_00449ca4 */
        }
        break;
    default:
        Config->Status = LUMIA_CONFIG_BAD_OP;
        return Config->Status;
    }

    /* FUN_00407544 real call: the frame_rate request. fps = (u16)(1e8 / interval) in double, which
     * truncates to the integer quotient for every u32 interval; 1500 when no interval was set. */
    if (Config->Usage == LUMIA_USAGE_STILL) {
        if (m->MinIntervalUs == 0) {
            return ConfigTrap(Config);   /* NOT W10M: 1e8/0.0 (Fps100 is never 0 for a published mode) */
        }
        Config->RequestFps100 = (100000000u / m->MinIntervalUs) & 0xFFFFu;
    } else if (IntervalUs == 0) {
        Config->RequestFps100 = 1500;
    } else {
        Config->RequestFps100 = (100000000u / IntervalUs) & 0xFFFFu;
    }
    if (Config->Usage == LUMIA_USAGE_HS_VIDEO) {
        Config->FixedFps100 = Config->RequestFps100;   /* "HFR VIDEO (fixed frame rate)" */
        Config->Flags |= LUMIA_CONFIG_F_HFR;
    }
    /* 32.5 line times of the mode's last line time (+0x8CC) */
    Config->MinFrameBlankUs = ((m->LineTimeNs >> 1) + m->LineTimeNs * 32u) / 1000u;
    Config->UserLineLength = ((ULONG)m->OutWidth + 0x20u) & 0xFFFFu;

    /* FUN_0040c5b0: the limit set by the binning byte (sensor info +0xCC..+0xD6) */
    if (m->Binning == 0x11) {
        minFll = lim->MinFll;
        maxFll = lim->MaxFll;
        maxLl = lim->MaxLineLength;
        minFblank = lim->MinFblank;
    } else {
        minFll = lim->BinMinFll;
        maxFll = lim->BinMaxFll;
        maxLl = lim->BinMaxLineLength;
        minFblank = lim->BinMinFblank;
    }
    /* "Line length comes from user" / "from mode"; odd -> even; clamp to the max line length */
    ll = m->LineLength;
    if (ll < Config->UserLineLength) {
        ll = Config->UserLineLength;
    }
    if (ll & 1u) {
        ll = (ll + 1u) & 0xFFFFu;
    }
    if (ll > maxLl) {
        ll = maxLl;
    }
    /* Wanted frame rate (+0x92). NOT W10M: the exposure clause min(fps, 1e8 / ((margin + 1) x ll /
     * vt + exposure)) is not modelled (no AEC; the coarse margin 0x1006 is not read). */
    if (Config->FixedFps100 != 0) {
        wanted = Config->FixedFps100;
    } else {
        wanted = 0xFFFFFFFFu;
        if (Config->RequestFps100 != 0 && Config->RequestFps100 < wanted) {
            wanted = Config->RequestFps100;
        }
        if ((m->Fps100 & 0xFFFFu) < wanted) {
            wanted = m->Fps100 & 0xFFFFu;
        }
    }
    wanted &= 0xFFFFu;
    Config->WantedFps100 = wanted;

    /* FUN_004128cc: pixel-rate limit -> line length */
    if (Config->PixelRateLimitMhz != 0 && Config->PixelRateLimitMhz < m->OpKhz / 1000u) {
        ULONG d = (ULONG)(m->Subsample >> 4) * (ULONG)(m->Binning >> 4) * m->ScaleM;
        ULONG active;

        Config->Flags |= LUMIA_CONFIG_F_PIXEL_RATE;
        if (d == 0 || m->OpKhz == 0) {
            return ConfigTrap(Config);
        }
        active = (lim->ExtraColumns + (((ULONG)m->WoiWidth << 4) / d)) & 0xFFFFu;
        x = (((m->OpKhz / Config->PixelRateLimitMhz) * 0x66u) / 1000u) * active;
        x = (x / 100u) * (m->VtKhz / m->OpKhz);
        if (x & 1u) {
            ++x;
        }
        if (x > maxLl) {
            x = maxLl;
        }
        if (ll < x) {
            ll = x;   /* "op_pix_clk_freq > max_pixel_rate_mpixelps, adjusting line length" */
            Config->Flags |= LUMIA_CONFIG_F_LL_STRETCHED;
        }
    }
    /* Frame blanking: sensor limit unless the client blanking is longer */
    mhz = m->VtKhz / 1000u;
    if (mhz == 0) {
        return ConfigTrap(Config);
    }
    fblank = minFblank;
    if ((minFblank * ll) / mhz < Config->MinFrameBlankUs) {
        /* "Min frame blank comes from client limits" (the model ID 0x0298 is not 0x21AC/0x022F):
         * descriptor +0x9C (= sensor info +0x16A, FUN_00411f7c) + client lines + 1 */
        if (ll == 0) {
            return ConfigTrap(Config);
        }
        fblank = (lim->ExtraRows + (mhz * Config->MinFrameBlankUs) / ll + 1u) & 0xFFFFu;
        Config->Flags |= LUMIA_CONFIG_F_CLIENT_BLANK;
    }
    /* Minimum frame length with this output mode */
    c = ((ULONG)(m->Subsample & 0xFu) * (ULONG)(m->Binning & 0xFu)) & 0xFFu;
    if (c == 0) {
        return ConfigTrap(Config);
    }
    minf = ((ULONG)m->WoiHeight / c + fblank) & 0xFFFFu;
    if (minf < minFll) {
        minf = minFll;
    }
    Config->MinFrameLength = minf;
    /* Required frame length to get the wanted frame rate */
    if (wanted == 0 || ll == 0) {
        return ConfigTrap(Config);
    }
    t1 = (m->VtKhz * 1000u) / wanted;
    req = (t1 * 100u) / ll;
    Config->RequiredFrameLength = req;
    if (req < minf) {
        fll = minf;   /* "Setting frame rate to fastest value that can be reached" */
        Config->Flags |= LUMIA_CONFIG_F_FASTEST;
    } else if (req > maxFll) {
        /* "Setting line length to max value that can be reached" (no long-exposure mode: the
         * model ID is not 0x4541) */
        Config->Flags |= LUMIA_CONFIG_F_MAX_FLL;
        ll = maxLl;
        if (ll == 0) {
            return ConfigTrap(Config);
        }
        req = (t1 * 100u) / ll;
        if (req > maxFll) {
            fll = maxFll;
            Config->Flags |= LUMIA_CONFIG_F_FLL_CLAMPED;
        } else {
            fll = req;
        }
    } else {
        fll = req;
    }
    fll &= 0xFFFFu;
    /* +0x80 */
    if (minf < fll) {
        if (minf == 0) {
            return ConfigTrap(Config);
        }
        x = (t1 * 100u) / minf;
        Config->MaxLineLengthPck = (x <= maxLl ? x : maxLl) & 0xFFFFu;
    } else {
        Config->MaxLineLengthPck = m->LineLength;
    }
    /* Actual frame rate, op line length, line time */
    if (fll == 0 || m->VtKhz / 100u == 0 || m->OpKhz / 100u == 0) {
        return ConfigTrap(Config);
    }
    fps = ((((m->VtKhz * 1000u) / fll) * 100u) / ll) & 0xFFFFu;
    opll = ((ll * (m->OpKhz / 100u)) / (m->VtKhz / 100u)) & 0xFFFFu;
    Config->LineLength = ll;
    Config->FrameLength = fll;
    Config->Fps100 = fps;
    Config->OpLineLength = opll;
    Config->LineTimeNs = (opll * 10000u) / (m->OpKhz / 100u);

    /* FUN_00407bc8 feedback: frame interval, clocks, DDR = ((op x bits / lanes) >> 1) x 1000 */
    if (fps == 0 || lim->OpLanes == 0 || m->Bpp == 0) {
        return ConfigTrap(Config);
    }
    Config->FrameIntervalUs = 100000000u / fps;
    Config->VtHz = m->VtKhz * 1000u;
    Config->OpHz = m->OpKhz * 1000u;
    switch (m->FormatCode) {
    case 1:
    case 7:
        bits = 8;
        break;
    case 4:
        bits = 6;
        break;
    default:
        bits = 10;
        break;
    }
    ddrKhz = ((m->OpKhz * bits) / lim->OpLanes) >> 1;
    Config->DdrClkHz = ddrKhz * 1000u;
    if (Config->DdrClkHz == 0) {
        return ConfigTrap(Config);
    }
    /* FUN_00403a10, chip class 0x15: settle = (int)(((4e9 / DDR + 100) x 2e8) / 1e9 + 0.5)
     *   = floor((1.6e9 + 41 x DDR) / (2 x DDR)) */
    Config->SettleCount = (ULONG)((1600000000ull + 41ull * Config->DdrClkHz) / (2ull * Config->DdrClkHz));
    /* nPIDataRatePPS before the MSM8994 derate (NOT W10M: the derate is not applied, v0.4.17) */
    Config->ChannelRatePps = (Config->DdrClkHz / m->Bpp) * lim->OpLanes * 2u;

    m->LineTimeNs = Config->LineTimeNs;   /* feedback: mode +0x8CC */
    Config->Status = LUMIA_CONFIG_OK;
    return Config->Status;
}

const struct _LUMIA_DCC_BLOCK *
LumiaModesDccBlock(
    ULONG DccMode)
{
    ULONG i;

    for (i = 0; i < LUMIA_DCC_BLOCK_COUNT; ++i) {
        if (g_LumiaDccBlocks[i].DccMode == DccMode) {
            return &g_LumiaDccBlocks[i];
        }
    }
    return NULL;
}

ULONG
LumiaModesRatioBits(
    ULONG A,
    ULONG B)
{
    return F32Div(F32FromS32((LONG)A), F32FromS32((LONG)B));
}

#ifdef LUMIA_MODES_USER_TEST
/* PC test hook only (not in the driver): the float32 primitives, checked against the host FPU by
 * tests/pc/modes_parity.c. Op 5 returns the comparisons as bits: lt 1, gt 2, ge 4, eq 8. */
ULONG
LumiaModesTestF32(ULONG Op, ULONG A, ULONG B)
{
    switch (Op) {
    case 0: return F32Div(A, B);
    case 1: return F32Mul(A, B);
    case 2: return F32FromU32(A);
    case 3: return F32FromS32((LONG)A);
    case 4: return F32ToU32(A);
    case 5: return (F32Lt(A, B) ? 1u : 0u) | (F32Gt(A, B) ? 2u : 0u) | (F32Ge(A, B) ? 4u : 0u) |
                   (F32Eq(A, B) ? 8u : 0u);
    default: return 0;
    }
}
#endif
