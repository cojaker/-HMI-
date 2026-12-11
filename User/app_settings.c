#include "app_settings.h"
#include "bsp_lcd_display.h"

static app_settings_struct settings;

void APP_Settings_Init(void){
	settings.key_beep = 1;
	settings.backlight = 1;
	LCD_Display_BL_ENABLE(1);
}

const app_settings_struct *APP_Settings_Get(void){
	return &settings;
}

void APP_Settings_Toggle_KeyBeep(void){
	settings.key_beep = settings.key_beep ? 0U : 1U;
}

//背光只有开/关：关闭后任意按键会由 main 里重新点亮
void APP_Settings_Toggle_Backlight(void){
	settings.backlight = settings.backlight ? 0U : 1U;
	LCD_Display_BL_ENABLE(settings.backlight);
}

void APP_Settings_Restore_Default(void){
	settings.key_beep = 1;
	settings.backlight = 1;
	LCD_Display_BL_ENABLE(1);
}
