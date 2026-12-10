#ifndef _LED_H_
#define _LED_H_

#include "gd32h7xx.h"

#define LED_ID_1	1	//PD11£¬ºì£¬TIMER40_CH1 PWM µ÷¹â
#define LED_ID_2	2	//PF7
#define LED_ID_3	3	//PD4

void LED_Config(void);
void LED_Set(uint8_t id,uint8_t on);

#endif
