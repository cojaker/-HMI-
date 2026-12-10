#ifndef _USART_H_
#define _USART_H_

#include "gd32h7xx.h"
#include "stdio.h"

void USART_Config(void);
void usart_SendByte(uint32_t usart_periph,uint8_t ch);
void usart_SendString(uint32_t usart_periph,const char *str);
void usart_SendUint(uint32_t usart_periph,uint32_t num);


#endif