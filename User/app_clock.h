#ifndef _APP_CLOCK_H_
#define _APP_CLOCK_H_

#include "gd32h7xx.h"

//软件时钟：上电从 12:00:00 开始走，设置页可改，Day4 落 Flash
void APP_Clock_Init(void);
uint32_t APP_Clock_Get_Sec(void);
void APP_Clock_Set_Sec(uint32_t sec_of_day);
void APP_Clock_Add_Hour(int8_t delta);
void APP_Clock_Add_Minute(int8_t delta);
void APP_Clock_Format(char *buf,uint8_t size);

#endif
