#ifndef _APP_SETTINGS_H_
#define _APP_SETTINGS_H_

#include "gd32h7xx.h"

//本地设置：按键音、背光（Day3 只有开关两档）
typedef struct{
	uint8_t key_beep;
	uint8_t backlight;
}app_settings_struct;

void APP_Settings_Init(void);
const app_settings_struct *APP_Settings_Get(void);
void APP_Settings_Apply(uint8_t key_beep,uint8_t backlight);
void APP_Settings_Toggle_KeyBeep(void);
void APP_Settings_Toggle_Backlight(void);
void APP_Settings_Restore_Default(void);

#endif
