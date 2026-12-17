#include "ui_page_settings.h"
#include "ui_framework.h"
#include "ui_theme.h"
#include "app_clock.h"
#include "app_log.h"
#include "app_settings.h"
#include "app_store.h"
#include "diag_port.h"
#include "sys_monitor.h"
#include "vehicle_state.h"
#include <stdio.h>

#define APP_VERSION_TEXT	DIAG_VERSION_TEXT
#define APP_CLOCK_DEFAULT_SEC	(12U * 3600U)

//设置页三视图：常规 / 诊断 / 时间，同位置切换显示
static lv_obj_t *card_normal;
static lv_obj_t *card_diag;
static lv_obj_t *card_time;

static lv_obj_t *lbl_time;
static lv_obj_t *lbl_version;
static lv_obj_t *lbl_save;
static lv_obj_t *btn_backlight;
static lv_obj_t *btn_beep;
static lv_obj_t *btn_reset;
static lv_obj_t *btn_view_diag;
static lv_obj_t *btn_view_time;

static lv_obj_t *btn_diag_back;
static lv_obj_t *btn_time_back;
static lv_obj_t *lbl_d0;
static lv_obj_t *lbl_d1;
static lv_obj_t *lbl_d2;
static lv_obj_t *lbl_d3;
static lv_obj_t *lbl_d4;
static lv_obj_t *lbl_d5;
static lv_obj_t *lbl_d6;

//三视图切换：只显示目标卡片，焦点交回目标视图的首个按钮
static void View_Show(lv_obj_t *card,lv_obj_t *focus){
	lv_obj_add_flag(card_normal,LV_OBJ_FLAG_HIDDEN);
	lv_obj_add_flag(card_diag,LV_OBJ_FLAG_HIDDEN);
	lv_obj_add_flag(card_time,LV_OBJ_FLAG_HIDDEN);
	lv_obj_remove_flag(card,LV_OBJ_FLAG_HIDDEN);
	if(focus != 0){
		lv_group_focus_obj(focus);
	}
	UI_Page_Settings_Refresh();
}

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

static void enter_diag_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		View_Show(card_diag,btn_diag_back);
	}
}

static void enter_time_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		View_Show(card_time,btn_time_back);
	}
}

static void back_normal_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		View_Show(card_normal,btn_view_diag);
	}
}

void UI_Page_Settings_Create(void){
	lv_obj_t *page = UI_Framework_Content(UI_PAGE_SETTINGS);
	lv_obj_t *btn_hour_minus;
	lv_obj_t *btn_hour_plus;
	lv_obj_t *btn_minute_minus;
	lv_obj_t *btn_minute_plus;

	//---- 常规视图 ----
	card_normal = UI_Theme_Panel(page,8,4,464,180);

	UI_Theme_Label(card_normal,"版本",16,6,UI_COLOR_MUTED);
	lbl_version = UI_Theme_Label(card_normal,APP_VERSION_TEXT,80,6,UI_COLOR_TEXT);
	lbl_save = UI_Theme_Label(card_normal,"已保存",200,6,UI_COLOR_OK);

	UI_Theme_Label(card_normal,"背光",16,46,UI_COLOR_MUTED);
	btn_backlight = UI_Theme_Button(card_normal,292,44,156,32,"开");

	UI_Theme_Label(card_normal,"按键音",16,88,UI_COLOR_MUTED);
	btn_beep = UI_Theme_Button(card_normal,292,86,156,32,"开");

	btn_view_diag = UI_Theme_Button(card_normal,16,130,110,36,"诊断");
	btn_view_time = UI_Theme_Button(card_normal,136,130,110,36,"时间");
	btn_reset = UI_Theme_Button(card_normal,256,130,192,36,"恢复默认");

	lv_obj_add_event_cb(btn_backlight,backlight_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_beep,beep_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_reset,reset_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_view_diag,enter_diag_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_view_time,enter_time_event,LV_EVENT_CLICKED,0);

	//---- 时间视图 ----
	card_time = UI_Theme_Panel(page,8,4,464,180);
	lv_obj_add_flag(card_time,LV_OBJ_FLAG_HIDDEN);

	UI_Theme_Label(card_time,"时间",16,6,UI_COLOR_MUTED);
	lbl_time = UI_Theme_Label(card_time,"12:00:00",72,6,UI_COLOR_TEXT);
	btn_time_back = UI_Theme_Button(card_time,320,2,128,32,"返回");

	UI_Theme_Label(card_time,"时",16,84,UI_COLOR_MUTED);
	btn_hour_minus = UI_Theme_Button(card_time,16,116,100,48,"时-");
	btn_hour_plus = UI_Theme_Button(card_time,126,116,100,48,"时+");
	UI_Theme_Label(card_time,"分",250,84,UI_COLOR_MUTED);
	btn_minute_minus = UI_Theme_Button(card_time,238,116,100,48,"分-");
	btn_minute_plus = UI_Theme_Button(card_time,348,116,100,48,"分+");

	lv_obj_add_event_cb(btn_time_back,back_normal_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_hour_minus,hour_minus_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_hour_plus,hour_plus_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_minute_minus,minute_minus_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_minute_plus,minute_plus_event,LV_EVENT_CLICKED,0);

	//---- 诊断视图 ----
	card_diag = UI_Theme_Panel(page,8,4,464,180);
	lv_obj_add_flag(card_diag,LV_OBJ_FLAG_HIDDEN);

	btn_diag_back = UI_Theme_Button(card_diag,320,2,128,32,"返回");
	lv_obj_add_event_cb(btn_diag_back,back_normal_event,LV_EVENT_CLICKED,0);

	lbl_d0 = UI_Theme_Label(card_diag,"版本 V1.0.5",16,2,UI_COLOR_TEXT);
	lbl_d1 = UI_Theme_Label(card_diag,"运行 0s",232,2,UI_COLOR_MUTED);
	lbl_d2 = UI_Theme_Label(card_diag,"CAN 等待",16,30,UI_COLOR_MUTED);
	lbl_d3 = UI_Theme_Label(card_diag,"收 0 发 0",232,30,UI_COLOR_MUTED);
	lbl_d4 = UI_Theme_Label(card_diag,"循环最大 0us",16,58,UI_COLOR_MUTED);
	lbl_d5 = UI_Theme_Label(card_diag,"栈 0B 堆 0% tick 0",16,86,UI_COLOR_MUTED);
	lbl_d6 = UI_Theme_Label(card_diag,"存 0 A 诊 0",16,114,UI_COLOR_MUTED);

	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_backlight);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_beep);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_view_diag);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_view_time);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_reset);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_time_back);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_hour_minus);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_hour_plus);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_minute_minus);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_minute_plus);
	UI_Framework_Add_Focus(UI_PAGE_SETTINGS,btn_diag_back);
	UI_Framework_Set_Default_Focus(UI_PAGE_SETTINGS,btn_backlight);

	UI_Page_Settings_Refresh();
}

