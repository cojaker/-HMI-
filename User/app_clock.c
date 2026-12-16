#include "app_clock.h"
#include "app_store.h"
#include "systick.h"
#include <stdio.h>

#define APP_CLOCK_BASE_SEC		(12U * 3600U)
#define APP_CLOCK_SEC_PER_DAY	86400U

static uint32_t clock_base_sec;
static uint32_t clock_base_ms;

void APP_Clock_Init(void){
	clock_base_sec = APP_CLOCK_BASE_SEC;
	clock_base_ms = SYSTICK_Get_Ms();
}

//当前时间：秒数在一天内循环
uint32_t APP_Clock_Get_Sec(void){
	uint32_t sec = clock_base_sec + ((SYSTICK_Get_Ms() - clock_base_ms) / 1000U);

	return sec % APP_CLOCK_SEC_PER_DAY;
}

//直接设置时间：以当前毫秒为新的计时起点
void APP_Clock_Set_Sec(uint32_t sec_of_day){
	clock_base_sec = sec_of_day % APP_CLOCK_SEC_PER_DAY;
	clock_base_ms = SYSTICK_Get_Ms();
	APP_Store_Mark_Dirty();
}

//时分调整：先取当前值再整体回写，避免跨零点丢位
void APP_Clock_Add_Hour(int8_t delta){
	uint32_t sec = APP_Clock_Get_Sec();
	int32_t hours = (int32_t)(sec / 3600U) + delta;

	hours = (hours + 24) % 24;
	APP_Clock_Set_Sec((uint32_t)hours * 3600U + (sec % 3600U));
}

void APP_Clock_Add_Minute(int8_t delta){
	uint32_t sec = APP_Clock_Get_Sec();
	int32_t minutes = (int32_t)((sec / 60U) % 60U) + delta;

	minutes = (minutes + 60) % 60;
	APP_Clock_Set_Sec((sec / 3600U) * 3600U + (uint32_t)minutes * 60U + (sec % 60U));
}

void APP_Clock_Format(char *buf,uint8_t size){
	uint32_t sec = APP_Clock_Get_Sec();

	snprintf(buf,size,"%02u:%02u:%02u",
		(unsigned)(sec / 3600U),(unsigned)((sec / 60U) % 60U),(unsigned)(sec % 60U));
}
