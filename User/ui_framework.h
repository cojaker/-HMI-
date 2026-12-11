#ifndef _UI_FRAMEWORK_H_
#define _UI_FRAMEWORK_H_

#include "lvgl.h"

//五页：空调/舒适/车辆/告警/设置
typedef enum{
	UI_PAGE_AIRCON = 0,
	UI_PAGE_COMFORT,
	UI_PAGE_VEHICLE,
	UI_PAGE_ALARM,
	UI_PAGE_SETTINGS,
	UI_PAGE_COUNT
}ui_page_enum;

//页面按键处理：返回 1 表示已消费，返回 0 交给框架做通用处理
typedef uint8_t (*ui_key_handler_t)(uint8_t key_id,uint8_t event);

void UI_Framework_Init(void);
void UI_Framework_Show(ui_page_enum page);
ui_page_enum UI_Framework_Current(void);
lv_obj_t *UI_Framework_Content(ui_page_enum page);

void UI_Framework_Set_Status_Text(const char *text);
void UI_Framework_Set_Time_Text(const char *text);
void UI_Framework_Set_Alarm_Level(uint8_t level,uint16_t count);

void UI_Framework_Bind_Keys(ui_page_enum page,ui_key_handler_t handler);
void UI_Framework_Key_Input(uint8_t key_id,uint8_t event);

void UI_Framework_Add_Focus(ui_page_enum page,lv_obj_t *obj);
void UI_Framework_Set_Default_Focus(ui_page_enum page,lv_obj_t *obj);
lv_group_t *UI_Framework_Group(ui_page_enum page);

#endif
