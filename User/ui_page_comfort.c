#include "ui_page_comfort.h"
#include "ui_framework.h"
#include "ui_theme.h"
#include "vehicle_state.h"
#include "buzzer.h"
#include "key.h"
#include <stdio.h>

static lv_obj_t *lbl_seat;
static lv_obj_t *btn_seat_minus;
static lv_obj_t *btn_seat_plus;
static lv_obj_t *btn_light;
static lv_obj_t *area_seat;

static void comfort_apply(uint8_t changed){
	if(changed){
		Vehicle_State_Send_AC();
	}else{
		BUZZER_Beep(120);
	}
}

//座椅加热区：短点加一档，长按减一档，0 与 3 到边界只响提示音
static void seat_area_event(lv_event_t *e){
	lv_event_code_t code = lv_event_get_code(e);

	if(code == LV_EVENT_SHORT_CLICKED){
		comfort_apply(Vehicle_State_Seat_Bump(1));
	}else if(code == LV_EVENT_LONG_PRESSED){
		comfort_apply(Vehicle_State_Seat_Bump(-1));
	}
}

static void seat_minus_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		comfort_apply(Vehicle_State_Seat_Bump(-1));
	}
}

static void seat_plus_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		comfort_apply(Vehicle_State_Seat_Bump(1));
	}
}

//阅读灯：状态位与板上 LED1 一起变，再发一帧确认
static void light_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		Vehicle_State_ReadingLight_Toggle();
		Vehicle_State_Send_AC();
	}
}

//按键：焦点在座椅相关控件上时 SW4 短按加、长按减；阅读灯交给框架点击
static uint8_t comfort_key(uint8_t key_id,uint8_t event){
	lv_obj_t *focused = lv_group_get_focused(UI_Framework_Group(UI_PAGE_COMFORT));
	uint8_t on_seat = (uint8_t)((focused == area_seat) ||
		(focused == btn_seat_minus) || (focused == btn_seat_plus));

	if((key_id != KEY_ID_SW4) || (on_seat == 0)){
		return 0;
	}
	if(event == KEY_EVENT_SHORT){
		comfort_apply(Vehicle_State_Seat_Bump(1));
		return 1;
	}
	if(event == KEY_EVENT_LONG){
		comfort_apply(Vehicle_State_Seat_Bump(-1));
		return 1;
	}
	return 0;
}

void UI_Page_Comfort_Create(void){
	lv_obj_t *page = UI_Framework_Content(UI_PAGE_COMFORT);
	lv_obj_t *card_l = UI_Theme_Panel(page,8,4,232,180);
	lv_obj_t *card_r = UI_Theme_Panel(page,248,4,224,180);

	UI_Theme_Label(card_l,"座椅加热",14,8,UI_COLOR_MUTED);
	lbl_seat = UI_Theme_Big(card_l,"0",104,48,UI_COLOR_TEXT);
	UI_Theme_Label(card_l,"0-3",150,8,UI_COLOR_MUTED);
	btn_seat_minus = UI_Theme_Button(card_l,28,116,84,44,"-");
	btn_seat_plus = UI_Theme_Button(card_l,120,116,84,44,"+");

	UI_Theme_Label(card_r,"阅读灯",12,8,UI_COLOR_MUTED);
	btn_light = UI_Theme_Button(card_r,12,48,200,64,"关");
	UI_Theme_Label(card_r,"LED1",12,128,UI_COLOR_MUTED);

	//焦点区只包住大数字，上下都不压标题和按钮
	area_seat = UI_Theme_Focus_Area(card_l,12,44,208,52);
	lv_obj_add_event_cb(area_seat,seat_area_event,LV_EVENT_SHORT_CLICKED,0);
	lv_obj_add_event_cb(area_seat,seat_area_event,LV_EVENT_LONG_PRESSED,0);
	lv_obj_add_event_cb(btn_seat_minus,seat_minus_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_seat_plus,seat_plus_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_light,light_event,LV_EVENT_CLICKED,0);

	UI_Framework_Add_Focus(UI_PAGE_COMFORT,area_seat);
	UI_Framework_Add_Focus(UI_PAGE_COMFORT,btn_seat_minus);
	UI_Framework_Add_Focus(UI_PAGE_COMFORT,btn_seat_plus);
	UI_Framework_Add_Focus(UI_PAGE_COMFORT,btn_light);
	UI_Framework_Set_Default_Focus(UI_PAGE_COMFORT,area_seat);
	UI_Framework_Bind_Keys(UI_PAGE_COMFORT,comfort_key);

	UI_Page_Comfort_Refresh();
}

void UI_Page_Comfort_Refresh(void){
	const vehicle_state_struct *v = Vehicle_State_Get();
	uint8_t light = v->last_ac.flags.reading_light;

	UI_Theme_Set_Text_Fmt(lbl_seat,"%u",(unsigned)v->last_ac.flags.seat_heat);
	UI_Theme_Set_Button_Text(btn_light,light ? "开" : "关");
	UI_Theme_Set_Button_Active(btn_light,light);
}
