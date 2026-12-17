#include "app_store.h"
#include "app_clock.h"
#include "app_log.h"
#include "app_settings.h"
#include "vehicle_state.h"
#include "systick.h"
#include "usart.h"
#include <string.h>

//片内 Flash 最后两个 4KB 扇区：A 在前、B 在后

static app_store_record_struct store_record;
static uint32_t active_addr = APP_STORE_PAGE_A;
static uint32_t inactive_addr = APP_STORE_PAGE_B;
static uint8_t store_valid = 0;
static uint8_t store_loading = 0;
static uint8_t store_dirty = 0;
static uint32_t dirty_ms = 0;
static uint32_t last_save_ms = 0;

//标准 CRC32（反射多项式 0xEDB88320），不建表，记录只有 28 字节
static uint32_t APP_Store_Crc32(const uint8_t *data,uint32_t len){
	uint32_t crc = 0xFFFFFFFF;
	uint32_t i;
	uint8_t bit;

	for(i = 0; i < len; i++){
		crc ^= data[i];
		for(bit = 0; bit < 8; bit++){
			if(crc & 1){
				crc = (crc >> 1) ^ 0xEDB88320;
			}else{
				crc >>= 1;
			}
		}
	}
	return ~crc;
}

//清掉全部 FMC 标志：ENDF 残留会让下一次编程写触发总线错误
static void APP_Store_ClearFlags(void){
	fmc_flag_clear(FMC_FLAG_END);
	fmc_flag_clear(FMC_FLAG_WPERR);
	fmc_flag_clear(FMC_FLAG_PGSERR);
	fmc_flag_clear(FMC_FLAG_RPERR);
	fmc_flag_clear(FMC_FLAG_RSERR);
	fmc_flag_clear(FMC_FLAG_ECCCOR);
	fmc_flag_clear(FMC_FLAG_ECCDET);
	fmc_flag_clear(FMC_FLAG_OBMERR);
}

//读一页并做完整校验：magic/版本/长度/范围/CRC，任何一项不对都判无效
static uint8_t APP_Store_Read(uint32_t addr,app_store_record_struct *out){
	const volatile uint32_t *src = (const volatile uint32_t *)addr;
	uint32_t *dst = (uint32_t *)out;
	uint32_t i;

	for(i = 0; i < (uint32_t)(sizeof(app_store_record_struct) / 4); i++){
		dst[i] = src[i];
	}

	if(out->magic != APP_STORE_MAGIC){
		return 0;
	}
	if(out->version != APP_STORE_VERSION){
		return 0;
	}
	if(out->size != (uint16_t)sizeof(app_store_record_struct)){
		return 0;
	}
	if(out->clock_sec >= 86400){
		return 0;
	}
	if((out->target_temp_x2 < CAN_TEMP_TARGET_MIN) || (out->target_temp_x2 > CAN_TEMP_TARGET_MAX)){
		return 0;
	}
	if((out->fan_speed < CAN_FAN_MIN) || (out->fan_speed > CAN_FAN_MAX)){
		return 0;
	}
	if((out->blow_mode > CAN_BLOW_MAX) || (out->seat_heat > CAN_SEAT_MAX)){
		return 0;
	}
	if((out->cooling > 1) || (out->recirculate > 1) || (out->reading_light > 1)){
		return 0;
	}
	if(APP_Store_Crc32((const uint8_t *)out,(uint32_t)(sizeof(app_store_record_struct) - 4)) != out->crc32){
		return 0;
	}
	return 1;
}

//擦一页
static uint8_t APP_Store_Erase(uint32_t addr){
	fmc_state_enum state;

	fmc_unlock();
	APP_Store_ClearFlags();
	state = fmc_sector_erase(addr);
	APP_Store_ClearFlags();
	fmc_lock();
	__DSB();
	SCB_CleanInvalidateDCache();
	return (state == FMC_READY) ? 0 : 1;
}

