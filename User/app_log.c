#include "app_log.h"
#include "systick.h"

static app_log_item_struct log_items[APP_LOG_MAX];
static uint16_t log_count = 0;
static uint16_t log_head = 0;//下一条写入位置

static const char *const log_text_cn[] = {
	"启动",
	"CAN 超时",
	"总线关闭",
	"无应答",
	"确认成功",
	"确认超时",
	"告警产生",
	"告警恢复",
	"参数保存",
	"保存失败",
	"诊断命令",
	"命令非法"
};

static const char *const log_text_ascii[] = {
	"BOOT",
	"CAN_TIMEOUT",
	"BUSOFF",
	"ACKERR",
	"ACK_OK",
	"ACK_TIMEOUT",
	"ALARM_ON",
	"ALARM_OFF",
	"STORE_SAVE",
	"STORE_FAIL",
	"DIAG_RX",
	"DIAG_ERROR"
};

void APP_Log_Init(void){
	uint16_t i;

	for(i = 0; i < APP_LOG_MAX; i++){
		log_items[i].ms = 0;
		log_items[i].code = 0;
		log_items[i].value = 0;
	}
	log_count = 0;
	log_head = 0;
}

//写一条：满了就覆盖最旧的一条
void APP_Log_Add(uint8_t code,uint16_t value){
	log_items[log_head].ms = SYSTICK_Get_Ms();
	log_items[log_head].code = code;
	log_items[log_head].value = value;
	log_head++;
	if(log_head >= APP_LOG_MAX){
		log_head = 0;
	}
	if(log_count < APP_LOG_MAX){
		log_count++;
	}
}

void APP_Log_Clear(void){
	log_count = 0;
	log_head = 0;
}

uint16_t APP_Log_Count(void){
	return log_count;
}

//按“最新在前”取：index=0 是最近一条
const app_log_item_struct *APP_Log_At(uint16_t index){
	uint16_t pos;

	if(index >= log_count){
		return 0;
	}
	pos = (uint16_t)((log_head + APP_LOG_MAX - 1U - index) % APP_LOG_MAX);
	return &log_items[pos];
}

const char *APP_Log_Code_Text(uint8_t code){
	if(code >= (uint8_t)(sizeof(log_text_cn) / sizeof(log_text_cn[0]))){
		return "未知";
	}
	return log_text_cn[code];
}

const char *APP_Log_Code_Ascii(uint8_t code){
	if(code >= (uint8_t)(sizeof(log_text_ascii) / sizeof(log_text_ascii[0]))){
		return "UNKNOWN";
	}
	return log_text_ascii[code];
}
