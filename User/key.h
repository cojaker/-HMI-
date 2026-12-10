#ifndef _KEY_H_
#define _KEY_H_

#include "gd32h7xx.h"

#define KEY_ID_SW3	0	//PA0
#define KEY_ID_SW4	1	//PD7

#define KEY_EVENT_SHORT		1	//短按：抬起时不足 1s
#define KEY_EVENT_LONG		2	//长按：按住满 1s 立即产生
#define KEY_EVENT_RELEASE	3	//抬起：每次松开都产生

void KEY_Config(void);
void KEY_Scan_10ms(void);
uint8_t KEY_Event_Get(uint8_t *id,uint8_t *event);

#endif
