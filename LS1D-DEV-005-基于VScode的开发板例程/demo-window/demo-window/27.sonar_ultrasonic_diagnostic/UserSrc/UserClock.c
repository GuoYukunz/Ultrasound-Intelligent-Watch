/*
 * UserClock.c
 *
 *  Created on: 2021年9月26日
 *      Author: lixin
 */

#include "UserClock.h"

ErrorStatus SystemClock(void)
{
	CLOCK_InitTypeDef CLOCK_InitStruct = {0};

	CLOCK_StructInit(&CLOCK_InitStruct);
	return CLOCK_Init(&CLOCK_InitStruct);
}