//写一页：擦除→逐字编程→关锁→清理 D-Cache→回读比对
static uint8_t APP_Store_Write(uint32_t addr,const app_store_record_struct *rec){
	const uint32_t *words = (const uint32_t *)rec;
	uint32_t i;
	fmc_state_enum state;

	if(APP_Store_Erase(addr) != 0){
		return 1;
	}

	fmc_unlock();
	for(i = 0; i < (uint32_t)(sizeof(app_store_record_struct) / 4); i++){
		APP_Store_ClearFlags();
		state = fmc_word_program(addr + i * 4,words[i]);
		APP_Store_ClearFlags();
		if(state != FMC_READY){
			fmc_lock();
			return 2;
		}
	}
	fmc_lock();

	__DSB();
	SCB_CleanInvalidateDCache();

	for(i = 0; i < (uint32_t)(sizeof(app_store_record_struct) / 4); i++){
		if(*(volatile uint32_t *)(addr + i * 4) != words[i]){
			return 3;
		}
	}
	return 0;
}

//把当前时间/设置/空调状态填进记录（seq 由调用者决定）
static void APP_Store_Fill_Current(void){
	const app_settings_struct *cfg = APP_Settings_Get();
	const vehicle_state_struct *v = Vehicle_State_Get();

	memset(&store_record,0,sizeof(store_record));
	store_record.magic = APP_STORE_MAGIC;
	store_record.version = APP_STORE_VERSION;
	store_record.size = (uint16_t)sizeof(app_store_record_struct);
	store_record.clock_sec = APP_Clock_Get_Sec();
	store_record.backlight = cfg->backlight;
	store_record.key_beep = cfg->key_beep;
	store_record.target_temp_x2 = v->last_ac.target_temp_x2;
	store_record.fan_speed = v->last_ac.fan_speed;
	store_record.blow_mode = v->last_ac.flags.blow_mode;
	store_record.cooling = v->last_ac.flags.cooling;
	store_record.recirculate = v->last_ac.flags.recirculate;
	store_record.seat_heat = v->last_ac.flags.seat_heat;
	store_record.reading_light = v->last_ac.flags.reading_light;
}

//把记录应用到三个业务模块
static void APP_Store_Apply(const app_store_record_struct *rec){
	APP_Clock_Set_Sec(rec->clock_sec);
	APP_Settings_Apply(rec->key_beep,rec->backlight);
	Vehicle_State_Load_AC(rec->target_temp_x2,rec->fan_speed,rec->blow_mode,
		rec->cooling,rec->recirculate,rec->seat_heat,rec->reading_light);
}

void APP_Store_Init(void){
	app_store_record_struct rec_a;
	app_store_record_struct rec_b;
	uint8_t valid_a;
	uint8_t valid_b;

	store_loading = 1;
	APP_Store_Fill_Current();
	store_record.seq = 0;
	store_valid = 0;
	active_addr = APP_STORE_PAGE_A;
	inactive_addr = APP_STORE_PAGE_B;

	valid_a = APP_Store_Read(APP_STORE_PAGE_A,&rec_a);
	valid_b = APP_Store_Read(APP_STORE_PAGE_B,&rec_b);

	usart_SendString(USART0,"[store] A=");
	usart_SendUint(USART0,valid_a);
	usart_SendString(USART0," B=");
	usart_SendUint(USART0,valid_b);
	usart_SendString(USART0,"\r\n");

	if(valid_a && valid_b){
		if(rec_a.seq >= rec_b.seq){
			store_record = rec_a;
			active_addr = APP_STORE_PAGE_A;
			inactive_addr = APP_STORE_PAGE_B;
		}else{
			store_record = rec_b;
			active_addr = APP_STORE_PAGE_B;
			inactive_addr = APP_STORE_PAGE_A;
		}
		store_valid = 1;
	}else if(valid_a){
		store_record = rec_a;
		active_addr = APP_STORE_PAGE_A;
		inactive_addr = APP_STORE_PAGE_B;
		store_valid = 1;
	}else if(valid_b){
		store_record = rec_b;
		active_addr = APP_STORE_PAGE_B;
		inactive_addr = APP_STORE_PAGE_A;
		store_valid = 1;
	}else{
		store_valid = 0;
	}

	if(store_valid){
		APP_Store_Apply(&store_record);
		usart_SendString(USART0,"[store] load ok seq=");
		usart_SendUint(USART0,store_record.seq);
		usart_SendString(USART0,(active_addr == APP_STORE_PAGE_A) ? " page=A\r\n" : " page=B\r\n");
	}else{
		//两页都无效：保持各模块上电默认值，稍后写一条基线记录
		usart_SendString(USART0,"[store] no record, use defaults\r\n");
	}

	//恢复过程中不产生脏标记，这里才允许业务改动触发保存
	store_loading = 0;
	store_dirty = 0;
	last_save_ms = SYSTICK_Get_Ms();

	if(store_valid == 0){
		(void)APP_Store_Save_Now();
	}
}

