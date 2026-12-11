#include "alarm_manager.h"
#include "vehicle_state.h"
#include "app_clock.h"
#include "systick.h"
#include "buzzer.h"

#define ALARM_ON_POLLS			2		//连续 2 次（500ms×2=1s）满足才置活动
#define ALARM_OFF_POLLS			2		//连续 2 次不满足才恢复
#define ALARM_BEEP_PERIOD_MS	2000U

typedef struct{
	uint8_t active;
	uint8_t acked;
	uint8_t on_cnt;
	uint8_t off_cnt;
}alarm_item_struct;

static alarm_item_struct items[ALARM_ID_COUNT];
static alarm_record_struct history[ALARM_HISTORY_MAX];
static uint8_t hist_count = 0;
static uint8_t hist_head = 0;
static uint8_t muted = 0;
static uint32_t beep_ms = 0;

static const char *alarm_name[ALARM_ID_COUNT] =
{
	"过温告警",
	"低压告警",
	"CAN 通信超时"
};

//写一条历史记录：12 条环形，满了覆盖最旧
static void Alarm_Record(alarm_id_enum id,alarm_event_enum event){
	history[hist_head].id = (uint8_t)id;
	history[hist_head].event = (uint8_t)event;
	history[hist_head].sec_of_day = APP_Clock_Get_Sec();
	hist_head = (uint8_t)((hist_head + 1) % ALARM_HISTORY_MAX);
	if(hist_count < ALARM_HISTORY_MAX){
		hist_count++;
	}
}

void Alarm_Manager_Init(void){
	uint8_t i;

	for(i = 0; i < ALARM_ID_COUNT; i++){
		items[i].active = 0;
		items[i].acked = 0;
		items[i].on_cnt = 0;
		items[i].off_cnt = 0;
	}
	hist_count = 0;
	hist_head = 0;
	muted = 0;
	beep_ms = 0;
}

//采集三路告警条件：过温读实温，低压读故障位，CAN 超时读链路状态
static void Alarm_Collect(uint8_t *cond){
	const vehicle_state_struct *v = Vehicle_State_Get();
	int16_t real_x2 = 0;

	if(v->body_valid){
		real_x2 = CAN_Proto_RealTemp_To_X2(v->body.real_temp_raw);
	}

	cond[ALARM_ID_OVER_TEMP] = (uint8_t)((v->body_valid && (real_x2 > ALARM_OVER_TEMP_X2)) ? 1 : 0);
	cond[ALARM_ID_LOW_VOLT] = (uint8_t)((v->body_valid && (v->body.fault & ALARM_LOW_VOLT_BIT)) ? 1 : 0);
	cond[ALARM_ID_CAN_TIMEOUT] = v->can_timeout;
}

//周期任务（500ms）：去抖升降级、记历史、未确认时周期性提示音
void Alarm_Manager_Poll(void){
	uint8_t cond[ALARM_ID_COUNT];
	uint8_t i;
	uint32_t now;

	Alarm_Collect(cond);
	now = SYSTICK_Get_Ms();

	for(i = 0; i < ALARM_ID_COUNT; i++){
		if(cond[i]){
			items[i].off_cnt = 0;
			if(items[i].on_cnt < ALARM_ON_POLLS){
				items[i].on_cnt++;
			}
			if((items[i].active == 0) && (items[i].on_cnt >= ALARM_ON_POLLS)){
				items[i].active = 1;
				items[i].acked = 0;
				muted = 0;//新告警自动解除静音，保证能听见
				Alarm_Record((alarm_id_enum)i,ALARM_EVENT_START);
			}
		}else{
			items[i].on_cnt = 0;
			if(items[i].off_cnt < ALARM_OFF_POLLS){
				items[i].off_cnt++;
			}
			if((items[i].active != 0) && (items[i].off_cnt >= ALARM_OFF_POLLS)){
				items[i].active = 0;
				items[i].acked = 0;
				Alarm_Record((alarm_id_enum)i,ALARM_EVENT_CLEAR);
			}
		}
	}

	if((Alarm_Manager_Unacked_Count() > 0) && (muted == 0)){
		if((now - beep_ms) >= ALARM_BEEP_PERIOD_MS){
			beep_ms = now;
			BUZZER_Beep(120);
		}
	}
}

uint8_t Alarm_Manager_Level(void){
	if(Alarm_Manager_Unacked_Count() == 0){
		return 0;
	}
	if(items[ALARM_ID_OVER_TEMP].active && (items[ALARM_ID_OVER_TEMP].acked == 0)){
		return 3;
	}
	if(items[ALARM_ID_LOW_VOLT].active && (items[ALARM_ID_LOW_VOLT].acked == 0)){
		return 2;
	}
	return 1;
}

uint16_t Alarm_Manager_Active_Count(void){
	uint16_t count = 0;
	uint8_t i;

	for(i = 0; i < ALARM_ID_COUNT; i++){
		if(items[i].active){
			count++;
		}
	}
	return count;
}

uint16_t Alarm_Manager_Unacked_Count(void){
	uint16_t count = 0;
	uint8_t i;

	for(i = 0; i < ALARM_ID_COUNT; i++){
		if(items[i].active && (items[i].acked == 0)){
			count++;
		}
	}
	return count;
}

uint8_t Alarm_Manager_Is_Active(alarm_id_enum id){
	if(id >= ALARM_ID_COUNT){
		return 0;
	}
	return items[id].active;
}

uint8_t Alarm_Manager_Is_Acked(alarm_id_enum id){
	if(id >= ALARM_ID_COUNT){
		return 0;
	}
	return items[id].acked;
}

const char *Alarm_Manager_Name(alarm_id_enum id){
	if(id >= ALARM_ID_COUNT){
		return "";
	}
	return alarm_name[id];
}

uint8_t Alarm_Manager_Muted(void){
	return muted;
}

void Alarm_Manager_Toggle_Mute(void){
	muted = muted ? 0U : 1U;
}

//确认全部活动告警：逐条记历史，返回本次确认条数
uint8_t Alarm_Manager_Ack_All(void){
	uint8_t count = 0;
	uint8_t i;

	for(i = 0; i < ALARM_ID_COUNT; i++){
		if(items[i].active && (items[i].acked == 0)){
			items[i].acked = 1;
			Alarm_Record((alarm_id_enum)i,ALARM_EVENT_ACK);
			count++;
		}
	}
	return count;
}

uint8_t Alarm_Manager_History_Count(void){
	return hist_count;
}

//index=0 是最新一条
const alarm_record_struct *Alarm_Manager_History(uint8_t index){
	uint8_t pos;

	if(index >= hist_count){
		return 0;
	}
	pos = (uint8_t)((hist_head + ALARM_HISTORY_MAX - 1U - index) % ALARM_HISTORY_MAX);
	return &history[pos];
}
