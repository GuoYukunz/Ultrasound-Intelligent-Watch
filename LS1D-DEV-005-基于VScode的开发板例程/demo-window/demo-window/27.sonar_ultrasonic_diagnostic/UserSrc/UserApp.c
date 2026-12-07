/********************************************************************
 * 文件名：  UserApp.c
 * 模块：    应用层
 *
 * 把测量（UserMeasure）、流量（UserFlow）、上报（UART）、显示（UserLcd）
 * 串成一条完整的线：
 *
 *   主循环每 50 ms 调一次 App_Task()
 *     │
 *     ├─ Measure_Poll() = NONE ─────► 芯片没测完，直接返回
 *     ├─ Measure_Poll() = OK ───────► ① 帧号 +1，先上报原始 Tf/Tr
 *     │                                ② 前 20 帧：收集 ΔT 做静水零点（中值）
 *     │                                ③ 之后：算流量，上报 SONAR_FLOW
 *     │                                ④ 刷新段码屏
 *     ├─ Measure_Poll() = REJECT ───► 打印被剔除的原始时间
 *     └─ PTR / CAL 错误 ────────────► 打印错误码
 *
 ********************************************************************/

#include "Main.h"
#include "AppConfig.h"
#include "UserMeasure.h"
#include "UserFlow.h"
#include "UserApp.h"
#include "UserLcd.h"

/* ---------------- 运行状态 ---------------- */
static uint32_t      s_seq       = 0;   /* 有效帧计数（也是上报里的序号） */
static uint32_t      s_last_seq  = 0;   /* 上一帧的序号，用来算时间间隔   */
static MeasureSample s_sample;          /* 最近一帧测量结果               */

/* 上电静水零点标定的采样缓冲（环形窗口，见 app_zero_push） */
static int32_t  s_zero_buf[APP_ZERO_FRAMES];
static uint32_t s_zero_n    = 0;   /* 已采集帧数，用来判窗口是否填满 */
static uint32_t s_zero_pos  = 0;   /* 环形写指针                     */
static uint32_t s_zero_log  = 0;   /* 未稳定时的打印节流             */
static uint8_t  s_zero_done = 0;

/* ==================================================================
 * 上电日志
 * ================================================================== */
static void app_print_boot_log(void)
{
	FlowConfig cfg;

	printf("SONAR_READY,baud=115200,format=SONAR,v2\r\n");
	printf("SONAR_RESET,source=%x\r\n", (unsigned)POWER_GetResetSource());

	printf("SONAR_CLOCK,inte8m=%d,osc32k=%x,timing=%x\r\n",
			(int)inte8m, (unsigned)inte32K, (unsigned)*(volatile uint32_t *)0x1feb0000);

	if(CLOCK_GetFlagStatus(CLOCK_HSE_FAIL) != RESET)
	{
		printf("SONAR_CLOCK_STATUS,HSE_FAIL\r\n");
	}
	if(CLOCK_GetFlagStatus(CLOCK_HSE_SELECT_STATUS) == RESET)
	{
		printf("SONAR_CLOCK_STATUS,HSE_NOT_SELECTED\r\n");
	}
	if(CLOCK_GetFlagStatus(CLOCK_LSE_FAIL) != RESET)
	{
		printf("SONAR_CLOCK_STATUS,LSE_FAIL\r\n");
	}
	if(CLOCK_GetFlagStatus(CLOCK_LSE_SELECT_STATUS) == RESET)
	{
		printf("SONAR_CLOCK_WARNING,32K source not selected; measurement may be unavailable\r\n");
		CLOCK_DelayS(20);
	}

	printf("SONAR_HEADER,seq,dtof_ps,forward_ps,backward_ps\r\n");
	printf("SONAR_LCD,layout=Tf3-Tr3,unit=0.1us,start_fix=%u\r\n",
			(unsigned)MEAS_FIX_START_TIME);

	Flow_GetConfig(&cfg);
	printf("SONAR_FLOWCFG,L_mm10=%u,D_mm10=%u,d_us100=%u,K_milli=%u\r\n",
			(unsigned)(cfg.path_mm * 10.0f),
			(unsigned)(cfg.pipe_id_mm * 10.0f),
			(unsigned)(cfg.tof_offset_ps / 10000),
			(unsigned)(cfg.profile_k * 1000.0f));
}