//立即保存：先取三个模块的当前值，再写非活动页，成功后才切换活动页
uint8_t APP_Store_Save_Now(void){
	app_store_record_struct next;
	const app_settings_struct *cfg;
	const vehicle_state_struct *v;
	uint32_t target;
	uint8_t ret;

	if(store_loading){
		return 0;
	}

	next = store_record;
	next.magic = APP_STORE_MAGIC;
	next.version = APP_STORE_VERSION;
	next.size = (uint16_t)sizeof(app_store_record_struct);
	next.seq = store_record.seq + 1;
	next.clock_sec = APP_Clock_Get_Sec();

	cfg = APP_Settings_Get();
	next.backlight = cfg->backlight ? 1 : 0;
	next.key_beep = cfg->key_beep ? 1 : 0;

	v = Vehicle_State_Get();
	next.target_temp_x2 = v->last_ac.target_temp_x2;
	next.fan_speed = v->last_ac.fan_speed;
	next.blow_mode = v->last_ac.flags.blow_mode;
	next.cooling = v->last_ac.flags.cooling;
	next.recirculate = v->last_ac.flags.recirculate;
	next.seat_heat = v->last_ac.flags.seat_heat;
	next.reading_light = v->last_ac.flags.reading_light;

	next.crc32 = APP_Store_Crc32((const uint8_t *)&next,
		(uint32_t)(sizeof(app_store_record_struct) - 4));

	target = inactive_addr;
	ret = APP_Store_Write(target,&next);
	if(ret != 0){
		APP_Log_Add(APP_LOG_STORE_FAIL,ret);
		usart_SendString(USART0,"[store] save fail=");
		usart_SendUint(USART0,ret);
		usart_SendString(USART0,"\r\n");
		dirty_ms = SYSTICK_Get_Ms();//保留脏标记，2s 后重试
		return ret;
	}

	store_record = next;
	store_valid = 1;
	store_dirty = 0;
	last_save_ms = SYSTICK_Get_Ms();
	active_addr = target;
	inactive_addr = (target == APP_STORE_PAGE_A) ? APP_STORE_PAGE_B : APP_STORE_PAGE_A;

	APP_Log_Add(APP_LOG_STORE_SAVE,(uint16_t)store_record.seq);
	usart_SendString(USART0,"[store] save seq=");
	usart_SendUint(USART0,store_record.seq);
	usart_SendString(USART0,(target == APP_STORE_PAGE_A) ? " page=A\r\n" : " page=B\r\n");
	return 0;
}

uint8_t APP_Store_Valid(void){
	return store_valid;
}

uint8_t APP_Store_Is_Pending(void){
	return (uint8_t)((store_dirty || (store_valid == 0)) ? 1 : 0);
}

const char *APP_Store_Status_Text(void){
	return APP_Store_Is_Pending() ? "待保存" : "已保存";
}

void APP_Store_Mark_Dirty(void){
	if(store_loading){
		return;
	}
	store_dirty = 1;
	dirty_ms = SYSTICK_Get_Ms();
}

//周期任务（500ms）：改动去抖 2s；无改动时每 10 分钟保存一次时间
void APP_Store_Poll(void){
	uint32_t now = SYSTICK_Get_Ms();

	if(store_loading){
		return;
	}

	if(store_dirty){
		if((now - dirty_ms) >= APP_STORE_SAVE_DELAY_MS){
			(void)APP_Store_Save_Now();
		}
		return;
	}

	if((now - last_save_ms) >= APP_STORE_TIME_SAVE_MS){
		if(APP_Clock_Get_Sec() != store_record.clock_sec){
			(void)APP_Store_Save_Now();
		}else{
			last_save_ms = now;
		}
	}
}

const app_store_record_struct *APP_Store_Get(void){
	return &store_record;
}

//当前生效的是哪一页：诊断口与诊断视图用来判断 A/B 轮换是否正常
char APP_Store_Active_Page(void){
	return (active_addr == APP_STORE_PAGE_A) ? 'A' : 'B';
}
