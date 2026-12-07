#ifndef USERINC_SONAR_DIAG_CONFIG_H_
#define USERINC_SONAR_DIAG_CONFIG_H_

/* Conservative known-working base values; change only DIAG_THRESHOLD in scans. */
#include "ls1d_std_measure.h"

#define DIAG_FIRE_NUM          32u
#define DIAG_HIT_NUM           12u
#define DIAG_HIT_TRIM          3u
#define DIAG_THRESHOLD         780u
#define DIAG_HW_FLT_RATE       3u
#define DIAG_GATE1_START_US    54u
#define DIAG_GATE1_WIDTH_US    30u
#define DIAG_CRUISE_TOF        MEASURE_CRUISE_TOF_0dot25s
#define DIAG_SOUND_CYCLE_PS    964000u
#define DIAG_POLL_MS           10u
#define DIAG_NO_IRQ_MS         1000u

#endif
