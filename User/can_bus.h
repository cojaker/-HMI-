#ifndef _CAN_BUS_H_
#define _CAN_BUS_H_

#include "gd32h7xx.h"

//CAN2：PD12=RX、PD13=TX，AF5，外接 SIT1042AQ
#define CAN_BUS_PERIPH			CAN2
#define CAN_BUS_BAUDRATE		500000U
#define CAN_BUS_TX_MAILBOX		0U
#define CAN_BUS_RX_MAILBOX_301	1U
#define CAN_BUS_RX_MAILBOX_302	2U
#define CAN_BUS_ID_BODY_STATUS	0x301U
#define CAN_BUS_ID_DRIVE_STATUS	0x302U

//返回码：0 成功，其余为失败原因
typedef enum{
	CAN_BUS_OK = 0,
	CAN_BUS_ERR_PARAM,
	CAN_BUS_ERR_BUSY,
	CAN_BUS_ERR_EMPTY
}can_bus_result_enum;

//一帧标准数据帧：ID 11 位，DLC 0~8
typedef struct{
	uint32_t id;
	uint8_t dlc;
	uint8_t data[8];
}can_bus_frame_struct;

//收发统计，用于联调记录与超时判断
typedef struct{
	uint32_t tx_ok;
	uint32_t tx_busy;
	uint32_t rx_ok;
	uint32_t rx_drop;
}can_bus_stat_struct;

uint8_t CAN_Bus_Config(void);
uint8_t CAN_Bus_Send(const can_bus_frame_struct *frame);
uint8_t CAN_Bus_Receive(can_bus_frame_struct *frame);
const can_bus_stat_struct *CAN_Bus_Get_Stat(void);

#endif
