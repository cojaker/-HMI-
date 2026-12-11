#ifndef _UI_THEME_H_
#define _UI_THEME_H_

#include "lvgl.h"

//整车 HMI 配色：深底、浅字、蓝色强调、红色告警
#define UI_COLOR_BG			0x0B1220
#define UI_COLOR_PANEL		0x16202E
#define UI_COLOR_PANEL_HI	0x1F2C3D
#define UI_COLOR_ACCENT		0x2D7FF9
#define UI_COLOR_TEXT		0xE6EDF7
#define UI_COLOR_MUTED		0x8FA3BF
#define UI_COLOR_DANGER		0xE5484D
#define UI_COLOR_WARN		0xFFB020
#define UI_COLOR_OK			0x2ECC71

//版面尺寸（480x272）
#define UI_TOPBAR_H			32
#define UI_CONTENT_Y		32
#define UI_CONTENT_H		188
#define UI_BOTTOMBAR_Y		220
#define UI_BOTTOMBAR_H		52
#define UI_NAV_W			88
#define UI_NAV_H			44
#define UI_NAV_STEP			96

const lv_font_t *UI_Theme_Font_Body(void);
const lv_font_t *UI_Theme_Font_Big(void);

void UI_Theme_Init(void);
lv_obj_t *UI_Theme_Panel(lv_obj_t *parent,int32_t x,int32_t y,int32_t w,int32_t h);
lv_obj_t *UI_Theme_Label(lv_obj_t *parent,const char *text,int32_t x,int32_t y,uint32_t color);
lv_obj_t *UI_Theme_Big(lv_obj_t *parent,const char *text,int32_t x,int32_t y,uint32_t color);
lv_obj_t *UI_Theme_Button(lv_obj_t *parent,int32_t x,int32_t y,int32_t w,int32_t h,const char *text);
lv_obj_t *UI_Theme_Focus_Area(lv_obj_t *parent,int32_t x,int32_t y,int32_t w,int32_t h);
void UI_Theme_Set_Text(lv_obj_t *label,const char *text);
void UI_Theme_Set_Text_Fmt(lv_obj_t *label,const char *fmt,...);
void UI_Theme_Set_Text_Color(lv_obj_t *obj,uint32_t color);
void UI_Theme_Set_Button_Text(lv_obj_t *btn,const char *text);
void UI_Theme_Set_Button_Active(lv_obj_t *btn,uint8_t on);
void UI_Theme_Focusable(lv_obj_t *obj);

#endif
