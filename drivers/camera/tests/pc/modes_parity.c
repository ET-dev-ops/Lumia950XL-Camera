/*
 * v0.5.4b PC parity test for source/sensor/modes.c (user mode, x64 or ARM64 host).
 *
 * Reads a command script (written by modes_parity.py) from argv[1] and prints one line per result.
 * modes_parity.py runs the same script through reverse-engineering/dcc/dcc_mode_descriptors.py and
 * compares the two outputs line by line; they must match exactly.
 *
 * Commands:
 *   L extclk expected lanemode maxlane hq_mhz dpcm derate tree raw10 vtl opl minfll minfb binfll binfb
 *   D                                    build the table from g_LumiaDccBlocks and dump it
 *   F op w h minw minh interval zoombits flags ctx74 keep
 *   S wrapper streaming                  set the current mode (rebase unless streaming), dump zoom
 *   M maxfll maxll binmaxfll binmaxll extracols extrarows   configure limits (take effect at the next D)
 *   G wrapper op interval keep           LumiaModesConfigure on the current table (updates the line time)
 *   C check: the generator summary agrees with the descriptor modes.c derives from the bursts
 *   T count seed                         check modes.c's integer float32 routines against the host FPU
 */
#include <windows.h>
#include <stdio.h>
#include <string.h>
#include "lumia_modes.h"
#include "lumia_dcc_tables.h"

static LUMIA_MODE_LIMITS g_Limits;
static ULONG g_Rng;
static LUMIA_MODE_TABLE g_Table;

static void
DumpTable(void)
{
    ULONG i;

    for (i = 0; i < g_Table.BlockCount; ++i) {
        const LUMIA_MODE *m = &g_Table.Block[i];

        printf("B %u %u %04X %u %u %u %u %u %u %u %u %u %02X %02X %u %u %u %03X %u %u %u %u %08X %u %u\n",
            m->DccMode, m->CdccIndex, m->FormatReg, m->WoiWidth, m->WoiHeight, m->OutWidth, m->OutHeight,
            m->ExtClkX100, m->LaneMode, m->VtKhz, m->OpKhz, m->LineLength, m->Binning, m->Subsample,
            m->ActiveLines, m->Fll, m->Fps100, m->Usage, m->Skip, m->LaneMbps, m->OpLineLength,
            m->PixDeratedKhz, m->Ops, m->MinIntervalUs, m->LineTimeNs);
    }
    for (i = 0; i < g_Table.Count; ++i) {
        const LUMIA_MODE *m = LumiaModesGet(&g_Table, i);

        printf("P %u %u %u %u %08X %08X %08X\n", i, m->DccMode, m->Aspect, m->OutAspect,
            m->ZoomX, m->ZoomY, m->Zoom);
    }
    printf("O");
    for (i = 0; i < g_Table.Count; ++i) {
        printf(" %u", g_Table.Order[i]);
    }
    printf("\nH %u\n", g_Table.HqVideoSupported ? 1u : 0u);
}

static void
DumpZoom(void)
{
    ULONG i;

    for (i = 0; i < g_Table.Count; ++i) {
        const LUMIA_MODE *m = LumiaModesGet(&g_Table, i);

        printf("Z %u %08X %08X %08X\n", i, m->ZoomX, m->ZoomY, m->Zoom);
    }
}

/* The generator decodes each block independently; modes.c scans the bursts. They must agree. */
static int
CheckSummary(void)
{
    ULONG i;
    int bad = 0;
    LUMIA_MODE_LIMITS lim;
    LUMIA_MODE_TABLE t;

    LumiaModesDefaultLimits(&lim);
    LumiaModesBuild(&t, g_LumiaDccBlocks, LUMIA_DCC_BLOCK_COUNT, &lim);
    for (i = 0; i < LUMIA_DCC_BLOCK_COUNT; ++i) {
        const LUMIA_DCC_BLOCK *b = &g_LumiaDccBlocks[i];
        const LUMIA_MODE *m = &t.Block[i];
        ULONG sub = ((b->YOddInc + 1u) / 2u) | (((b->XOddInc + 1u) / 2u) << 4);

        if (m->DccMode != b->DccMode || m->FormatReg != b->CsiFormat ||
            m->WoiWidth != (USHORT)(b->XEnd - b->XStart + 1) || m->WoiHeight != (USHORT)(b->YEnd - b->YStart + 1) ||
            m->OutWidth != b->OutWidth || m->OutHeight != b->OutHeight || m->LineLength != b->LineLength ||
            m->LinkMbps != b->LinkMbps || m->Binning != b->Binning || m->Subsample != sub ||
            (b->LaneModeReg != 0xFF && m->LaneMode != b->LaneModeReg)) {
            printf("C block %u MISMATCH\n", b->DccMode);
            bad = 1;
        }
    }
    printf("C %s %u\n", bad ? "FAIL" : "OK", LUMIA_DCC_BLOCK_COUNT);
    return bad;
}

static ULONG
Rand(void)
{
    g_Rng ^= g_Rng << 13;
    g_Rng ^= g_Rng >> 17;
    g_Rng ^= g_Rng << 5;
    return g_Rng;
}

