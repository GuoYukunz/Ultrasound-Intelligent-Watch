#ifndef USERINC_SONAR_DIAG_H_
#define USERINC_SONAR_DIAG_H_

#include "ls1d_std_measure.h"

/* 只初始化底层声纳测量；调用前完成 SystemClock/GPIO/UART */
void SonarDiag_Init(ErrorStatus clock_status);

/* 主循环中反复调用；每完成一组测量输出原始 hit */
void SonarDiag_Task(void);

/* 由 ResValid_IRQHandler 调用，必须保持 ISR 极短 */
void SonarDiag_NotifyResult(void);

#endif
