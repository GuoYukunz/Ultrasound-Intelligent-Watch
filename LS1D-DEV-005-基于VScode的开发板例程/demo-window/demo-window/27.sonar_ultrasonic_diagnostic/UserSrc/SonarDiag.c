/* 27: raw-hit capture plus diagnostic TOF calculations; no flow calibration. */
#include "Main.h"
#include "SonarDiag.h"
#include "SonarDiagConfig.h"
#include "ls1d_std_cslreg.h"

extern uint32_t tdc2time(const volatile uint32_t *addr, uint32_t cal_c);
extern uint32_t cal_C(uint32_t cal1_addr, uint32_t cal2_addr);

#define TICKS_PER_US           8u
#define TDC_TIMESTAMP_LIMIT   (500 * (int32_t)TICKS_PER_US * (1 << 17))
#define DIAG_MIN_TOF_PS        10000000
#define DIAG_MAX_TOF_PS        500000000
#define DIAG_MEAN_COUNT        (DIAG_HIT_NUM - 2u * DIAG_HIT_TRIM)
/* Each direction: start status + two post-calibration words (no pre-cal/wide mode). */
#define DIAG_STATE_COUNT       3u
#define DIAG_EXPECTED_PTR      ((DIAG_STATE_COUNT << 24) | (DIAG_STATE_COUNT << 16) | \
                                (DIAG_HIT_NUM << 8) | DIAG_HIT_NUM)
#define DIAG_CLOCK_MASK        (CLOCK_LSE_SELECT_STATUS | CLOCK_HSE_SELECT_STATUS | \
                                CLOCK_LSE_FAIL | CLOCK_HSE_FAIL)

static volatile uint8_t result_ready;
static uint32_t seq;
static uint32_t idle_polls;
static uint32_t last_clock_state;

typedef struct {
    uint32_t raw;
    int32_t ticks;
    int32_t end_ps;
    int32_t tof_ps;
} DiagHit;

typedef struct {
    DiagHit hits[DIAG_HIT_NUM];
    uint32_t cal_c;
    int32_t start_ps;
    int32_t mean_tof_ps;
    uint32_t invalid_hit_mask;
} DiagDirection;

static DiagDirection forward, backward;

/* 15.17 ticks at 125000 ps per whole tick. Use exact integer scaling so
 * end_ps - start_ps and the logged per-hit TOF agree, including negative starts. */
static int32_t timestamp_ps(int32_t ticks)
{
    uint32_t magnitude = (uint32_t)(ticks < 0 ? -ticks : ticks);
    uint32_t whole = (magnitude >> 14) * 15625u;
    uint32_t fraction = (((magnitude & 0x3fffu) * 15625u) + 8192u) >> 14;
    int32_t ps = (int32_t)(whole + fraction);
    return ticks < 0 ? -ps : ps;
}

static uint8_t timestamp_valid(int32_t ticks)
{
    return ticks >= -TDC_TIMESTAMP_LIMIT && ticks <= TDC_TIMESTAMP_LIMIT;
}

static uint32_t read_cal(uint32_t state)
{
    uint32_t cal1 = *(volatile uint32_t *)(state + 4u);
    uint32_t cal2 = *(volatile uint32_t *)(state + 8u);
    uint32_t delta = cal2 - cal1;

    /* cal_C divides by the signed calibration difference. TDCC uses a 24-bit C. */
    if (delta == 0 || delta > 0x7fffffffu) return 0;
    uint32_t value = cal_C(state + 4u, state + 8u);
    return value <= 0xffffffu ? value : 0;
}

static void capture_hits(DiagDirection *dir, uint32_t base)
{
    uint32_t i, sum = 0;
    dir->invalid_hit_mask = 0;
    for (i = 0; i < DIAG_HIT_NUM; ++i)
    {
        const volatile uint32_t *addr = (const volatile uint32_t *)(base + i * 4u);
        DiagHit *hit = &dir->hits[i];
        hit->raw = *addr;
        hit->ticks = (int32_t)tdc2time(addr, dir->cal_c);
        hit->end_ps = timestamp_valid(hit->ticks) ? timestamp_ps(hit->ticks) : 0;
        hit->tof_ps = hit->end_ps - dir->start_ps;
        if (!timestamp_valid(hit->ticks) || hit->tof_ps < DIAG_MIN_TOF_PS ||
            hit->tof_ps > DIAG_MAX_TOF_PS)
        {
            hit->tof_ps = -1;
            dir->invalid_hit_mask |= 1u << i;
        }
        else if (i >= DIAG_HIT_TRIM && i < DIAG_HIT_NUM - DIAG_HIT_TRIM)
        {
            sum += (uint32_t)hit->tof_ps;
        }
    }
    dir->mean_tof_ps = (int32_t)(sum / DIAG_MEAN_COUNT);
}

