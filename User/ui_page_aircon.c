#include "ui_page_aircon.h"
#include "ui_framework.h"
#include "ui_theme.h"
#include "vehicle_state.h"
#include "buzzer.h"
#include "key.h"
#include <stdio.h>

static lv_obj_t *lbl_target;
static lv_obj_t *lbl_real;
static lv_obj_t *lbl_ack;
static lv_obj_t *lbl_fan;
static lv_obj_t *btn_fan_minus;
static lv_obj_t *btn_fan_plus;
static lv_obj_t *btn_mode;
static lv_obj_t *btn_ac;
static lv_obj_t *btn_recirc;
static lv_obj_t *area_temp;

//便宜动作：状态变了才发 0x201，没变（到边界）只响一声提示
static void aircon_apply(uint8_t changed){
	if(changed){
		Vehicle_State_Send_AC();
	}else{
		BUZZER_Beep(120);
	}
}

//触摸目标温度区：短点 +0.5℃，长按 -0.5℃
static void temp_area_event(lv_event_t *e){
	lv_event_code_t code = lv_event_get_code(e);

	if(code == LV_EVENT_SHORT_CLICKED){
		aircon_apply(Vehicle_State_Temp_Bump(1));
	}else if(code == LV_EVENT_LONG_PRESSED){
		aircon_apply(Vehicle_State_Temp_Bump(-1));
	}
}

static void fan_minus_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		aircon_apply(Vehicle_State_Fan_Bump(-1));
	}
}

static void fan_plus_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		aircon_apply(Vehicle_State_Fan_Bump(1));
	}
}

static void mode_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		aircon_apply(Vehicle_State_Blow_Next());
	}
}

static void ac_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		aircon_apply(Vehicle_State_Cooling_Toggle());
	}
}

static void recirc_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		aircon_apply(Vehicle_State_Recirc_Toggle());
	}
}

//按键：SW4 短按加、长按减；焦点在按钮上时短按交给框架点击
static uint8_t aircon_key(uint8_t key_id,uint8_t event){
	lv_obj_t *focused = lv_group_get_focused(UI_Framework_Group(UI_PAGE_AIRCON));
	uint8_t on_value = (uint8_t)((focused == area_temp) ||
		(focused == btn_fan_minus) || (focused == btn_fan_plus));

	if(key_id != KEY_ID_SW4){
		return 0;
	}
	if(event == KEY_EVENT_SHORT){
		if(on_value == 0){
			return 0;
		}
		if(focused == area_temp){
			aircon_apply(Vehicle_State_Temp_Bump(1));
		}else{
			aircon_apply(Vehicle_State_Fan_Bump(1));
		}
		return 1;
	}
	if(event == KEY_EVENT_LONG){
		if(focused == area_temp){
			aircon_apply(Vehicle_State_Temp_Bump(-1));
		}else if(on_value != 0){
			aircon_apply(Vehicle_State_Fan_Bump(-1));
		}
		return 1;
	}
	return 0;
}