/* ==================================================================
 * 静水零点标定
 * ================================================================== */

static int32_t app_zero_median(int32_t *spread_out)
{
	int32_t  tmp[APP_ZERO_FRAMES];
	int32_t  key;
	uint32_t i, j;

	for(i = 0; i < APP_ZERO_FRAMES; i++)
	{
		tmp[i] = s_zero_buf[i];
	}
	for(i = 1; i < APP_ZERO_FRAMES; i++)
	{
		key = tmp[i];
		j = i;
		while((j > 0) && (tmp[j - 1] > key))
		{
			tmp[j] = tmp[j - 1];
			j--;
		}
		tmp[j] = key;
	}

	/* 排好序后两端相减就是极差，比中位数更能说明"水到底停没停" */
#if FLOW_USE_PHASE_MOD
	/* 相位域的余数是环形的：950 和 10 其实只差 24 ns，不是 940 ns。
	 * 照搬首尾相减会把极差算成 940，标定永远过不了；中值也会算成 480。
	 * 做法是找排序后相邻两点的最大空隙（连同首尾环绕那一段一起比），
	 * 最小包容弧的宽度 = P − 最大空隙，中值取弧中间那个元素。 */
	{
		int32_t  per = (int32_t)MEAS_SOUND_CYCLE_PS;
		int32_t  gap;
		int32_t  best = -1;
		uint32_t rot  = 0;

		for(i = 0; (i + 1u) < APP_ZERO_FRAMES; i++)
		{
			gap = tmp[i + 1u] - tmp[i];
			if(gap > best)
			{
				best = gap;
				rot  = i + 1u;
			}
		}
		gap = tmp[0] + per - tmp[APP_ZERO_FRAMES - 1u];
		if(gap > best)
		{
			best = gap;
			rot  = 0;
		}

		if(spread_out != 0)
		{
			*spread_out = per - best;
		}
		return tmp[(rot + APP_ZERO_FRAMES / 2u) % APP_ZERO_FRAMES];
	}
#else
	if(spread_out != 0)
	{
		*spread_out = tmp[APP_ZERO_FRAMES - 1] - tmp[0];
	}
	return tmp[APP_ZERO_FRAMES / 2];
#endif
}

/* 收集一帧 ΔT
 *
 * 窗口是环形的、滑动的：满 20 帧后每来一帧就把最老的一帧挤出去再判一次。
 * 这样"水一直没停"不会把标定卡死——只要连续 5 秒（20 帧）稳定下来就会自动应用。
 *
 * 判定顺序：
 *   1. 中位数必须在合理范围内      —— 防上电时管里有水在流
 *   2. 窗口极差必须足够小          —— 防通道跳周期、防"取单帧当零点"
 * 两条都过才写进流量模块。 */
static void app_zero_push(int32_t dtof_ps)
{
	int32_t zero_ps;
	int32_t spread_ps;

#if FLOW_USE_PHASE_MOD
	/* 相位法下零点存的是"余数"，和 Flow_Update 里的算法同一个域 */
	dtof_ps = Flow_WrapPhase(dtof_ps);
#endif

	s_zero_buf[s_zero_pos] = dtof_ps;
	s_zero_pos++;
	if(s_zero_pos >= APP_ZERO_FRAMES)
	{
		s_zero_pos = 0;
	}
	if(s_zero_n < APP_ZERO_FRAMES)
	{
		s_zero_n++;
	}
	if(s_zero_n < APP_ZERO_FRAMES)
	{
		return;                         /* 窗口还没填满，先攒着 */
	}

	zero_ps = app_zero_median(&spread_ps);

	/* 1) 绝对范围：上电时管里有水在流，或者通道异常 */
	if(zero_ps > APP_ZERO_LIMIT_PS || zero_ps < -APP_ZERO_LIMIT_PS)
	{
		printf("SONAR_ZERO,applied=0,reason=out_of_range,zero_ps=%d\r\n", (int)zero_ps);
		zero_ps = 0;
	}
	/* 2) 稳定性：极差太大。最常见的原因是某个通道锁到了相邻声周期上，
	 *    这时的"零点"会把后面所有流量整体带偏（实测能偏出 1.4 m³/h）。 */
	else if(spread_ps > APP_ZERO_SPREAD_PS)
	{
		s_zero_log++;
		if((s_zero_log % 20u) == 1u)
		{
			printf("SONAR_ZERO,pending,reason=unstable,zero_ps=%d,spread_ps=%d\r\n",
					(int)zero_ps, (int)spread_ps);
		}
		return;                         /* 不应用，等窗口滑过去 */
	}
	else
	{
		printf("SONAR_ZERO,applied=1,zero_ps=%d,spread_ps=%d\r\n",
				(int)zero_ps, (int)spread_ps);
	}

	Flow_SetZero(zero_ps);
	s_zero_done = 1;
	s_last_seq  = s_seq;
}

