#include "ui_framework.h"
#include "ui_theme.h"
#include "key.h"

static lv_obj_t *page_obj[UI_PAGE_COUNT];
static lv_group_t *page_group[UI_PAGE_COUNT];
static lv_obj_t *page_default_focus[UI_PAGE_COUNT];
static lv_obj_t *nav_btn[UI_PAGE_COUNT];
static ui_key_handler_t page_key_handler[UI_PAGE_COUNT];

static lv_obj_t *top_bar = 0;
static lv_obj_t *top_time = 0;
static lv_obj_t *top_status = 0;
static lv_obj_t *top_alarm_btn = 0;
static lv_obj_t *top_alarm_label = 0;

static ui_page_enum current_page = UI_PAGE_AIRCON;
static uint8_t alarm_level = 0;

static const char *nav_text[UI_PAGE_COUNT] =
{
	"空调",
	"舒适",
	"车辆",
	"告警",
	"设置"
};

//导航按钮点击：切到对应页
static void nav_click_event(lv_event_t *e){
	uint32_t idx = (uint32_t)(uintptr_t)lv_event_get_user_data(e);

	if(idx < UI_PAGE_COUNT){
		UI_Framework_Show((ui_page_enum)idx);
	}
}

//刷新导航高亮：当前页用强调色
static void nav_refresh(void){
	uint32_t i;

	for(i = 0; i < UI_PAGE_COUNT; i++){
		if(nav_btn[i] == 0){
			continue;
		}
		lv_obj_set_style_bg_color(nav_btn[i],
			lv_color_hex((i == (uint32_t)current_page) ? UI_COLOR_ACCENT : UI_COLOR_PANEL_HI),0);
	}
}

//顶栏底色按告警等级变化：0 常态、1/2 警告、3 危险
static void topbar_refresh(void){
	uint32_t color = UI_COLOR_PANEL;

	if(alarm_level == 1){
		color = UI_COLOR_WARN;
	}else if(alarm_level == 2){
		color = UI_COLOR_WARN;
	}else if(alarm_level >= 3){
		color = UI_COLOR_DANGER;
	}
	lv_obj_set_style_bg_color(top_bar,lv_color_hex(color),0);
}

//建顶栏：时间、后端状态、告警按钮
static void topbar_create(void){
	top_bar = UI_Theme_Panel(lv_screen_active(),0,0,480,UI_TOPBAR_H);
	lv_obj_set_style_radius(top_bar,0,0);

	top_time = UI_Theme_Label(top_bar,"--:--",8,4,UI_COLOR_TEXT);
	top_status = UI_Theme_Label(top_bar,"CAN --",150,4,UI_COLOR_MUTED);

	top_alarm_btn = lv_button_create(top_bar);
	lv_obj_set_pos(top_alarm_btn,404,3);
	lv_obj_set_size(top_alarm_btn,68,26);
	lv_obj_set_style_radius(top_alarm_btn,6,0);
	lv_obj_set_style_bg_color(top_alarm_btn,lv_color_hex(UI_COLOR_PANEL_HI),0);
	lv_obj_add_flag(top_alarm_btn,LV_OBJ_FLAG_CLICKABLE);
	lv_obj_add_event_cb(top_alarm_btn,nav_click_event,LV_EVENT_CLICKED,(void *)(uintptr_t)UI_PAGE_ALARM);

	top_alarm_label = lv_label_create(top_alarm_btn);
	lv_label_set_text(top_alarm_label,"告警 0");
	lv_obj_set_style_text_font(top_alarm_label,UI_Theme_Font_Body(),0);
	lv_obj_set_style_text_color(top_alarm_label,lv_color_hex(UI_COLOR_TEXT),0);
	lv_obj_center(top_alarm_label);
}

//建底栏：5 个 88px 导航按钮
static void bottombar_create(void){
	lv_obj_t *bar = UI_Theme_Panel(lv_screen_active(),0,UI_BOTTOMBAR_Y,480,UI_BOTTOMBAR_H);
	lv_obj_set_style_radius(bar,0,0);
	lv_obj_t *btn;
	uint32_t i;

	for(i = 0; i < UI_PAGE_COUNT; i++){
		btn = UI_Theme_Button(bar,(int32_t)(i * UI_NAV_STEP),4,UI_NAV_W,UI_NAV_H,nav_text[i]);
		lv_obj_add_event_cb(btn,nav_click_event,LV_EVENT_CLICKED,(void *)(uintptr_t)i);
		nav_btn[i] = btn;
	}
}