void UI_Page_Aircon_Create(void){
	lv_obj_t *page = UI_Framework_Content(UI_PAGE_AIRCON);
	lv_obj_t *card_l = UI_Theme_Panel(page,8,4,232,180);
	lv_obj_t *card_r = UI_Theme_Panel(page,248,4,224,180);

	UI_Theme_Label(card_l,"目标",12,8,UI_COLOR_MUTED);
	lbl_target = UI_Theme_Big(card_l,"24.0℃",62,0,UI_COLOR_TEXT);
	UI_Theme_Label(card_l,"实温",12,56,UI_COLOR_MUTED);
	lbl_real = UI_Theme_Big(card_l,"--.-℃",62,48,UI_COLOR_TEXT);
	lbl_ack = UI_Theme_Label(card_l,"就绪",12,104,UI_COLOR_MUTED);

	UI_Theme_Label(card_l,"风量",12,144,UI_COLOR_MUTED);
	btn_fan_minus = UI_Theme_Button(card_l,64,136,40,36,"-");
	lbl_fan = UI_Theme_Label(card_l,"3/7",112,144,UI_COLOR_TEXT);
	btn_fan_plus = UI_Theme_Button(card_l,152,136,40,36,"+");

	UI_Theme_Label(card_r,"出风",12,8,UI_COLOR_MUTED);
	btn_mode = UI_Theme_Button(card_r,12,32,200,44,"吹面");
	btn_ac = UI_Theme_Button(card_r,12,84,200,38,"制冷 开");
	btn_recirc = UI_Theme_Button(card_r,12,128,200,38,"内循环 关");

	//触摸：目标温度大数字区（盖在数字上，透明）
	area_temp = UI_Theme_Focus_Area(card_l,8,0,216,100);
	lv_obj_add_event_cb(area_temp,temp_area_event,LV_EVENT_SHORT_CLICKED,0);
	lv_obj_add_event_cb(area_temp,temp_area_event,LV_EVENT_LONG_PRESSED,0);

	lv_obj_add_event_cb(btn_fan_minus,fan_minus_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_fan_plus,fan_plus_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_mode,mode_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_ac,ac_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_recirc,recirc_event,LV_EVENT_CLICKED,0);

	UI_Framework_Add_Focus(UI_PAGE_AIRCON,area_temp);
	UI_Framework_Add_Focus(UI_PAGE_AIRCON,btn_fan_minus);
	UI_Framework_Add_Focus(UI_PAGE_AIRCON,btn_fan_plus);
	UI_Framework_Add_Focus(UI_PAGE_AIRCON,btn_mode);
	UI_Framework_Add_Focus(UI_PAGE_AIRCON,btn_ac);
	UI_Framework_Add_Focus(UI_PAGE_AIRCON,btn_recirc);
	UI_Framework_Set_Default_Focus(UI_PAGE_AIRCON,area_temp);
	UI_Framework_Bind_Keys(UI_PAGE_AIRCON,aircon_key);

	UI_Page_Aircon_Refresh();
}

//刷新：目标/实温/风量/出风/开关/确认状态
void UI_Page_Aircon_Refresh(void){
	const vehicle_state_struct *v = Vehicle_State_Get();
	const can_ac_control_struct *ac = &v->last_ac;
	static const char *mode_text[CAN_BLOW_MAX + 1] = {"吹面","吹脚","除霜"};
	uint32_t ack_color = UI_COLOR_MUTED;
	const char *ack_text = "就绪";

	UI_Theme_Set_Text_Fmt(lbl_target,"%u.%u℃",
		(unsigned)(ac->target_temp_x2 / 2U),(unsigned)((ac->target_temp_x2 % 2U) * 5U));

	if(v->body_valid){
		int16_t real_x2 = CAN_Proto_RealTemp_To_X2(v->body.real_temp_raw);
		UI_Theme_Set_Text_Fmt(lbl_real,"%u.%u℃",
			(unsigned)(real_x2 / 2),(unsigned)((real_x2 % 2) * 5));
	}else{
		UI_Theme_Set_Text(lbl_real,"--.-℃");
	}

	UI_Theme_Set_Text_Fmt(lbl_fan,"%u/%u",(unsigned)ac->fan_speed,(unsigned)CAN_FAN_MAX);
	UI_Theme_Set_Button_Text(btn_mode,mode_text[ac->flags.blow_mode & CAN_FLAG_BLOW_MASK]);

	UI_Theme_Set_Button_Text(btn_ac,ac->flags.cooling ? "制冷 开" : "制冷 关");
	UI_Theme_Set_Button_Active(btn_ac,ac->flags.cooling);
	UI_Theme_Set_Button_Text(btn_recirc,ac->flags.recirculate ? "内循环 开" : "内循环 关");
	UI_Theme_Set_Button_Active(btn_recirc,ac->flags.recirculate);

	switch(v->ack_state){
		case VEHICLE_ACK_WAIT:
			ack_text = "待确认";
			ack_color = UI_COLOR_WARN;
			break;
		case VEHICLE_ACK_CONFIRMED:
			ack_text = "已确认";
			ack_color = UI_COLOR_OK;
			break;
		case VEHICLE_ACK_TIMEOUT:
			ack_text = "超时";
			ack_color = UI_COLOR_DANGER;
			break;
		case VEHICLE_ACK_SEND_FAIL:
			ack_text = "发送失败";
			ack_color = UI_COLOR_DANGER;
			break;
		default:
			break;
	}
	UI_Theme_Set_Text(lbl_ack,ack_text);
	lv_obj_set_style_text_color(lbl_ack,lv_color_hex(ack_color),0);
}
