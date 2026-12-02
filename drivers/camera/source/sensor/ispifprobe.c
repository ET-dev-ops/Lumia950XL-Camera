/*
 * v0.4.5 READ-ONLY ISPIF reset probe: ISPIF status + camera clock/power-domain status
 * (rear node, AVS probe armed only).
 *
 * Question: during qccamisp8994's ISPIF_CMD_ID_RESET wait, are the clocks the ISPIF needs
 * actually running, and does the reset-done bit ever latch?
 *
 * Evidence:
 *  [V ACPI] ISPIF base 0xFDA0A000, length 0xC00 = first QCOM2432 (VFE0) memory resource.
 *  [V qccamisp8994 FUN_14001e390] status0/1/2 at ISPIF+0x21C/+0x220/+0x224; status0 bit 27
 *       = "Ispif Reset Irq"; IRQ mask at +0x208.
 *  [V qccamisp8994 FUN_14001ee40] reset wait = 2000 ms; timeout path does not clear status.
 *  [HW v0.4.4] status0 bit 27 never latched; all reads live (mask 0x08000000).
 *  [HW v0.4.4 + corrected trace clock] AVS sensor OPEN precedes the reset by ~45 ms;
 *       CLOSE comes after the timeout (v0.4.4 sampled too late).
 *  [V DSDT PEP0 CPXC] camss_ispif_ahb_clk, camss_csi_vfe0/1_clk and the CSI0 clocks are
 *       switched on by \_SB.CAMS (this node) DSTATE 0, not by the ISP.
 *  [S] CBCR/GDSCR offsets: Linux mmcc-msm8994.c; mclk0/cci offsets from the same file
 *       read live on this phone (v0.2.17/v0.2.20).
 *
 * Method: map both pages at PASSIVE (mapping reads nothing). One baseline sample at the
 * first GETFNTABLE. On each AVS sensor open start a window: +50 ms, then every 100 ms,
 * 20 samples (covers the 2.0 s reset wait). READ_REGISTER_ULONG only, apart from the
 * no-op CSI1 restore guard. Timer stopped and pages unmapped in D0Exit.
 *
 * v0.4.11: also maps CAMSS top (0xFDA00000, CAMP memory resource 2) and reads the ten CSI
 * clock-mux registers (+0x20..+0x44) in every sample, behind the same clock gate. The
 * v0.4.10 ISPIF write-landing test is retired (result recorded: writes land).
 */
#include "lumia_sensor.h"

/* ISPIF registers read per sample (offsets from LUMIA_ISPIF_BASE_PA). */
static const ULONG g_LumiaIspifProbeOffsets[LUMIA_ISPIF_PROBE_REGS] = {
    LUMIA_ISPIF_STATUS0_OFF,
    LUMIA_ISPIF_STATUS1_OFF,
    LUMIA_ISPIF_STATUS2_OFF,
    LUMIA_ISPIF_IRQ_MASK0_OFF,
    LUMIA_ISPIF_WORD0_OFF,          /* v0.4.6 */
    LUMIA_ISPIF_RST_CMD0_OFF,       /* v0.4.6: do the reset bits stay set? */
    LUMIA_ISPIF_RST_CMD1_OFF,       /* v0.4.6 */
};
C_ASSERT(sizeof(g_LumiaIspifProbeOffsets) / sizeof(ULONG) == LUMIA_ISPIF_PROBE_REGS);

/* MMCC registers read per sample, offsets relative to page 0xFD8C3000.
 * Order is the telemetry order (tools/decode_probe_dump.py). */
