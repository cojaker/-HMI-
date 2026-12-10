#ifndef _BUZZER_H_
#define _BUZZER_H_

#include "gd32h7xx.h"

void BUZZER_Config(void);
void BUZZER_On(void);
void BUZZER_Off(void);
void BUZZER_Beep(uint16_t ms);
void BUZZER_Task(void);

#endif
