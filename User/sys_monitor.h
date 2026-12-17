#ifndef _SYS_MONITOR_H_
#define _SYS_MONITOR_H_

#include "gd32h7xx.h"

//系统监控：DWT 独立毫秒时钟、tick 停滞检测、主循环最大耗时、栈水印、喂狗判据
void MON_Init(void);
void MON_Watchdog_Start(void);
void MON_Reset_Loop(void);
void MON_Poll(void);
uint8_t MON_Healthy(void);
void MON_Watchdog_Service(void);

uint32_t MON_Ms(void);
uint32_t MON_Uptime_S(void);
uint32_t MON_Loop_Last_Us(void);
uint32_t MON_Loop_Max_Us(void);
uint16_t MON_Stack_Free(void);
uint8_t MON_Tick_Stall_Count(void);
uint8_t MON_Lvgl_Heap_Pct(void);
uint32_t MON_Lvgl_Heap_Free(void);

#endif
