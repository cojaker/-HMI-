#include "ui_page_vehicle.h"
#include "ui_framework.h"
#include "ui_theme.h"
#include "vehicle_state.h"
#include "can_protocol.h"
#include "buzzer.h"
#include "key.h"
#include <stdio.h>

static lv_obj_t *lbl_speed;
static lv_obj_t *lbl_rpm;
static lv_obj_t *lbl_frames;
static lv_obj_t *lbl_frames2;
static lv_obj_t *lbl_tx;
static lv_obj_t *lbl_can;
static lv_obj_t *btn_up;
static lv_obj_t *btn_down;

//驾驶命令：1 加速、2 减速；发送失败只响提示音
static void vehicle_send_cmd(uint8_t cmd){
	if(Vehicle_State_Send_DriveCmd(cmd) != 0){
		BUZZER_Beep(120);
	}
}

static void up_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		vehicle_send_cmd(1);
	}
}

static void down_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		vehicle_send_cmd(2);
	}
}

//按键：SW4 短按加速、长按减速，本页直接消费掉
static uint8_t vehicle_key(uint8_t key_id,uint8_t event){
	if(key_id != KEY_ID_SW4){
		return 0;
	}
	if(event == KEY_EVENT_SHORT){
		vehicle_send_cmd(1);
		return 1;
	}
	if(event == KEY_EVENT_LONG){
		vehicle_send_cmd(2);
		return 1;
	}
	return 0;
}

void UI_Page_Vehicle_Create(void){
	lv_obj_t *page = UI_Framework_Content(UI_PAGE_VEHICLE);
	lv_obj_t *card_top = UI_Theme_Panel(page,8,4,464,86);
	lv_obj_t *card_bottom = UI_Theme_Panel(page,8,94,464,90);

	UI_Theme_Label(card_top,"车速",16,10,UI_COLOR_MUTED);
	lbl_speed = UI_Theme_Big(card_top,"0.0",84,0,UI_COLOR_TEXT);
	UI_Theme_Label(card_top,"km/h",192,34,UI_COLOR_MUTED);

	UI_Theme_Label(card_top,"转速",252,10,UI_COLOR_MUTED);
	lbl_rpm = UI_Theme_Big(card_top,"0",310,0,UI_COLOR_TEXT);
	UI_Theme_Label(card_top,"rpm",408,34,UI_COLOR_MUTED);

	lbl_frames = UI_Theme_Label(card_bottom,"状态帧 0",16,8,UI_COLOR_MUTED);
	lbl_frames2 = UI_Theme_Label(card_bottom,"速度帧 0",140,8,UI_COLOR_MUTED);
	lbl_tx = UI_Theme_Label(card_bottom,"TX 0/0/0",16,44,UI_COLOR_MUTED);
	lbl_can = UI_Theme_Label(card_bottom,"CAN 等待",250,8,UI_COLOR_WARN);

	btn_up = UI_Theme_Button(card_bottom,250,42,96,40,"加速");
	btn_down = UI_Theme_Button(card_bottom,354,42,96,40,"减速");

	lv_obj_add_event_cb(btn_up,up_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_down,down_event,LV_EVENT_CLICKED,0);

	UI_Framework_Add_Focus(UI_PAGE_VEHICLE,btn_up);
	UI_Framework_Add_Focus(UI_PAGE_VEHICLE,btn_down);
	UI_Framework_Set_Default_Focus(UI_PAGE_VEHICLE,btn_up);
	UI_Framework_Bind_Keys(UI_PAGE_VEHICLE,vehicle_key);

	UI_Page_Vehicle_Refresh();
}

//刷新：车速、转速、两路帧计数、链路状态
void UI_Page_Vehicle_Refresh(void){
	const vehicle_state_struct *v = Vehicle_State_Get();
	uint32_t can_color = UI_COLOR_WARN;

	if(v->drive_valid){
		UI_Theme_Set_Text_Fmt(lbl_speed,"%u.%u",
			(unsigned)(v->drive.speed_x100 / 100U),(unsigned)((v->drive.speed_x100 % 100U) / 10U));
		UI_Theme_Set_Text_Fmt(lbl_rpm,"%u",(unsigned)v->drive.rpm);
	}else{
		UI_Theme_Set_Text(lbl_speed,"--.-");
		UI_Theme_Set_Text(lbl_rpm,"--");
	}

	UI_Theme_Set_Text_Fmt(lbl_frames,"状态帧 %u",(unsigned)v->body_rx_count);
	UI_Theme_Set_Text_Fmt(lbl_frames2,"速度帧 %u",(unsigned)v->drive_rx_count);
	UI_Theme_Set_Text_Fmt(lbl_tx,"TX %u/%u/%u",(unsigned)v->ac_send_ok_count,
		(unsigned)v->ac_send_fail_count,(unsigned)v->ac_retry_ok_count);

	if(v->can_bus_off){
		UI_Theme_Set_Text_Fmt(lbl_can,"总线关闭 %u/%u",
			(unsigned)v->can_tec,(unsigned)v->can_rec);
		can_color = UI_COLOR_DANGER;
	}else if(v->can_error_passive){
		UI_Theme_Set_Text_Fmt(lbl_can,"错误被动 %u/%u",
			(unsigned)v->can_tec,(unsigned)v->can_rec);
		can_color = UI_COLOR_WARN;
	}else if(v->can_timeout){
		UI_Theme_Set_Text(lbl_can,"CAN 超时");
		can_color = UI_COLOR_DANGER;
	}else if(v->can_connected){
		UI_Theme_Set_Text(lbl_can,"CAN 正常");
		can_color = UI_COLOR_OK;
	}else{
		UI_Theme_Set_Text(lbl_can,"CAN 等待");
	}
	UI_Theme_Set_Text_Color(lbl_can,can_color);
}
