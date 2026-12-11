#include "ui_page_alarm.h"
#include "ui_framework.h"
#include "ui_theme.h"
#include "alarm_manager.h"
#include "vehicle_state.h"
#include <stdio.h>
#include <string.h>

//三个视图：当前（未确认）/ 已确认 / 历史
typedef enum{
	ALARM_VIEW_CURRENT = 0,
	ALARM_VIEW_ACKED,
	ALARM_VIEW_HISTORY,
	ALARM_VIEW_COUNT
}alarm_view_enum;

#define ALARM_ROW_MAX	3

static lv_obj_t *tab_btn[ALARM_VIEW_COUNT];
static lv_obj_t *row_label[ALARM_ROW_MAX];
static lv_obj_t *btn_mute;
static lv_obj_t *btn_ack;
static alarm_view_enum view = ALARM_VIEW_CURRENT;

static void tab_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		view = (alarm_view_enum)(uintptr_t)lv_event_get_user_data(e);
		UI_Page_Alarm_Refresh();
	}
}

static void mute_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		Alarm_Manager_Toggle_Mute();
		UI_Page_Alarm_Refresh();
	}
}

static void ack_event(lv_event_t *e){
	if(lv_event_get_code(e) == LV_EVENT_CLICKED){
		Alarm_Manager_Ack_All();
		UI_Page_Alarm_Refresh();
	}
}

static void row_set(uint8_t index,const char *text,uint32_t color){
	UI_Theme_Set_Text(row_label[index],text);
	lv_obj_set_style_text_color(row_label[index],lv_color_hex(color),0);
}

//当前视图行文本：过温带上实温，其余只显示名称
static void active_row_text(alarm_id_enum id,uint8_t acked,char *buf,uint8_t size){
	const vehicle_state_struct *v = Vehicle_State_Get();

	if((id == ALARM_ID_OVER_TEMP) && v->body_valid){
		int16_t x2 = CAN_Proto_RealTemp_To_X2(v->body.real_temp_raw);
		snprintf(buf,size,"%s %u.%u℃",Alarm_Manager_Name(id),
			(unsigned)(x2 / 2),(unsigned)((x2 % 2) * 5));
	}else{
		snprintf(buf,size,"%s",Alarm_Manager_Name(id));
	}
	if(acked){
		uint8_t used = (uint8_t)strlen(buf);
		snprintf(buf + used,size - used," 已确认");
	}
}

//历史视图行文本：时间 + 名称 + 事件后缀
static void history_row_text(const alarm_record_struct *rec,char *buf,uint8_t size){
	uint32_t sec = rec->sec_of_day;
	const char *suffix = "";

	if(rec->event == ALARM_EVENT_ACK){
		suffix = " 确认";
	}else if(rec->event == ALARM_EVENT_CLEAR){
		suffix = " 恢复";
	}
	snprintf(buf,size,"%02u:%02u:%02u %s%s",
		(unsigned)(sec / 3600U),(unsigned)((sec / 60U) % 60U),(unsigned)(sec % 60U),
		Alarm_Manager_Name((alarm_id_enum)rec->id),suffix);
}

void UI_Page_Alarm_Create(void){
	lv_obj_t *page = UI_Framework_Content(UI_PAGE_ALARM);
	lv_obj_t *card;
	static const char *tab_text[ALARM_VIEW_COUNT] = {"当前","已确认","历史"};
	uint8_t i;

	for(i = 0; i < ALARM_VIEW_COUNT; i++){
		tab_btn[i] = UI_Theme_Button(page,(int32_t)(8 + i * 154),4,148,36,tab_text[i]);
		lv_obj_add_event_cb(tab_btn[i],tab_event,LV_EVENT_CLICKED,(void *)(uintptr_t)i);
	}

	card = UI_Theme_Panel(page,8,46,464,94);
	for(i = 0; i < ALARM_ROW_MAX; i++){
		row_label[i] = UI_Theme_Label(card,"",12,(int32_t)(4 + i * 28),UI_COLOR_MUTED);
	}

	btn_mute = UI_Theme_Button(page,8,148,228,36,"消音");
	btn_ack = UI_Theme_Button(page,248,148,228,36,"确认");
	lv_obj_add_event_cb(btn_mute,mute_event,LV_EVENT_CLICKED,0);
	lv_obj_add_event_cb(btn_ack,ack_event,LV_EVENT_CLICKED,0);

	for(i = 0; i < ALARM_VIEW_COUNT; i++){
		UI_Framework_Add_Focus(UI_PAGE_ALARM,tab_btn[i]);
	}
	UI_Framework_Add_Focus(UI_PAGE_ALARM,btn_mute);
	UI_Framework_Add_Focus(UI_PAGE_ALARM,btn_ack);
	UI_Framework_Set_Default_Focus(UI_PAGE_ALARM,btn_ack);

	UI_Page_Alarm_Refresh();
}

void UI_Page_Alarm_Refresh(void){
	char buf[64];
	const char *empty = "无当前告警";
	uint8_t i;
	uint8_t shown = 0;

	for(i = 0; i < ALARM_VIEW_COUNT; i++){
		UI_Theme_Set_Button_Active(tab_btn[i],(uint8_t)((uint8_t)i == (uint8_t)view));
	}
	for(i = 0; i < ALARM_ROW_MAX; i++){
		row_set(i,"",UI_COLOR_MUTED);
	}

	if(view == ALARM_VIEW_HISTORY){
		empty = "无历史告警";
		for(i = 0; i < ALARM_ROW_MAX; i++){
			const alarm_record_struct *rec = Alarm_Manager_History(i);
			uint32_t color;

			if(rec == 0){
				break;
			}
			history_row_text(rec,buf,sizeof(buf));
			if(rec->event == ALARM_EVENT_ACK){
				color = UI_COLOR_OK;
			}else if(rec->event == ALARM_EVENT_CLEAR){
				color = UI_COLOR_MUTED;
			}else{
				color = UI_COLOR_WARN;
			}
			row_set((uint8_t)i,buf,color);
			shown++;
		}
	}else{
		uint8_t acked_view = (uint8_t)(view == ALARM_VIEW_ACKED);

		empty = acked_view ? "无已确认告警" : "无当前告警";
		for(i = 0; (i < ALARM_ID_COUNT) && (shown < ALARM_ROW_MAX); i++){
			if(Alarm_Manager_Is_Active((alarm_id_enum)i) == 0){
				continue;
			}
			if(Alarm_Manager_Is_Acked((alarm_id_enum)i) != acked_view){
				continue;
			}
			active_row_text((alarm_id_enum)i,acked_view,buf,sizeof(buf));
			row_set(shown,buf,acked_view ? UI_COLOR_WARN : UI_COLOR_DANGER);
			shown++;
		}
	}

	if(shown == 0){
		row_set(0,empty,UI_COLOR_MUTED);
	}

	UI_Theme_Set_Button_Text(btn_mute,Alarm_Manager_Muted() ? "已消音" : "消音");
	UI_Theme_Set_Button_Active(btn_mute,Alarm_Manager_Muted());
	UI_Theme_Set_Button_Text(btn_ack,"确认");
}