static const ULONG g_LumiaMmccProbeOffsets[LUMIA_MMCC_PROBE_REGS] = {
    0x224,  /* camss_ispif_ahb_clk CBCR         (CAMS D0)        */
    0x704,  /* camss_csi_vfe0_clk CBCR          (CAMS D0)        */
    0x714,  /* camss_csi_vfe1_clk CBCR          (CAMS D0)        */
    0x0B4,  /* camss_csi0_clk CBCR              (CAMS D0)        */
    0x0BC,  /* camss_csi0_ahb_clk CBCR          (CAMS D0 / CAMP) */
    0x0C4,  /* camss_csi0phy_clk CBCR           (CAMS D0)        */
    0x0D4,  /* camss_csi0rdi_clk CBCR           (CAMS D0)        */
    0x0E4,  /* camss_csi0pix_clk CBCR           (CAMS D0)        */
    0x024,  /* camss_phy0_csi0phytimer_clk CBCR (CAMS D0)        */
    0x384,  /* camss_mclk0_clk CBCR             (CAMS D0, validated) */
    0x484,  /* camss_top_ahb_clk CBCR           (VFE0 c0 / CAMP) */
    0x48C,  /* camss_ahb_clk CBCR               (VFE0 c0 / CAMP) */
    0x6A8,  /* camss_vfe_vfe0_clk CBCR          (VFE0 c0)        */
    0x6B8,  /* camss_vfe_vfe_ahb_clk CBCR       (VFE0 c0)        */
    0x6BC,  /* camss_vfe_vfe_axi_clk CBCR       (VFE0 c0)        */
    0x4A0,  /* camss_top_gdsc GDSCR             (VDD_CAMSS_TOP)  */
    0x6A4,  /* vfe_gdsc GDSCR                   (VDD_CAMSS_VFE)  */
    /* v0.4.6 [S] mmcc-msm8994.c; owners per DSDT (ISPIF_CLOCK_REQUIREMENTS.md 2a) */
    0x124,  /* camss_csi1_clk CBCR              (no DSDT owner)  */
    0x128,  /* camss_csi1_ahb_clk CBCR          (no DSDT owner)  */
    0x144,  /* camss_csi1rdi_clk CBCR           (no DSDT owner)  */
    0x154,  /* camss_csi1pix_clk CBCR           (no DSDT owner)  */
    0x184,  /* camss_csi2_clk CBCR              (CAMF/CAMT D0)   */
    0x1A4,  /* camss_csi2rdi_clk CBCR           (CAMF/CAMT D0)   */
    0x1B4,  /* camss_csi2pix_clk CBCR           (CAMF/CAMT D0)   */
    0x1E4,  /* camss_csi3_clk CBCR              (CAMT D0)        */
    0x204,  /* camss_csi3rdi_clk CBCR           (CAMT D0)        */
    0x214,  /* camss_csi3pix_clk CBCR           (CAMT D0)        */
    0x6AC,  /* camss_vfe_vfe1_clk CBCR          (VFE0 comp 1)    */
    0x6B0,  /* camss_vfe_cpp_clk CBCR           (VFE0 comp 2)    */
};
C_ASSERT(sizeof(g_LumiaMmccProbeOffsets) / sizeof(ULONG) == LUMIA_MMCC_PROBE_REGS);
/* LUMIA_MMCC_IDX_ISPIF_AHB/TOP_AHB/CAMSS_AHB must index 0x224/0x484/0x48C above;
 * tests/verify_sensor_package.py checks this table order. */

/* v0.4.11 CAMSS-top CSI clock-mux registers (offsets from LUMIA_CAMSS_TOP_BASE_PA), in
 * telemetry order: select/enable pairs, [V] ARM32 platform FUN_004082b4/FUN_00408400 and
 * ARM64 FUN_140009000/FUN_140009150 (CSI_CLOCK_MUX_CONFIG.md section 4). */
static const ULONG g_LumiaCamssMuxOffsets[LUMIA_CAMSS_MUX_REGS] = {
    0x20, 0x24, 0x28, 0x2C, 0x30, 0x34, 0x38, 0x3C, 0x40, 0x44,
};
C_ASSERT(sizeof(g_LumiaCamssMuxOffsets) / sizeof(ULONG) == LUMIA_CAMSS_MUX_REGS);

/* v0.4.13 VFE-domain status per AVS call: a subset of g_LumiaMmccProbeOffsets (same MMCC page,
 * offsets already read on hardware since v0.4.5). */
static const ULONG g_LumiaVfeDomainOffsets[LUMIA_VFE_DOMAIN_REGS] = {
    0x484,  /* camss_top_ahb_clk CBCR     */
    0x48C,  /* camss_ahb_clk CBCR         */
    0x6B8,  /* camss_vfe_vfe_ahb_clk CBCR */
    0x6BC,  /* camss_vfe_vfe_axi_clk CBCR */
    0x6A8,  /* camss_vfe_vfe0_clk CBCR    */
    0x6A4,  /* vfe_gdsc GDSCR             */
    /* v0.4.14 READ-ONLY FD domain (powers MMU6) - [S, recalled] mmcc-msm8994.c, unverified */
    0xB64,  /* fd_gdsc GDSCR              */
    0xB68,  /* fd_core_clk CBCR           */
    0xB6C,  /* fd_core_uar_clk CBCR       */
    0xB70,  /* fd_axi_clk CBCR            */
    0xB74,  /* fd_ahb_clk CBCR            */
    0xB00,  /* fd_core_clk_src CMD_RCGR   */
};
C_ASSERT(sizeof(g_LumiaVfeDomainOffsets) / sizeof(ULONG) == LUMIA_VFE_DOMAIN_REGS);

