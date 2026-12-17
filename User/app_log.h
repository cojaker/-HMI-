#ifndef _APP_LOG_H_
#define _APP_LOG_H_

#include "gd32h7xx.h"

//事件日志：RAM 环形缓冲，供诊断视图与 DIAG1 的 LOGS 命令读取
#define APP_LOG_MAX			32

//事件类型：数值一旦发布不再修改，诊断口按编号输出
typedef enum{
	APP_LOG_BOOT = 0,			//上电启动
	APP_LOG_CAN_TIMEOUT,		//CAN 状态帧超时
	APP_LOG_BUSOFF,				//总线关闭
	APP_LOG_ACKERR,				//总线无应答
	APP_LOG_ACK_OK,				//控制帧回读确认
	APP_LOG_ACK_TIMEOUT,		//控制帧确认超时
	APP_LOG_ALARM_ON,			//告警产生（value=告警等级）
	APP_LOG_ALARM_OFF,			//告警恢复（value=原等级）
	APP_LOG_STORE_SAVE,			//参数落盘（value=seq）
	APP_LOG_STORE_FAIL,			//落盘失败（value=错误码）
	APP_LOG_DIAG_RX,			//收到一条诊断命令（value=命令长度）
	APP_LOG_DIAG_ERROR			//诊断命令非法
}app_log_code_enum;

typedef struct{
	uint32_t ms;				//记录时刻（系统运行毫秒）
	uint8_t code;				//事件类型
	uint16_t value;				//附加数值
}app_log_item_struct;

void APP_Log_Init(void);
void APP_Log_Add(uint8_t code,uint16_t value);
void APP_Log_Clear(void);
uint16_t APP_Log_Count(void);
const app_log_item_struct *APP_Log_At(uint16_t index);//0 表示最新一条
const char *APP_Log_Code_Text(uint8_t code);//中文短名，用于界面
const char *APP_Log_Code_Ascii(uint8_t code);//ASCII 短名，用于诊断口

#endif
