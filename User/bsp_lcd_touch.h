#ifndef _BSP_LCD_TOUCH_H_
#define _BSP_LCD_TOUCH_H_

#include "gd32h7xx.h"

#define TOUCH_I2C_ADDR_5D	0x5D
#define TOUCH_I2C_ADDR_14	0x14

uint8_t TOUCH_Config(void);
uint8_t TOUCH_Scan(uint16_t *x,uint16_t *y);

//LVGL 移植层（lv_port_indev_template.c）使用的接口
void LCD_Touch_Config(void);
uint8_t GTP_Execu(int32_t *x,int32_t *y);

#endif