static
ULONG
LumiaIspifNowMs(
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

/* Read-only snapshot of both register sets. Callable at <= DISPATCH_LEVEL. */
static
VOID
LumiaIspifReadSample(
    _In_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _Out_ LUMIA_ISPIF_SAMPLE *Sample
    )
{
    volatile ULONG *ispif = Context->IspifBase;
    volatile ULONG *mmcc = Context->MmccCamPage;
    volatile ULONG *mux = Context->CamssTop;
    ULONG i;

    BOOLEAN ispifClocked;

    RtlZeroMemory(Sample, sizeof(*Sample));
    Sample->TimeMs = LumiaIspifNowMs(Context);

    /* The clock controller itself is always accessible (read at boot since v0.2.17). */
    for (i = 0; i < LUMIA_MMCC_PROBE_REGS; ++i) {
        Sample->Mmcc[i] = (mmcc != NULL)
            ? READ_REGISTER_ULONG((PULONG)(mmcc + g_LumiaMmccProbeOffsets[i] / sizeof(ULONG)))
            : 0xFFFFFFFF;
    }

    /*
     * Safety gate: an AHB read of an unclocked CAMSS block can hang the bus. Read the
     * ISPIF only when its interface clock and the CAMSS AHB path report running
     * (CLK_OFF clear). Otherwise record LUMIA_ISPIF_SKIPPED_UNCLOCKED.
     */
    ispifClocked = (mmcc != NULL) &&
        ((Sample->Mmcc[LUMIA_MMCC_IDX_ISPIF_AHB] & LUMIA_MMCC_CBCR_CLKOFF_BIT) == 0) &&
        ((Sample->Mmcc[LUMIA_MMCC_IDX_TOP_AHB] & LUMIA_MMCC_CBCR_CLKOFF_BIT) == 0) &&
        ((Sample->Mmcc[LUMIA_MMCC_IDX_CAMSS_AHB] & LUMIA_MMCC_CBCR_CLKOFF_BIT) == 0);

    for (i = 0; i < LUMIA_ISPIF_PROBE_REGS; ++i) {
        if (ispif == NULL) {
            Sample->Ispif[i] = 0xFFFFFFFF;
        } else if (!ispifClocked) {
            Sample->Ispif[i] = LUMIA_ISPIF_SKIPPED_UNCLOCKED;
        } else {
            Sample->Ispif[i] =
                READ_REGISTER_ULONG((PULONG)(ispif + g_LumiaIspifProbeOffsets[i] / sizeof(ULONG)));
        }
    }

    /* v0.4.11: CAMSS top sits on the same CAMSS AHB path; same gate, same skip marker. */
    for (i = 0; i < LUMIA_CAMSS_MUX_REGS; ++i) {
        if (mux == NULL) {
            Sample->Mux[i] = 0xFFFFFFFF;
        } else if (!ispifClocked) {
            Sample->Mux[i] = LUMIA_ISPIF_SKIPPED_UNCLOCKED;
        } else {
            Sample->Mux[i] =
                READ_REGISTER_ULONG((PULONG)(mux + g_LumiaCamssMuxOffsets[i] / sizeof(ULONG)));
        }
    }
}

_Use_decl_annotations_
VOID
LumiaCamssMuxSnapshot(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    ULONG *Values
    )
{
    LUMIA_ISPIF_SAMPLE sample;

    LumiaIspifReadSample(Context, &sample);     /* gate + NULL handling live there */
    RtlCopyMemory(Values, sample.Mux, sizeof(sample.Mux));
}

_Use_decl_annotations_
VOID
LumiaVfeDomainSnapshot(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    ULONG *Values
    )
{
    volatile ULONG *mmcc = Context->MmccCamPage;   /* caller holds AvsLock */
    ULONG i;

    for (i = 0; i < LUMIA_VFE_DOMAIN_REGS; ++i) {
        Values[i] = (mmcc != NULL)
            ? READ_REGISTER_ULONG((PULONG)(mmcc + g_LumiaVfeDomainOffsets[i] / sizeof(ULONG)))
            : 0xFFFFFFFF;
    }
}

/* Store one sample (caller holds no lock). Returns TRUE if the window wants more. */
static
BOOLEAN
LumiaIspifStoreSample(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _Inout_ LUMIA_ISPIF_SAMPLE *Sample,
    _In_ BOOLEAN Baseline
    )
{
    BOOLEAN more = FALSE;

    WdfSpinLockAcquire(Context->AvsLock);
    Sample->Window = Baseline ? 0 : Context->IspifWindows;
    Sample->Index = Baseline ? 0 : Context->IspifWindowSamples;
    if (Context->IspifSampleCount < LUMIA_ISPIF_MAX_SAMPLES) {
        Context->IspifSamples[Context->IspifSampleCount++] = *Sample;
    }
    if (!Baseline) {
        /* Only real reads count (not the unmapped/skipped markers, which have bit 27 set). */
        if (Sample->Ispif[0] != 0xFFFFFFFF && Sample->Ispif[0] != LUMIA_ISPIF_SKIPPED_UNCLOCKED) {
            Context->IspifStatus0Or |= Sample->Ispif[0];
            if (Sample->Ispif[0] & LUMIA_ISPIF_STATUS0_RESET_DONE) {
                Context->IspifResetDoneSeen = TRUE;
            }
        }
        ++Context->IspifWindowSamples;
        if (Context->IspifWindowSamples < LUMIA_ISPIF_SAMPLES_PER_WINDOW &&
            Context->IspifSampleCount < LUMIA_ISPIF_MAX_SAMPLES) {
            more = TRUE;
        } else {
            Context->IspifWindowActive = FALSE;
        }
    }
    WdfSpinLockRelease(Context->AvsLock);
    return more;
}

/*
 * v0.4.8: the v0.4.7 full-window snapshot (ISPIF 0x000-0x3FF) is REMOVED. On hardware it
 * hung the bus at boot (Kernel-Power event 41, no bugcheck, 2026-12-01). Only the
 * individually verified offsets in g_LumiaIspifProbeOffsets may be read.
 */

/*
 * v0.4.9 CSI1 clock test (user-approved write). Branch CBCRs in the MMCC camera page:
 * camss_csi1_clk 0x124, camss_csi1_ahb_clk 0x128, camss_csi1rdi_clk 0x144,
 * camss_csi1pix_clk 0x154 ([S] mmcc-msm8994.c; all read 0x80000000 = OFF on hardware).
 */
static const ULONG g_LumiaCsi1ClkOffsets[LUMIA_CSI1_CLK_COUNT] = { 0x124, 0x128, 0x144, 0x154 };

/* v0.4.10: LumiaCsi1ClockEnable removed (CSI1 test refuted on hardware, v0.4.9). */

/* PASSIVE (D0Exit). Writes the exact original CBCR values back. */
static
VOID
LumiaCsi1ClockRestore(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    volatile ULONG *mmcc = Context->MmccCamPage;
    ULONG i;

    if (mmcc == NULL || !Context->Csi1ClkApplied) {
        return;
    }
    for (i = 0; i < LUMIA_CSI1_CLK_COUNT; ++i) {
        WRITE_REGISTER_ULONG((PULONG)(mmcc + g_LumiaCsi1ClkOffsets[i] / sizeof(ULONG)),
                             Context->Csi1ClkOrig[i]);
    }
    Context->Csi1ClkApplied = FALSE;
    Context->Csi1ClkRestored = 1;
}

/* v0.4.11: the v0.4.10 ISPIF write-landing test is retired (result: writes land). */

static EVT_WDF_TIMER LumiaIspifTimer;

static
VOID
LumiaIspifTimer(
    _In_ WDFTIMER Timer
    )
{
    PLUMIA_SENSOR_DEVICE_CONTEXT context = LumiaSensorGetContext(WdfTimerGetParentObject(Timer));
    LUMIA_ISPIF_SAMPLE sample;
    BOOLEAN more;

    if (context->IspifBase == NULL && context->MmccCamPage == NULL) {
        return;
    }
    LumiaIspifReadSample(context, &sample);
    more = LumiaIspifStoreSample(context, &sample, FALSE);     /* sets Window/Index */
    if (more) {
        (void)WdfTimerStart(Timer, WDF_REL_TIMEOUT_IN_MS(LUMIA_ISPIF_PERIOD_MS));
    }
    WdfWorkItemEnqueue(context->AvsWorkItem);
}

/*
 * v0.4.13 one-shot READ-ONLY MMU1 probe (VCM_SMMU_ACTIVATION_CRASH.md section 6), PASSIVE, at the
 * armed boot's first GETFNTABLE, right after the baseline sample. Question: is the camera SMMU's
 * register space readable at all while every VFE-domain clock and the VFE GDSC report on?
 * Two reads, no write. A flushed breadcrumb precedes each read, so if a read aborts the bus
 * (phone reboots, one-shot arm already consumed) the last stage reached is still on disk.
 */
static
VOID
LumiaMmu1ReadProbe(
    _Inout_ PLUMIA_SENSOR_DEVICE_CONTEXT Context,
    _In_ const LUMIA_ISPIF_SAMPLE *Gate
    )
{
    PHYSICAL_ADDRESS physical;
    volatile ULONG *mmu1;
    BOOLEAN powered;

    PAGED_CODE();

    Context->Mmu1Gate[0] = Gate->Mmcc[LUMIA_MMCC_IDX_TOP_AHB];
    Context->Mmu1Gate[1] = Gate->Mmcc[LUMIA_MMCC_IDX_CAMSS_AHB];
    Context->Mmu1Gate[2] = Gate->Mmcc[LUMIA_MMCC_IDX_VFE_AHB];
    Context->Mmu1Gate[3] = Gate->Mmcc[LUMIA_MMCC_IDX_VFE_AXI];
    Context->Mmu1Gate[4] = Gate->Mmcc[LUMIA_MMCC_IDX_VFE_GDSC];
    powered = Context->MmccCamPage != NULL &&
        (Context->Mmu1Gate[0] & LUMIA_MMCC_CBCR_CLKOFF_BIT) == 0 &&
        (Context->Mmu1Gate[1] & LUMIA_MMCC_CBCR_CLKOFF_BIT) == 0 &&
        (Context->Mmu1Gate[2] & LUMIA_MMCC_CBCR_CLKOFF_BIT) == 0 &&
        (Context->Mmu1Gate[3] & LUMIA_MMCC_CBCR_CLKOFF_BIT) == 0 &&
        (Context->Mmu1Gate[0] != 0xFFFFFFFF) &&
        (Context->Mmu1Gate[4] & LUMIA_MMCC_GDSC_PWR_ON_BIT) != 0;
    if (!powered) {
        Context->Mmu1ProbeStage = LUMIA_MMU1_STAGE_GATE_CLOSED;
        LumiaAvsBreadcrumb(Context, L"Mmu1ProbeStage", Context->Mmu1ProbeStage);
        return;
    }

    physical.QuadPart = (LONGLONG)LUMIA_MMU1_BASE_PA;
    mmu1 = (volatile ULONG *)MmMapIoSpace(physical, LUMIA_MMU1_MAP_SIZE, MmNonCached);
    if (mmu1 == NULL) {
        Context->Mmu1ProbeStage = LUMIA_MMU1_STAGE_MAP_FAILED;
        LumiaAvsBreadcrumb(Context, L"Mmu1ProbeStage", Context->Mmu1ProbeStage);
        return;
    }

    Context->Mmu1ProbeStage = LUMIA_MMU1_STAGE_BEFORE_IDR0;
    LumiaAvsBreadcrumb(Context, L"Mmu1ProbeStage", Context->Mmu1ProbeStage);
    Context->Mmu1Idr0 = READ_REGISTER_ULONG((PULONG)(mmu1 + LUMIA_MMU1_IDR0_OFF / sizeof(ULONG)));

    Context->Mmu1ProbeStage = LUMIA_MMU1_STAGE_BEFORE_PAGE2;
    LumiaAvsBreadcrumb(Context, L"Mmu1Idr0", Context->Mmu1Idr0);
    LumiaAvsBreadcrumb(Context, L"Mmu1ProbeStage", Context->Mmu1ProbeStage);
    Context->Mmu1Page2Word0 = READ_REGISTER_ULONG((PULONG)(mmu1 + LUMIA_MMU1_PAGE2_OFF / sizeof(ULONG)));

    Context->Mmu1ProbeStage = LUMIA_MMU1_STAGE_DONE;
    MmUnmapIoSpace((PVOID)mmu1, LUMIA_MMU1_MAP_SIZE);
    LumiaAvsBreadcrumb(Context, L"Mmu1Page2Word0", Context->Mmu1Page2Word0);
    LumiaAvsBreadcrumb(Context, L"Mmu1ProbeStage", Context->Mmu1ProbeStage);
}

/* v0.4.15 FD branch clocks, enable order: interface (AHB) first, then AXI, core, core UAR.
 * [S] mmcc-msm8994.c; shape verified on hardware in v0.4.14 (CBCRs, CLK_OFF set). */
static const ULONG g_LumiaFdClkOffsets[LUMIA_FD_CLK_COUNT] = {
    0xB74,  /* fd_ahb_clk CBCR      */
    0xB70,  /* fd_axi_clk CBCR      */
    0xB68,  /* fd_core_clk CBCR     */
    0xB6C,  /* fd_core_uar_clk CBCR */
};
C_ASSERT(sizeof(g_LumiaFdClkOffsets) / sizeof(ULONG) == LUMIA_FD_CLK_COUNT);

/*
 * v0.4.15 USER-APPROVED WRITE (see lumia_sensor.h): power the FD domain that MMU6 lives in, once,
 * at the first AVS sensor open - before AVS's VcmManager::ActivateVcm reprograms MMU6.
 * Only bit 0 of the FD GDSCR (SW_COLLAPSE -> 0) and bit 0 of four FD CBCRs (CLK_ENABLE -> 1) are
 * changed; every other bit is written back as read. A flushed breadcrumb precedes each step.
 * The clocks are touched only if the GDSC reports PWR_ON. Nothing is restored (see header).
 */
_Use_decl_annotations_
VOID
LumiaFdDomainPowerUp(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    volatile ULONG *mmcc;
    PULONG gdsc;
    LARGE_INTEGER oneMs;
    ULONG i;
    ULONG waited;
    BOOLEAN allRunning;

    if (KeGetCurrentIrql() != PASSIVE_LEVEL) {
        return;
    }
    if (Context->Role != LumiaSensorRear || !Context->AvsProbeActive ||
        Context->FdPowerStage != LUMIA_FD_STAGE_NONE) {
        return;
    }
    mmcc = Context->MmccCamPage;
    if (mmcc == NULL) {
        Context->FdPowerStage = LUMIA_FD_STAGE_NOT_MAPPED;
        LumiaAvsBreadcrumb(Context, L"FdPowerStage", Context->FdPowerStage);
        return;
    }
    oneMs.QuadPart = -10 * 1000;        /* 1 ms, relative */
    Context->FdPowerMs = LumiaIspifNowMs(Context);

    gdsc = (PULONG)(mmcc + LUMIA_FD_GDSC_OFF / sizeof(ULONG));
    Context->FdGdscBefore = READ_REGISTER_ULONG(gdsc);
    for (i = 0; i < LUMIA_FD_CLK_COUNT; ++i) {
        Context->FdClkBefore[i] =
            READ_REGISTER_ULONG((PULONG)(mmcc + g_LumiaFdClkOffsets[i] / sizeof(ULONG)));
    }

    /* Step 1: un-collapse the FD GDSC (clear SW_COLLAPSE only) and wait for PWR_ON. */
    Context->FdPowerStage = LUMIA_FD_STAGE_BEFORE_GDSC;
    LumiaAvsBreadcrumb(Context, L"FdGdscBefore", Context->FdGdscBefore);
    LumiaAvsBreadcrumb(Context, L"FdPowerStage", Context->FdPowerStage);
    if ((Context->FdGdscBefore & LUMIA_MMCC_GDSC_PWR_ON_BIT) == 0) {
        WRITE_REGISTER_ULONG(gdsc, Context->FdGdscBefore & ~LUMIA_GDSC_SW_COLLAPSE_BIT);
    }
    for (waited = 0; waited < LUMIA_FD_POLL_MS; ++waited) {
        Context->FdGdscAfter = READ_REGISTER_ULONG(gdsc);
        if ((Context->FdGdscAfter & LUMIA_MMCC_GDSC_PWR_ON_BIT) != 0) {
            break;
        }
        KeDelayExecutionThread(KernelMode, FALSE, &oneMs);
    }
    Context->FdGdscPollMs = waited;
    if ((Context->FdGdscAfter & LUMIA_MMCC_GDSC_PWR_ON_BIT) == 0) {
        Context->FdPowerStage = LUMIA_FD_STAGE_GDSC_TIMEOUT;     /* clocks left untouched */
        LumiaAvsBreadcrumb(Context, L"FdGdscAfter", Context->FdGdscAfter);
        LumiaAvsBreadcrumb(Context, L"FdPowerStage", Context->FdPowerStage);
        return;
    }

    /* Step 2: enable the four FD branch clocks (set CLK_ENABLE only), wait for CLK_OFF clear. */
    Context->FdPowerStage = LUMIA_FD_STAGE_BEFORE_CLOCKS;
    LumiaAvsBreadcrumb(Context, L"FdGdscAfter", Context->FdGdscAfter);
    LumiaAvsBreadcrumb(Context, L"FdPowerStage", Context->FdPowerStage);
    for (i = 0; i < LUMIA_FD_CLK_COUNT; ++i) {
        WRITE_REGISTER_ULONG((PULONG)(mmcc + g_LumiaFdClkOffsets[i] / sizeof(ULONG)),
                             Context->FdClkBefore[i] | LUMIA_MMCC_CBCR_ENABLE_BIT);
    }
    for (waited = 0; waited < LUMIA_FD_POLL_MS; ++waited) {
        allRunning = TRUE;
        for (i = 0; i < LUMIA_FD_CLK_COUNT; ++i) {
            Context->FdClkAfter[i] =
                READ_REGISTER_ULONG((PULONG)(mmcc + g_LumiaFdClkOffsets[i] / sizeof(ULONG)));
            if ((Context->FdClkAfter[i] & LUMIA_MMCC_CBCR_CLKOFF_BIT) != 0) {
                allRunning = FALSE;
            }
        }
        if (allRunning) {
            break;
        }
        KeDelayExecutionThread(KernelMode, FALSE, &oneMs);
    }
    Context->FdClkPollMs = waited;
    Context->FdPowerStage = allRunning ? LUMIA_FD_STAGE_DONE : LUMIA_FD_STAGE_CLK_TIMEOUT;
    LumiaAvsBreadcrumb(Context, L"FdPowerStage", Context->FdPowerStage);
}

_Use_decl_annotations_
VOID
LumiaIspifProbeMap(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PHYSICAL_ADDRESS physical;
    WDF_TIMER_CONFIG timerConfig;
    WDF_OBJECT_ATTRIBUTES attributes;
    LUMIA_ISPIF_SAMPLE baseline;
    NTSTATUS status;

    if (KeGetCurrentIrql() != PASSIVE_LEVEL) {
        return;
    }
    if (Context->Role != LumiaSensorRear || !Context->AvsProbeActive) {
        return;
    }
    if (Context->IspifMapAttempted) {
        return;
    }
    Context->IspifMapAttempted = TRUE;

    if (Context->IspifTimer == NULL) {
        WDF_TIMER_CONFIG_INIT(&timerConfig, LumiaIspifTimer);
        timerConfig.AutomaticSerialization = FALSE;
        WDF_OBJECT_ATTRIBUTES_INIT(&attributes);
        attributes.ParentObject = Context->Device;
        status = WdfTimerCreate(&timerConfig, &attributes, &Context->IspifTimer);
        if (!NT_SUCCESS(status)) {
            Context->IspifTimer = NULL;
            Context->IspifMapStatus = status;
            return;
        }
    }

    /* Mapping only creates PTEs; nothing is read here except the baseline below. */
    physical.QuadPart = (LONGLONG)LUMIA_ISPIF_BASE_PA;
    Context->IspifBase = (volatile ULONG *)MmMapIoSpace(physical, LUMIA_ISPIF_MAP_SIZE, MmNonCached);
    physical.QuadPart = (LONGLONG)LUMIA_MMCC_CAM_PAGE_PA;
    Context->MmccCamPage = (volatile ULONG *)MmMapIoSpace(physical, LUMIA_MMCC_CAM_PAGE_SIZE, MmNonCached);
    /* v0.4.11: same physical range the platform maps (MmNonCached), read-only here. */
    physical.QuadPart = (LONGLONG)LUMIA_CAMSS_TOP_BASE_PA;
    Context->CamssTop = (volatile ULONG *)MmMapIoSpace(physical, LUMIA_CAMSS_TOP_MAP_SIZE, MmNonCached);
    Context->IspifMapStatus =
        (Context->IspifBase != NULL && Context->MmccCamPage != NULL && Context->CamssTop != NULL)
        ? STATUS_SUCCESS : STATUS_INSUFFICIENT_RESOURCES;

    /* Baseline (window 0): clock + mux state at boot, before any Camera-app use. */
    if (Context->IspifBase != NULL || Context->MmccCamPage != NULL) {
        LumiaIspifReadSample(Context, &baseline);
        (void)LumiaIspifStoreSample(Context, &baseline, TRUE);
        /* v0.4.14: VFE + FD domain at boot (read-only, MMCC page). */
        WdfSpinLockAcquire(Context->AvsLock);
        LumiaVfeDomainSnapshot(Context, Context->VfeDomainBoot);
        WdfSpinLockRelease(Context->AvsLock);
        /* v0.4.13: one-shot read-only MMU1 probe behind the full VFE-domain gate. */
        if (Context->Mmu1ProbeStage == LUMIA_MMU1_STAGE_NONE) {
            LumiaMmu1ReadProbe(Context, &baseline);
        }
    }
}

_Use_decl_annotations_
VOID
LumiaIspifProbeOnOpen(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    BOOLEAN start = FALSE;

    if ((Context->IspifBase == NULL && Context->MmccCamPage == NULL) || Context->IspifTimer == NULL) {
        return;
    }

    WdfSpinLockAcquire(Context->AvsLock);
    if (!Context->IspifWindowActive &&
        Context->IspifWindows < LUMIA_ISPIF_MAX_WINDOWS &&
        Context->IspifSampleCount < LUMIA_ISPIF_MAX_SAMPLES) {
        Context->IspifWindowActive = TRUE;
        Context->IspifWindowSamples = 0;
        ++Context->IspifWindows;
        Context->IspifLastOpenMs = LumiaIspifNowMs(Context);
        start = TRUE;
    }
    WdfSpinLockRelease(Context->AvsLock);

    if (start) {
        (void)WdfTimerStart(Context->IspifTimer, WDF_REL_TIMEOUT_IN_MS(LUMIA_ISPIF_FIRST_DELAY_MS));
    }
}

_Use_decl_annotations_
VOID
LumiaIspifProbeRelease(
    PLUMIA_SENSOR_DEVICE_CONTEXT Context
    )
{
    PAGED_CODE();

    if (Context->IspifTimer != NULL) {
        (void)WdfTimerStop(Context->IspifTimer, TRUE);     /* waits for a running DPC */
    }
    /* v0.4.9: put the CSI1 branch CBCRs back exactly as found, before unmapping. */
    LumiaCsi1ClockRestore(Context);
    {
        /* v0.4.13: AVS calls snapshot the MMCC page under AvsLock (LumiaAvsLog), so detach every
         * mapping under that lock first; the unmaps then run on private copies. */
        volatile ULONG *ispif = Context->IspifBase;
        volatile ULONG *camss = Context->CamssTop;
        volatile ULONG *mmcc = Context->MmccCamPage;
        if (Context->AvsLock != NULL) {    /* rear node only (driver.c) */
            WdfSpinLockAcquire(Context->AvsLock);
            Context->IspifWindowActive = FALSE;
            ispif = Context->IspifBase;
            camss = Context->CamssTop;
            mmcc = Context->MmccCamPage;
            Context->IspifBase = NULL;
            Context->CamssTop = NULL;
            Context->MmccCamPage = NULL;
            WdfSpinLockRelease(Context->AvsLock);
        } else {
            Context->IspifBase = NULL;
            Context->CamssTop = NULL;
            Context->MmccCamPage = NULL;
        }
        if (ispif != NULL) {
            MmUnmapIoSpace((PVOID)ispif, LUMIA_ISPIF_MAP_SIZE);
        }
        if (camss != NULL) {
            MmUnmapIoSpace((PVOID)camss, LUMIA_CAMSS_TOP_MAP_SIZE);
        }
        if (mmcc != NULL) {
            MmUnmapIoSpace((PVOID)mmcc, LUMIA_MMCC_CAM_PAGE_SIZE);
        }
    }
    Context->IspifMapAttempted = FALSE;
}