/* ==================================================================
 * 一帧有效数据的处理
 * ================================================================== */
static void app_on_sample(void)
{
	FlowInput in;
	FlowResult flow;
	uint32_t   dt_ms;
	uint32_t   gap;

	s_seq++;

	printf("SONAR_DATA,%u,%d,%u,%u\r\n",
			(unsigned)s_seq,
			(int)s_sample.dtof_ps,
			(unsigned)s_sample.tf_ps,
			(unsigned)s_sample.tr_ps);

#if APP_REPORT_LEGACY_TOF
	printf("tof_f =%u , tof_b =%u\r\n",
			(unsigned)s_sample.tf_ps, (unsigned)s_sample.tr_ps);
#endif

	if(s_zero_done == 0)
	{
		app_zero_push(s_sample.dtof_ps);
		printf("SONAR_FLOW,%u,2,0,0,0,0\r\n", (unsigned)s_seq);
	}
	else
	{
		/* ③ 时间间隔：正常一帧一个 APP_FRAME_MS */
		gap = 1;
		if((s_last_seq != 0) && (s_seq > s_last_seq) && ((s_seq - s_last_seq) < 240))
		{
			gap = s_seq - s_last_seq;
		}
		dt_ms = gap * APP_FRAME_MS;
		s_last_seq = s_seq;

		/* ④ 算流量 */
		in.tf_ps   = s_sample.tf_ps;
		in.tr_ps   = s_sample.tr_ps;
		in.dtof_ps = s_sample.dtof_ps;

#if APP_REPORT_FLOW
		/* SONAR_FLOW,<序号>,<1 有效/0 剔除>,<ΔT ps>,<v mm/s>,<q mL/s>,<累积 mL> */
		if(Flow_Update(&in, dt_ms) != 0)
		{
			Flow_GetResult(&flow);
			printf("SONAR_FLOW,%u,1,%d,%d,%d,%u\r\n",
					(unsigned)s_seq,
					(int)flow.dtof_ps,
					(int)flow.velocity_mms,
					(int)flow.flow_mls,
					(unsigned)flow.total_ml);
		}
		else
		{
			printf("SONAR_FLOW,%u,0,0,0,0,0\r\n", (unsigned)s_seq);
		}
#else
		(void)Flow_Update(&in, dt_ms);
#endif
	}

	/* ⑤ 段码屏：左 3 位 Tf、右 3 位 Tr（单位 0.1 µs） */
#if APP_LCD_SHOW_TOF
	Screen_BothTofPage(s_sample.tf_ps, s_sample.tr_ps);
#endif
}

void App_Init(void)
{
	/* 流量模块初始化 */
	Flow_Init();

	s_seq        = 0;
	s_last_seq   = 0;
	s_zero_n     = 0;
	s_zero_pos   = 0;
	s_zero_log   = 0;
	s_zero_done  = 0;
	s_sample.tf_ps   = 0;
	s_sample.tr_ps   = 0;
	s_sample.dtof_ps = 0;
	s_sample.valid   = 0;

	app_print_boot_log();
}

void App_Task(void)
{
	uint32_t ret = Measure_Poll(&s_sample);

	switch(ret)
	{
	case MEASURE_OK:
		app_on_sample();
		break;

	case MEASURE_REJECT:
		/* 时间超出 10~500 µs：空管、丢波、换能器异常。*/
		printf("SONAR_REJECT,%u,%u\r\n",
				(unsigned)s_sample.tf_ps, (unsigned)s_sample.tr_ps);
		break;

	case MEASURE_PTR_ERR:
		printf("SONAR_PTR_ERR\r\n");
		break;

	case MEASURE_CAL_ERR:
		printf("SONAR_TDCCAL_ERR\r\n");
		break;

	default:
		break;
	}
}
