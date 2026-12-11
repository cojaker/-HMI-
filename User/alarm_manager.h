#ifndef _ALARM_MANAGER_H_
#define _ALARM_MANAGER_H_

#include "gd32h7xx.h"

#define ALARM_HISTORY_MAX		12
#define ALARM_OVER_TEMP_X2		70		//过温阈值：实温 > 35.0℃（raw×2 > 70）
#define ALARM_LOW_VOLT_BIT		0x01	//0x301 第 4 字节 bit0：低压故障位

//告警优先级从高到低：过温 > 低压 > CAN 通信超时
typedef enum{
	ALARM_ID_OVER_TEMP = 0,
	ALARM_ID_LOW_VOLT,
	ALARM_ID_CAN_TIMEOUT,
	ALARM_ID_COUNT
}alarm_id_enum;

//历史事件：产生 / 确认 / 恢复
typedef enum{
	ALARM_EVENT_START = 0,
	ALARM_EVENT_ACK,
	ALARM_EVENT_CLEAR
}alarm_event_enum;

typedef struct{
	uint8_t id;
	uint8_t event;
	uint32_t sec_of_day;
}alarm_record_struct;

void Alarm_Manager_Init(void);
void Alarm_Manager_Poll(void);

uint8_t Alarm_Manager_Level(void);
uint16_t Alarm_Manager_Active_Count(void);
uint16_t Alarm_Manager_Unacked_Count(void);

uint8_t Alarm_Manager_Is_Active(alarm_id_enum id);
uint8_t Alarm_Manager_Is_Acked(alarm_id_enum id);
const char *Alarm_Manager_Name(alarm_id_enum id);

uint8_t Alarm_Manager_Muted(void);
void Alarm_Manager_Toggle_Mute(void);
uint8_t Alarm_Manager_Ack_All(void);

uint8_t Alarm_Manager_History_Count(void);
const alarm_record_struct *Alarm_Manager_History(uint8_t index);

#endif
