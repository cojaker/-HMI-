#ifndef _I2C_TOUCH_H_
#define _I2C_TOUCH_H_

#include "gd32h7xx.h"

void    I2C_Touch_Init(void);
uint8_t I2C_Touch_Write_Reg(uint8_t addr,uint16_t reg,const uint8_t *buf,uint16_t len);
uint8_t I2C_Touch_Read_Reg(uint8_t addr,uint16_t reg,uint8_t *buf,uint16_t len);

#endif
