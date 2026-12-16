#include "ui_page_settings.h"
#include "ui_framework.h"
#include "ui_theme.h"
#include "app_clock.h"
#include "app_settings.h"
#include "app_store.h"
#include "vehicle_state.h"
#include <stdio.h>

#define APP_VERSION_TEXT	"V1.0.4"
#define APP_CLOCK_DEFAULT_SEC	(12U * 3600U)

static lv_obj_t *lbl_time;
static lv_obj_t *lbl_version;
static lv_obj_t *lbl_save;
static lv_obj_t *btn_backlight;
static lv_obj_t *btn_beep;
static lv_obj_t *btn_reset;

static void backlight_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		APP_Settings_Toggle_Backlight();
		UI_Page_Settings_Refresh();
	}
}

static void beep_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		APP_Settings_Toggle_KeyBeep();
		UI_Page_Settings_Refresh();
	}
}

static void hour_minus_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		APP_Clock_Add_Hour(-1);
	}
}

static void hour_plus_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		APP_Clock_Add_Hour(1);
	}
}

static void minute_minus_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		APP_Clock_Add_Minute(-1);
	}
}

static void minute_plus_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		APP_Clock_Add_Minute(1);
	}
}

//恢复默认：设置、空调参数、时间一起回到上电初值
static void reset_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		APP_Settings_Restore_Default();
		Vehicle_State_Reset_AC();
		Vehicle_State_Send_AC();
		APP_Clock_Set_Sec(APP_CLOCK_DEFAULT_SEC);
		APP_Store_Save_Now();//恢复默认立即落盘，不等 2s 去抖
		UI_Page_Settings_Refresh();
	}
}

void UI_Page_Settings_Create(void){
	lv_obj_t *page = UI_Framework_Content(UI_PAGE_SETTINGS);
	lv_obj_t *card = UI_Theme_Panel(page,8,4,464,180);
	lv_obj_t *btn_hour_minus;
	lv_obj_t *btn_hour_plus;
	lv_obj_t *btn_minute_minus;
	lv_obj_t *btn_minute_plus;

	UI_Theme_Label(card,"版本",16,6,UI_COLOR_MUTED);
	lbl_version = UI_Theme_Label(card,APP_VERSION_TEXT,96,6,UI_COLOR_TEXT);
	lbl_save = UI_Theme_Label(card,"已保存",200,6,UI_COLOR_OK);

	UI_Theme_Label(card,"背光",16,46,UI_COLOR_MUTED);
	btn_backlight = UI_Theme_Button(card,292,44,156,32,"开");

	UI_Theme_Label(card,"按键音",16,88,UI_COLOR_MUTED);
	btn_beep = UI_Theme_Button(card,292,86,156,32,"开");

	UI_Theme_Label(card,"时间",16,130,UI_COLOR_MUTED);
	lbl_time = UI_Theme_Label(card,"12:00:00",72,130,UI_COLOR_TEXT);
	btn_hour_minus = UI_Theme_Button(card,180,128,62,32,"时-");
	btn_hour_plus = UI_Theme_Button(card,246,128,62,32,"时+");
	btn_minute_minus = UI_Theme_Button(card,312,128,62,32,"分-");
	btn_minute_plus = UI_Theme_Button(card,378,128,62,32,"分+");

	btn_reset = UI_Theme_Button(card,320,2,128,32,"恢复默认");

	lv_obj_add_event_cb(btn_backlight,backlight_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_beep,beep_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_hour_minus,hour_minus_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_hour_plus,hour_plus_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_minute_minus,minute_minus_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_minute_plus,minute_plus_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_reset,reset_event,LV_EVENT_CLICKED,0);

	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_backlight);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_beep);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_hour_minus);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_hour_plus);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_minute_minus);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_minute_plus);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_reset);
	UI_Framework_Set_Default_Focus(UI_PAGE_SETTINGS,btn_backlight);

	UI_Page_Settings_Refresh();
}

void UI_Page_Settings_Refresh(void){
	const app_settings_struct *cfg = APP_Settings_Get();
	char buf[12];

	UI_Theme_Set_Button_Text(btn_backlight,cfg->backlight ? "开" : "关");
	UI_Theme_Set_Button_Active(btn_backlight,cfg->backlight);
	UI_Theme_Set_Button_Text(btn_beep,cfg->key_beep ? "开" : "关");
	UI_Theme_Set_Button_Active(btn_beep,cfg->key_beep);

	APP_Clock_Format(buf,sizeof(buf));
	UI_Theme_Set_Text(lbl_time,buf);
	UI_Theme_Set_Text(lbl_version,APP_VERSION_TEXT);

	UI_Theme_Set_Text(lbl_save,APP_Store_Status_Text());
	UI_Theme_Set_Text_Color(lbl_save,APP_Store_Is_Pending() ? UI_COLOR_WARN : UI_COLOR_OK);
}
