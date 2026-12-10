#ifndef _SYSTICK_H_
#define _SYSTICK_H_

#include "gd32h7xx.h"

#define SYSTICK_TASK_MAX 8	//最大周期任务数

void SYSTICK_Config(void);
void SYSTICK_Task_Add(void (*task)(void),uint16_t period_ms);
void SYSTICK_Task_Run(void);
uint32_t SYSTICK_Get_Ms(void);
void SYSTICK_1ms_Handler(void);

#endif