static ULONG
Bits(float f)
{
    ULONG u;

    memcpy(&u, &f, sizeof(u));
    return u;
}

static float
Flt(ULONG u)
{
    float f;

    memcpy(&f, &u, sizeof(f));
    return f;
}

static int
IsNanBits(ULONG u)
{
    return (u & 0x7FFFFFFFu) > 0x7F800000u;
}

/* A normal float with a moderate exponent (no overflow/underflow in one mul/div); with few
 * significant bits when `shortMant` is set, so products and quotients hit exact ties often. */
static ULONG
RandNormal(int shortMant)
{
    ULONG r = Rand();
    ULONG exp = 80 + Rand() % 95;
    ULONG mant = r & 0x7FFFFFu;

    if (shortMant) {
        mant &= 0x7FF000u << (Rand() % 12);
        mant &= 0x7FFFFFu;
    }
    return (r & 0x80000000u) | (exp << 23) | mant;
}

static ULONG
WantToU32(ULONG a)
{
    float f = Flt(a);

    if (IsNanBits(a) || !(f > 0.0f)) {
        return 0;
    }
    if (f >= 4294967296.0f) {
        return 0xFFFFFFFFu;
    }
    return (ULONG)(ULONGLONG)f;   /* in range: truncation toward zero */
}

static const ULONG g_IntEdges[] = {
    0, 1, 2, 3, 0x7FFFFF, 0x800000, 0xFFFFFF, 0x1000000, 0x1000001, 0x1000002, 0x1000003, 0x1000005,
    0x2000003, 0x7FFFFFBF, 0x7FFFFFC0, 0x7FFFFFFF, 0x80000000, 0x80000001, 0xFFFFFF7F, 0xFFFFFF80,
    0xFFFFFFFF, 476160, 1904640, 6024, 5376, 4294, 0x3F800000, 0x447A0000, 0x4E6E6B28,
};

static int
TestF32(ULONG count, ULONG seed)
{
    ULONG i, a, b, got, want, op;

    g_Rng = seed ? seed : 1;
    for (i = 0; i < count + ARRAYSIZE(g_IntEdges) * ARRAYSIZE(g_IntEdges); ++i) {
        if (i < ARRAYSIZE(g_IntEdges) * ARRAYSIZE(g_IntEdges)) {
            a = g_IntEdges[i / ARRAYSIZE(g_IntEdges)];
            b = g_IntEdges[i % ARRAYSIZE(g_IntEdges)];
            op = 2 + (i % 4);                         /* conversions and comparisons on edge values */
        } else {
            op = Rand() % 6;
            switch (op) {
            case 0:
            case 1:
                a = RandNormal((int)(Rand() & 1));
                b = RandNormal((int)(Rand() & 1));
                break;
            case 4:
                a = Rand();                           /* any bit pattern, incl. NaN/inf/denormal */
                b = 0;
                break;
            default:
                a = Rand() >> (Rand() % 32);
                b = (Rand() & 3) == 0 ? a : RandNormal(0);
                break;
            }
        }
        got = LumiaModesTestF32(op, a, b);
        switch (op) {
        case 0: { volatile float q = Flt(a) / Flt(b); want = Bits(q); break; }
        case 1: { volatile float p = Flt(a) * Flt(b); want = Bits(p); break; }
        case 2: { volatile float c = (float)a; want = Bits(c); break; }
        case 3: { volatile float c = (float)(LONG)a; want = Bits(c); break; }
        case 4: want = WantToU32(a); break;
        default: {
            float x = Flt(a), y = Flt(b);
            want = (x < y ? 1u : 0u) | (x > y ? 2u : 0u) | (x >= y ? 4u : 0u) | (x == y ? 8u : 0u);
            break;
        }
        }
        if (op <= 1 && IsNanBits(want) && IsNanBits(got)) {
            continue;                                 /* NaN payloads differ between hosts */
        }
        if (got != want) {
            printf("T FAIL op %u a %08X b %08X got %08X want %08X\n", op, a, b, got, want);
            return 1;
        }
    }
    printf("T OK %u\n", count);
    return 0;
}