static void print_hits(const DiagDirection *dir, const char *label, uint32_t ptr)
{
    uint32_t i;
    for (i = 0; i < DIAG_HIT_NUM; ++i)
    {
        const DiagHit *hit = &dir->hits[i];
        printf("SONAR27,%u,%s,%u,%u,%d,%d,%d,%d,%u,%u\r\n",
               (unsigned)seq, label, (unsigned)i, (unsigned)hit->raw,
               (int)hit->ticks, (int)hit->end_ps, (int)dir->start_ps, (int)hit->tof_ps,
               (unsigned)dir->cal_c, (unsigned)ptr);
    }
}

static void print_clock(const char *stage, uint32_t timing, uint8_t failed)
{
    printf("%s,%u,CLOCK,stage=%s,timing=0x%x,lse_sel=%u,lse_fail=%u,hse_sel=%u,hse_fail=%u\r\n",
           failed ? "SONAR27_ERR" : "SONAR27_STATUS", (unsigned)seq, stage, (unsigned)timing,
           (unsigned)((timing & CLOCK_LSE_SELECT_STATUS) != 0),
           (unsigned)((timing & CLOCK_LSE_FAIL) != 0),
           (unsigned)((timing & CLOCK_HSE_SELECT_STATUS) != 0),
           (unsigned)((timing & CLOCK_HSE_FAIL) != 0));
}

static uint8_t clock_fault(uint32_t timing)
{
    const uint32_t selected = CLOCK_LSE_SELECT_STATUS | CLOCK_HSE_SELECT_STATUS;
    return (timing & DIAG_CLOCK_MASK) != selected;
}

void SonarDiag_NotifyResult(void)
{
    result_ready = 1;
    /* Acknowledge the result read only after main has copied the frame. */
    MEASURE_ClearIT(MEASURE_INT_RES_READ);
}

void SonarDiag_Init(ErrorStatus clock_status)
{
    MeasureGate_InitTypeDef gate1 = {
        0, DIAG_GATE1_START_US * TICKS_PER_US, 0,
        DIAG_GATE1_WIDTH_US * TICKS_PER_US, 0, 0
    };
    MeasureGate_InitTypeDef gate2 = {1, 7 * TICKS_PER_US - 1, 0, 1, 0, 1};
    uint32_t timing = PMU->TIMING;

    result_ready = 0;
    seq = 0;
    idle_polls = 0;
    last_clock_state = timing & DIAG_CLOCK_MASK;
    print_clock("init", timing, clock_status != SUCCESS || clock_fault(timing));

    MEASURE_DefaultInit();
    POWER_SonarOffConfig(RESET);
    MEASURE_SetCruiseTOF(DIAG_CRUISE_TOF);
    MEASURE_SetPulseWaveFireNum(DIAG_FIRE_NUM);
    MEASURE_SetPulseWaveHitNum(DIAG_HIT_NUM);
    MEASURE_SetPulseFirstWaveThreshold(DIAG_THRESHOLD);
    MEASURE_SetAutoCalculateMode(DISABLE);
    MEASURE_SetAutoCalculateHitNum(DIAG_HIT_NUM - 1);
    MEASURE_SetAutoCalculateFltRate(DIAG_HW_FLT_RATE);
    MEASURE_SetPulseWaveWaitEnd(DIAG_FIRE_NUM + 6);
    MEASURE_SetPulseWaveTailEnd(DIAG_FIRE_NUM + 1);
    MEASURE_TdcSetWindow(&gate1);
    MEASURE_TdcSetWindow(&gate2);
    MEASURE_SetTdcAutoCalPre(DISABLE);
    MEASURE_SetTdcAutoCalPst(ENABLE);
    MEASURE_SetPulseWaveWideMode(DISABLE);
    MEASURE_SetFirstPulseWaveMode(ENABLE);
    MEASURE_SetPulseWaveHitIgnNum(0);
    MEASURE_ClearTdcResReg();
    MEASURE_ClearTdcCalReg();
    MEASURE_ClearResPtrReg();
    MEASURE_ITConfig(MEASURE_INT_RES_READ, ENABLE);
    MEASURE_ClearResITAndReadFlag();
    MEASURE_SetWatchDog(ENABLE);
    printf("SONAR27_READY,fire=%u,hit=%u,threshold=%u,gate_start_us=%u,gate_width_us=%u,filter=%u,cycle_ps=%u\r\n",
           (unsigned)DIAG_FIRE_NUM, (unsigned)DIAG_HIT_NUM,
           (unsigned)DIAG_THRESHOLD, (unsigned)DIAG_GATE1_START_US,
           (unsigned)DIAG_GATE1_WIDTH_US, (unsigned)DIAG_HW_FLT_RATE, (unsigned)DIAG_SOUND_CYCLE_PS);
    printf("SONAR27_HEADER,seq,dir,hit,raw_reg,tdc1517,absolute_ps,start_ps,tof_ps,cal,resptr\r\n");
    MEASURE_SetCruiseMode(MEASURE_CRUISE_MODE_TOF);
}

