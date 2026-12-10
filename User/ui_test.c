#include "ui_test.h"
#include "buzzer.h"
#include "lvgl.h"

//Day1 最小测试页：三个色块看花屏与偏移，两个按钮验证触摸点按与按键焦点
static lv_obj_t *label_count = 0;
static lv_obj_t *btn_count = 0;
static lv_obj_t *btn_reset = 0;
static lv_group_t *focus_group = 0;
static uint32_t click_count = 0;

static void count_label_refresh(void){
	lv_label_set_text_fmt(label_count,"CLICK: %u",(unsigned)click_count);
}

//计数按钮：点一次加一
static void count_btn_event(lv_event_t *e){
	if(lv_event_get_code(e) != LV_EVENT_CLICKED){
		return;
	}
	click_count++;
	count_label_refresh();
}

//清零按钮：计数归零
static void reset_btn_event(lv_event_t *e){
	if(lv_event_get_code(e) != LV_EVENT_CLICKED){
		return;
	}
	click_count = 0;
	count_label_refresh();
}

//造一个纯色矩形，用于观察偏色、花屏、偏移
static lv_obj_t *color_block_create(lv_obj_t *parent,int32_t x,int32_t y,int32_t w,int32_t h,uint32_t color){
	lv_obj_t *obj = lv_obj_create(parent);

	lv_obj_set_pos(obj,x,y);
	lv_obj_set_size(obj,w,h);
	lv_obj_set_style_bg_color(obj,lv_color_hex(color),0);
	lv_obj_set_style_bg_opa(obj,LV_OPA_COVER,0);
	lv_obj_set_style_border_width(obj,0,0);
	lv_obj_set_style_radius(obj,4,0);
	lv_obj_remove_flag(obj,LV_OBJ_FLAG_SCROLLABLE);
	return obj;
}

//按钮公共配置：可点击 + 聚焦时的黄色描边
static void button_config(lv_obj_t *btn){
	lv_obj_add_flag(btn,LV_OBJ_FLAG_CLICKABLE);
	lv_obj_set_style_outline_width(btn,3,LV_STATE_FOCUSED);
	lv_obj_set_style_outline_color(btn,lv_color_hex(0xFFD54F),LV_STATE_FOCUSED);
	lv_obj_set_style_outline_pad(btn,2,LV_STATE_FOCUSED);
}

//建最小测试页：色块 + 计数标签 + 两个按钮 + 焦点组
void UI_Test_Create(void){
	lv_obj_t *screen = lv_screen_active();

	lv_obj_set_style_bg_color(screen,lv_color_hex(0x0A3D62),0);
	lv_obj_set_style_bg_opa(screen,LV_OPA_COVER,0);

	//三色块：红/绿/蓝，各 120x60
	color_block_create(screen,20,20,120,60,0xE74C3C);
	color_block_create(screen,180,20,120,60,0x2ECC71);
	color_block_create(screen,340,20,120,60,0x3498DB);

	//计数标签
	label_count = lv_label_create(screen);
	lv_obj_set_style_text_color(label_count,lv_color_hex(0xFFFFFF),0);
	lv_obj_set_pos(label_count,20,100);
	count_label_refresh();

	//计数按钮
	btn_count = lv_button_create(screen);
	lv_obj_set_pos(btn_count,20,140);
	lv_obj_set_size(btn_count,180,60);
	button_config(btn_count);
	lv_obj_add_event_cb(btn_count,count_btn_event,LV_EVENT_CLICKED,NULL);
	lv_obj_t *lbl1 = lv_label_create(btn_count);
	lv_label_set_text(lbl1,"COUNT");
	lv_obj_center(lbl1);

	//清零按钮
	btn_reset = lv_button_create(screen);
	lv_obj_set_pos(btn_reset,240,140);
	lv_obj_set_size(btn_reset,180,60);
	button_config(btn_reset);
	lv_obj_add_event_cb(btn_reset,reset_btn_event,LV_EVENT_CLICKED,NULL);
	lv_obj_t *lbl2 = lv_label_create(btn_reset);
	lv_label_set_text(lbl2,"RESET");
	lv_obj_center(lbl2);

	//焦点组：SW3 切换焦点，SW4 激活当前焦点控件
	focus_group = lv_group_create();
	lv_group_add_obj(focus_group,btn_count);
	lv_group_add_obj(focus_group,btn_reset);
	lv_group_focus_obj(btn_count);
}

//SW3：焦点切到下一个控件
void UI_Test_Focus_Next(void){
	if(focus_group == 0){
		return;
	}
	lv_group_focus_next(focus_group);
}

//SW4：激活当前焦点控件，等价于点按一次
void UI_Test_Activate(void){
	lv_obj_t *focused;

	if(focus_group == 0){
		return;
	}
	focused = lv_group_get_focused(focus_group);
	if(focused != 0){
		lv_obj_send_event(focused,LV_EVENT_CLICKED,NULL);
	}
}