int
main(int argc, char **argv)
{
    FILE *f;
    char line[512];
    int bad = 0;

    if (argc != 2 || fopen_s(&f, argv[1], "r") != 0) {
        fprintf(stderr, "usage: modes_parity <script>\n");
        return 2;
    }
    LumiaModesDefaultLimits(&g_Limits);
    while (fgets(line, sizeof(line), f)) {
        unsigned v[16];
        LUMIA_MODE_REQUEST r;
        LUMIA_MODE_RESULT res;
        LUMIA_MODE_CONFIG cfg;
        int ctx74;

        switch (line[0]) {
        case 'L':
            if (sscanf_s(line + 1, "%u %u %u %u %u %u %u %u %u %u %u %u %u %u %u", &v[0], &v[1], &v[2], &v[3],
                    &v[4], &v[5], &v[6], &v[7], &v[8], &v[9], &v[10], &v[11], &v[12], &v[13], &v[14]) != 15) {
                fprintf(stderr, "bad L line: %s", line);
                return 2;
            }
            g_Limits.ExtClkX100 = v[0];
            g_Limits.ExpectedExtClkX100 = v[1];
            g_Limits.LaneMode = v[2];
            g_Limits.MaxLaneMbps = v[3];
            g_Limits.HqLimitKhz = v[4] * 1000;
            g_Limits.DpcmSupported = (BOOLEAN)(v[5] != 0);
            g_Limits.Derate = (BOOLEAN)(v[6] != 0);
            g_Limits.LaneClockTree = (BOOLEAN)(v[7] != 0);
            g_Limits.Raw10Only = (BOOLEAN)(v[8] != 0);
            g_Limits.VtLanes = v[9];
            g_Limits.OpLanes = v[10];
            g_Limits.MinFll = v[11];
            g_Limits.MinFblank = v[12];
            g_Limits.BinMinFll = v[13];
            g_Limits.BinMinFblank = v[14];
            printf("%s", line);
            break;
        case 'D':
            LumiaModesBuild(&g_Table, g_LumiaDccBlocks, LUMIA_DCC_BLOCK_COUNT, &g_Limits);
            DumpTable();
            break;
        case 'F':
            if (sscanf_s(line + 1, "%u %u %u %u %u %u %x %x %d %u", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5],
                    &v[6], &v[7], &ctx74, &v[8]) != 10) {
                fprintf(stderr, "bad F line: %s", line);
                return 2;
            }
            r.OpMode = v[0];
            r.Width = v[1];
            r.Height = v[2];
            r.MinWidth = v[3];
            r.MinHeight = v[4];
            r.IntervalUs = v[5];
            r.ZoomBits = v[6];
            r.Flags = v[7];
            r.Ctx74 = ctx74;
            r.KeepStreaming = (BOOLEAN)(v[8] != 0);
            LumiaModesFind(&g_Table, &r, &res);
            printf("R %u %u %08X %u %u %u %u\n", res.Status, res.Wrapper, res.Mask, res.IntervalUs,
                res.PixelRateCriterion ? 1u : 0u, res.Upscaled ? 1u : 0u, res.UpscaleX1000);
            break;
        case 'S':
            if (sscanf_s(line + 1, "%u %u", &v[0], &v[1]) != 2) {
                fprintf(stderr, "bad S line: %s", line);
                return 2;
            }
            LumiaModesSetCurrent(&g_Table, v[0], (BOOLEAN)(v[1] != 0));
            printf("S %u %u\n", v[0], v[1]);
            DumpZoom();
            break;
        case 'M':
            if (sscanf_s(line + 1, "%u %u %u %u %u %u", &v[0], &v[1], &v[2], &v[3], &v[4], &v[5]) != 6) {
                fprintf(stderr, "bad M line: %s", line);
                return 2;
            }
            g_Limits.MaxFll = v[0];
            g_Limits.MaxLineLength = v[1];
            g_Limits.BinMaxFll = v[2];
            g_Limits.BinMaxLineLength = v[3];
            g_Limits.ExtraColumns = v[4];
            g_Limits.ExtraRows = v[5];
            printf("%s", line);
            break;
        case 'G':
            if (sscanf_s(line + 1, "%u %u %u %u", &v[0], &v[1], &v[2], &v[3]) != 4) {
                fprintf(stderr, "bad G line: %s", line);
                return 2;
            }
            LumiaModesConfigure(&g_Table, v[0], v[1], v[2], (BOOLEAN)(v[3] != 0), &cfg);
            if (cfg.Status != LUMIA_CONFIG_OK) {
                printf("G %u %u %u %u %u\n", cfg.Status, cfg.Wrapper, cfg.OpMode, cfg.IntervalUs, cfg.Usage);
                break;
            }
            printf("G 0 %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %u %02X\n",
                cfg.Wrapper, cfg.DccMode, cfg.OpMode, cfg.IntervalUs, cfg.Usage, cfg.PixelRateLimitMhz,
                cfg.RequestFps100, cfg.FixedFps100, cfg.MinFrameBlankUs, cfg.UserLineLength, cfg.WantedFps100,
                cfg.LineLength, cfg.FrameLength, cfg.MinFrameLength, cfg.RequiredFrameLength,
                cfg.MaxLineLengthPck, cfg.Fps100, cfg.OpLineLength, cfg.LineTimeNs, cfg.FrameIntervalUs,
                cfg.VtHz, cfg.OpHz, cfg.DdrClkHz, cfg.SettleCount, cfg.ChannelRatePps, cfg.Flags);
            break;
        case 'C':
            bad |= CheckSummary();
            break;
        case 'T':
            if (sscanf_s(line + 1, "%u %u", &v[0], &v[1]) != 2) {
                fprintf(stderr, "bad T line: %s", line);
                return 2;
            }
            bad |= TestF32(v[0], v[1]);
            break;
        default:
            break;
        }
    }
    fclose(f);
    return bad;
}