void SonarDiag_Task(void)
{
    const uint32_t middle_hits = ((1u << DIAG_MEAN_COUNT) - 1u) << DIAG_HIT_TRIM;
    const uint32_t no_irq_polls = DIAG_NO_IRQ_MS / DIAG_POLL_MS;
    uint32_t timing = PMU->TIMING;
    uint32_t clock_state = timing & DIAG_CLOCK_MASK;
    uint32_t ptr;
    int32_t start_f, start_b, end_f_ps, end_b_ps, dtof, phase;

    if (clock_state != last_clock_state)
    {
        last_clock_state = clock_state;
        print_clock("run", timing, clock_fault(timing));
    }
    if (!result_ready)
    {
        /* CPU-delay polling in main, not the 32 kHz clock under diagnosis. */
        if (idle_polls < no_irq_polls && ++idle_polls == no_irq_polls && !result_ready)
            printf("SONAR27_ERR,%u,NO_IRQ,wait_ms=%u,timing=0x%x,resptr=0x%x,pending=%u\r\n",
                   (unsigned)seq, (unsigned)DIAG_NO_IRQ_MS, (unsigned)timing,
                   (unsigned)MEASURE_GetResPtrReg(), (unsigned)MEASURE_GetITStatus(MEASURE_INT_RES_READ));
        return;
    }
    result_ready = 0;
    idle_polls = 0;
    ++seq;

    ptr = MEASURE_GetResPtrReg();
    if (ptr != DIAG_EXPECTED_PTR)
    {
        MEASURE_ClearResITAndReadFlag();
        printf("SONAR27_ERR,%u,PTR,resptr=0x%x,expect=0x%x,timeout=%u,hit_f=%u,hit_b=%u,sts_f=%u,sts_b=%u\r\n",
               (unsigned)seq, (unsigned)ptr, (unsigned)DIAG_EXPECTED_PTR, (unsigned)(ptr >> 31),
               (unsigned)(ptr & 0xffu), (unsigned)((ptr >> 8) & 0xffu),
               (unsigned)((ptr >> 16) & 0xffu), (unsigned)((ptr >> 24) & 0x7fu));
        return;
    }

    forward.cal_c = read_cal(StsFwd);
    backward.cal_c = read_cal(StsBwd);
    if (forward.cal_c == 0 || backward.cal_c == 0)
    {
        MEASURE_ClearResITAndReadFlag();
        printf("SONAR27_ERR,%u,CAL,cal_f=%u,cal_b=%u\r\n", (unsigned)seq,
               (unsigned)forward.cal_c, (unsigned)backward.cal_c);
        return;
    }

    start_f = (int32_t)tdc2time((const volatile uint32_t *)StsFwd, forward.cal_c);
    start_b = (int32_t)tdc2time((const volatile uint32_t *)StsBwd, backward.cal_c);
    if (!timestamp_valid(start_f) || !timestamp_valid(start_b))
    {
        MEASURE_ClearResITAndReadFlag();
        printf("SONAR27_ERR,%u,START,tdc_f=%d,tdc_b=%d\r\n", (unsigned)seq, (int)start_f, (int)start_b);
        return;
    }
    forward.start_ps = timestamp_ps(start_f);
    backward.start_ps = timestamp_ps(start_b);
    capture_hits(&forward, ResFwd);
    capture_hits(&backward, ResBwd);
    MEASURE_ClearResITAndReadFlag();

    if ((forward.invalid_hit_mask | backward.invalid_hit_mask) & middle_hits)
    {
        printf("SONAR27_ERR,%u,HIT,invalid_f=0x%x,invalid_b=0x%x\r\n", (unsigned)seq,
               (unsigned)forward.invalid_hit_mask, (unsigned)backward.invalid_hit_mask);
    }
    else
    {
        end_f_ps = forward.start_ps + forward.mean_tof_ps;
        end_b_ps = backward.start_ps + backward.mean_tof_ps;
        dtof = backward.mean_tof_ps - forward.mean_tof_ps;
        phase = dtof % (int32_t)DIAG_SOUND_CYCLE_PS;
        if (phase >= (int32_t)(DIAG_SOUND_CYCLE_PS / 2u)) phase -= (int32_t)DIAG_SOUND_CYCLE_PS;
        if (phase < -(int32_t)(DIAG_SOUND_CYCLE_PS / 2u)) phase += (int32_t)DIAG_SOUND_CYCLE_PS;

        printf("SONAR27_CALC,%u,%d,%d,%d,%d,%d,%d,%u,%d,%d,%d\r\n",
               (unsigned)seq, (int)forward.mean_tof_ps, (int)backward.mean_tof_ps,
               (int)forward.start_ps, (int)backward.start_ps, (int)dtof, (int)phase,
               (unsigned)DIAG_SOUND_CYCLE_PS, (int)end_f_ps, (int)end_b_ps, (int)(end_b_ps - end_f_ps));
    }
    print_hits(&forward, "F", ptr);
    print_hits(&backward, "B", ptr);
}
