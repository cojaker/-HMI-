#ifndef _DIAG_PORT_H_
#define _DIAG_PORT_H_

#include "gd32h7xx.h"

//RS485 诊断口 DIAG1：UART4，PB6=TX、PB12=RX，PB4 控制 SIT3088E 的 DE/RE
#define DIAG_UART				UART4
#define DIAG_BAUDRATE			115200
#define DIAG_DE_PORT			GPIOB
#define DIAG_DE_PIN				GPIO_PIN_4

#define DIAG_VERSION_TEXT		"V1.0.5"

void DIAG_Init(void);
void DIAG_Poll(void);
uint32_t DIAG_Rx_Count(void);
uint32_t DIAG_Tx_Count(void);
const char *DIAG_Last_Cmd(void);

#endif