//顶栏状态文字：与车辆页保持同一套优先级
static const char *Diag_Can_Text(const vehicle_state_struct *v){
	if(v->can_bus_off){
		return "总线关闭";
	}
	if(v->can_error_passive){
		return "错误被动";
	}
	if(v->can_timeout){
		return "超时";
	}
	if(v->can_connected){
		return "正常";
	}
	return "等待";
}

void UI_Page_Settings_Refresh(void){
	const app_settings_struct *cfg = APP_Settings_Get();
	const vehicle_state_struct *v = Vehicle_State_Get();
	const app_log_item_struct *last;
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

	//诊断视图每 100ms 刷新一次，卡死前最后一帧的值就是现场
	UI_Theme_Set_Text_Fmt(lbl_d0,"版本 %s",APP_VERSION_TEXT);
	UI_Theme_Set_Text_Fmt(lbl_d1,"运行 %us",MON_Uptime_S());
	UI_Theme_Set_Text_Fmt(lbl_d2,"CAN %s",Diag_Can_Text(v));
	UI_Theme_Set_Text_Color(lbl_d2,v->can_bus_off ? UI_COLOR_DANGER :
		(v->can_timeout || v->can_error_passive) ? UI_COLOR_WARN : UI_COLOR_OK);
	UI_Theme_Set_Text_Fmt(lbl_d3,"收 %u 发 %u",v->body_rx_count + v->drive_rx_count,v->ac_send_ok_count);
	UI_Theme_Set_Text_Fmt(lbl_d4,"循环最大 %uus",MON_Loop_Max_Us());
	UI_Theme_Set_Text_Fmt(lbl_d5,"栈%uB 堆%u%% tick%u",MON_Stack_Free(),MON_Lvgl_Heap_Pct(),MON_Tick_Stall_Count());

	last = APP_Log_At(0);
	if(last != 0){
		UI_Theme_Set_Text_Fmt(lbl_d6,"存%u%c 诊%u 志 %s",
			APP_Store_Get()->seq,APP_Store_Active_Page(),
			DIAG_Rx_Count(),APP_Log_Code_Text(last->code));
	}else{
		UI_Theme_Set_Text_Fmt(lbl_d6,"存%u%c 诊%u 志 无",
			APP_Store_Get()->seq,APP_Store_Active_Page(),DIAG_Rx_Count());
	}
}