//建 5 个内容容器，默认只显示空调页
static void pages_create(void){
	uint32_t i;

	for(i = 0; i < UI_PAGE_COUNT; i++){
		page_obj[i] = lv_obj_create(lv_screen_active());
		lv_obj_set_pos(page_obj[i],0,UI_CONTENT_Y);
		lv_obj_set_size(page_obj[i],480,UI_CONTENT_H);
		lv_obj_set_style_bg_opa(page_obj[i],LV_OPA_TRANSP,0);
		lv_obj_set_style_border_width(page_obj[i],0,0);
		lv_obj_set_style_pad_all(page_obj[i],0,0);
		lv_obj_remove_flag(page_obj[i],LV_OBJ_FLAG_SCROLLABLE);
		if(i != 0){
			lv_obj_add_flag(page_obj[i],LV_OBJ_FLAG_HIDDEN);
		}

		page_group[i] = lv_group_create();
		page_default_focus[i] = 0;
		page_key_handler[i] = 0;
	}
}

//框架初始化：主题 + 顶栏 + 内容区 + 底栏 + 焦点组
void UI_Framework_Init(void){
	UI_Theme_Init();
	topbar_create();
	pages_create();
	bottombar_create();
	nav_refresh();
	UI_Framework_Show(UI_PAGE_AIRCON);
}

//切页：只显示目标页、刷新导航与焦点，避免焦点残留在隐藏页
void UI_Framework_Show(ui_page_enum page){
	uint32_t i;

	if(page >= UI_PAGE_COUNT){
		return;
	}
	current_page = page;

	for(i = 0; i < UI_PAGE_COUNT; i++){
		if(i == (uint32_t)page){
			lv_obj_remove_flag(page_obj[i],LV_OBJ_FLAG_HIDDEN);
		}else{
			lv_obj_add_flag(page_obj[i],LV_OBJ_FLAG_HIDDEN);
		}
	}

	nav_refresh();
	topbar_refresh();

	if(page_default_focus[page] != 0){
		lv_group_focus_obj(page_default_focus[page]);
	}
}

ui_page_enum UI_Framework_Current(void){
	return current_page;
}

lv_obj_t *UI_Framework_Content(ui_page_enum page){
	if(page >= UI_PAGE_COUNT){
		return 0;
	}
	return page_obj[page];
}

void UI_Framework_Set_Status_Text(const char *text){
	UI_Theme_Set_Text(top_status,text);
}

void UI_Framework_Set_Time_Text(const char *text){
	UI_Theme_Set_Text(top_time,text);
}

//告警等级与条数：顶栏变色 + 告警按钮文字
void UI_Framework_Set_Alarm_Level(uint8_t level,uint16_t count){
	if(level != alarm_level){
		alarm_level = level;
		topbar_refresh();
	}
	if(top_alarm_label != 0){
		UI_Theme_Set_Text_Fmt(top_alarm_label,"告警 %u",(unsigned)count);
	}
}

void UI_Framework_Bind_Keys(ui_page_enum page,ui_key_handler_t handler){
	if(page < UI_PAGE_COUNT){
		page_key_handler[page] = handler;
	}
}

void UI_Framework_Add_Focus(ui_page_enum page,lv_obj_t *obj){
	if((page < UI_PAGE_COUNT) && (page_group[page] != 0) && (obj != 0)){
		lv_group_add_obj(page_group[page],obj);
	}
}

void UI_Framework_Set_Default_Focus(ui_page_enum page,lv_obj_t *obj){
	if(page < UI_PAGE_COUNT){
		page_default_focus[page] = obj;
	}
}

lv_group_t *UI_Framework_Group(ui_page_enum page){
	if(page >= UI_PAGE_COUNT){
		return 0;
	}
	return page_group[page];
}

//按键路由：先给当前页处理，未消费再走通用逻辑
void UI_Framework_Key_Input(uint8_t key_id,uint8_t event){
	ui_page_enum page = current_page;
	lv_group_t *group = page_group[page];
	lv_obj_t *focused;

	if(page_key_handler[page] != 0){
		if(page_key_handler[page](key_id,event)){
			return;
		}
	}

	if(group == 0){
		return;
	}

	if(key_id == KEY_ID_SW3){
		if(event == KEY_EVENT_SHORT){
			lv_group_focus_next(group);
		}else if(event == KEY_EVENT_LONG){
			UI_Framework_Show((ui_page_enum)((page == 0) ? (UI_PAGE_COUNT - 1) : (page - 1)));
		}
		return;
	}

	if(event == KEY_EVENT_SHORT){
		focused = lv_group_get_focused(group);
		if(focused != 0){
			lv_obj_send_event(focused,LV_EVENT_CLICKED,0);
		}
	}else if(event == KEY_EVENT_LONG){
		UI_Framework_Show(UI_PAGE_AIRCON);
	}
}
