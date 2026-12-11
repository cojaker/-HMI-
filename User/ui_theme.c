#include "ui_theme.h"
#include "font_cn_24.h"
#include "font_cn_40.h"
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

static const lv_font_t *theme_body = 0;
static const lv_font_t *theme_big = 0;

const lv_font_t *UI_Theme_Font_Body(void){
	return theme_body;
}

const lv_font_t *UI_Theme_Font_Big(void){
	return theme_big;
}

//全局主题：屏幕底色、默认字体、文字颜色
void UI_Theme_Init(void){
	lv_obj_t *screen = lv_screen_active();

	theme_body = &font_cn_24;
	theme_big = &font_cn_40;

	lv_obj_set_style_bg_color(screen,lv_color_hex(UI_COLOR_BG),0);
	lv_obj_set_style_bg_opa(screen,LV_OPA_COVER,0);
	lv_obj_set_style_text_color(screen,lv_color_hex(UI_COLOR_TEXT),0);
	lv_obj_set_style_text_font(screen,theme_body,0);
	lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);
}

//通用卡片：圆角、无边框、不可滚动
lv_obj_t *UI_Theme_Panel(lv_obj_t *parent,int32_t x,int32_t y,int32_t w,int32_t h){
	lv_obj_t *obj = lv_obj_create(parent);

	lv_obj_set_pos(obj,x,y);
	lv_obj_set_size(obj,w,h);
	lv_obj_set_style_bg_color(obj,lv_color_hex(UI_COLOR_PANEL),0);
	lv_obj_set_style_bg_opa(obj,LV_OPA_COVER,0);
	lv_obj_set_style_border_width(obj,0,0);
	lv_obj_set_style_radius(obj,8,0);
	lv_obj_set_style_pad_all(obj,0,0);
	lv_obj_remove_flag(obj,LV_OBJ_FLAG_SCROLLABLE);
	return obj;
}

lv_obj_t *UI_Theme_Label(lv_obj_t *parent,const char *text,int32_t x,int32_t y,uint32_t color){
	lv_obj_t *label = lv_label_create(parent);

	lv_obj_set_pos(label,x,y);
	lv_obj_set_style_text_font(label,theme_body,0);
	lv_obj_set_style_text_color(label,lv_color_hex(color),0);
	lv_label_set_text(label,text);
	return label;
}

//大字：40px 数字字体，用于目标温度/实温/车速/转速
lv_obj_t *UI_Theme_Big(lv_obj_t *parent,const char *text,int32_t x,int32_t y,uint32_t color){
	lv_obj_t *label = lv_label_create(parent);

	lv_obj_set_pos(label,x,y);
	lv_obj_set_style_text_font(label,theme_big,0);
	lv_obj_set_style_text_color(label,lv_color_hex(color),0);
	lv_label_set_text(label,text);
	return label;
}

//聚焦描边：键盘焦点可见
void UI_Theme_Focusable(lv_obj_t *obj){
	lv_obj_set_style_outline_width(obj,2,LV_STATE_FOCUSED);
	lv_obj_set_style_outline_color(obj,lv_color_hex(UI_COLOR_WARN),LV_STATE_FOCUSED);
	lv_obj_set_style_outline_pad(obj,2,LV_STATE_FOCUSED);
}

//按钮工厂：统一可点击、聚焦描边、按下反馈
lv_obj_t *UI_Theme_Button(lv_obj_t *parent,int32_t x,int32_t y,int32_t w,int32_t h,const char *text){
	lv_obj_t *btn = lv_button_create(parent);
	lv_obj_t *label;

	lv_obj_set_pos(btn,x,y);
	lv_obj_set_size(btn,w,h);
	lv_obj_set_style_bg_color(btn,lv_color_hex(UI_COLOR_PANEL_HI),0);
	lv_obj_set_style_bg_opa(btn,LV_OPA_COVER,0);
	lv_obj_set_style_border_width(btn,0,0);
	lv_obj_set_style_radius(btn,8,0);
	lv_obj_set_style_bg_color(btn,lv_color_hex(UI_COLOR_ACCENT),LV_STATE_PRESSED);
	lv_obj_add_flag(btn,LV_OBJ_FLAG_CLICKABLE);
	UI_Theme_Focusable(btn);

	label = lv_label_create(btn);
	lv_label_set_text(label,text);
	lv_obj_set_style_text_font(label,theme_body,0);
	lv_obj_set_style_text_color(label,lv_color_hex(UI_COLOR_TEXT),0);
	lv_obj_center(label);
	return btn;
}

//透明聚焦区：盖在数值区域上，触摸可点、按键可聚焦，只有焦点描边可见
lv_obj_t *UI_Theme_Focus_Area(lv_obj_t *parent,int32_t x,int32_t y,int32_t w,int32_t h){
	lv_obj_t *obj = lv_obj_create(parent);

	lv_obj_set_pos(obj,x,y);
	lv_obj_set_size(obj,w,h);
	lv_obj_set_style_bg_opa(obj,LV_OPA_TRANSP,0);
	lv_obj_set_style_border_width(obj,0,0);
	lv_obj_set_style_radius(obj,8,0);
	lv_obj_set_style_pad_all(obj,0,0);
	lv_obj_remove_flag(obj,LV_OBJ_FLAG_SCROLLABLE);
	lv_obj_add_flag(obj,LV_OBJ_FLAG_CLICKABLE);
	UI_Theme_Focusable(obj);
	return obj;
}

//去重写文本：内容相同就不触发重绘
void UI_Theme_Set_Text(lv_obj_t *label,const char *text){
	if((label == 0) || (text == 0)){
		return;
	}
	if(strcmp(lv_label_get_text(label),text) == 0){
		return;
	}
	lv_label_set_text(label,text);
}

void UI_Theme_Set_Text_Fmt(lv_obj_t *label,const char *fmt,...){
	char buf[48];
	va_list ap;

	if((label == 0) || (fmt == 0)){
		return;
	}
	va_start(ap,fmt);
	vsnprintf(buf,sizeof(buf),fmt,ap);
	va_end(ap);
	UI_Theme_Set_Text(label,buf);
}

//改文字颜色：颜色相同就不设，避免周期刷新时无谓重绘
void UI_Theme_Set_Text_Color(lv_obj_t *obj,uint32_t color){
	lv_color_t want;

	if(obj == 0){
		return;
	}
	want = lv_color_hex(color);
	if(lv_color_eq(lv_obj_get_style_text_color(obj,0),want)){
		return;
	}
	lv_obj_set_style_text_color(obj,want,0);
}

//改按钮文字：按钮工厂把文字放在第 0 个子对象
void UI_Theme_Set_Button_Text(lv_obj_t *btn,const char *text){
	lv_obj_t *label;

	if(btn == 0){
		return;
	}
	label = lv_obj_get_child(btn,0);
	if(label != 0){
		UI_Theme_Set_Text(label,text);
	}
}

//按钮激活态：开=强调色，关=常态底色；颜色没变就不设
void UI_Theme_Set_Button_Active(lv_obj_t *btn,uint8_t on){
	lv_color_t want;

	if(btn == 0){
		return;
	}
	want = lv_color_hex(on ? UI_COLOR_ACCENT : UI_COLOR_PANEL_HI);
	if(lv_color_eq(lv_obj_get_style_bg_color(btn,0),want)){
		return;
	}
	lv_obj_set_style_bg_color(btn,want,0);
}
