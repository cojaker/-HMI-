#include "app_settings.h"
#include "app_store.h"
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

//直接应用记录里的值：用于上电恢复
void APP_Settings_Apply(uint8_t key_beep,uint8_t backlight){
	settings.key_beep = key_beep ? 1 : 0;
	settings.backlight = backlight ? 1 : 0;
	LCD_Display_BL_ENABLE(settings.backlight);
}

void APP_Settings_Toggle_KeyBeep(void){
	settings.key_beep = settings.key_beep ? 0 : 1;
	APP_Store_Mark_Dirty();
}

//背光只有开/关：关闭后任意按键会由 main 里重新点亮
void APP_Settings_Toggle_Backlight(void){
	settings.backlight = settings.backlight ? 0 : 1;
	LCD_Display_BL_ENABLE(settings.backlight);
	APP_Store_Mark_Dirty();
}

void APP_Settings_Restore_Default(void){
	settings.key_beep = 1;
	settings.backlight = 1;
	LCD_Display_BL_ENABLE(1);
	APP_Store_Mark_Dirty();
}
