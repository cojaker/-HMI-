#ifndef _APP_STORE_H_
#define _APP_STORE_H_

#include "gd32h7xx.h"

//持久化记录：A/B 两页轮流写，掉电时至少有一页完整
#define APP_STORE_MAGIC			0x484D4934		//"HMI4"
#define APP_STORE_VERSION		1
#define APP_STORE_PAGE_A		0x083BE000
#define APP_STORE_PAGE_B		0x083BF000

#define APP_STORE_SAVE_DELAY_MS	2000			//改动后 2s 无操作再写
#define APP_STORE_TIME_SAVE_MS	600000			//运行中每 10 分钟自动存一次时间

typedef struct{
	uint32_t magic;
	uint16_t version;
	uint16_t size;
	uint32_t seq;			//递增序号，A/B 选大的
	uint32_t clock_sec;		//0~86399
	uint8_t backlight;
	uint8_t key_beep;
	uint8_t target_temp_x2;
	uint8_t fan_speed;
	uint8_t blow_mode;
	uint8_t cooling;
	uint8_t recirculate;
	uint8_t seat_heat;
	uint8_t reading_light;
	uint8_t reserved[3];
	uint32_t crc32;			//覆盖 crc32 之前的全部字节
}app_store_record_struct;

void APP_Store_Init(void);
void APP_Store_Poll(void);
void APP_Store_Mark_Dirty(void);
uint8_t APP_Store_Is_Pending(void);
const char *APP_Store_Status_Text(void);
uint8_t APP_Store_Save_Now(void);
uint8_t APP_Store_Valid(void);
const app_store_record_struct *APP_Store_Get(void);
char APP_Store_Active_Page(void);

#endif
