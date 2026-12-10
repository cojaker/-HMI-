#include "key.h"
#include "systick.h"

//SW3=PA0，SW4=PD7，上拉输入，按下为低；30ms 去抖（3 次 10ms 采样一致），1s 长按
#define KEY_DEBOUNCE_CNT	3
#define KEY_LONG_MS			1000

#define KEY_EVENT_QUEUE_SIZE	8

typedef struct{
	uint8_t last_raw;	//上一次原始电平
	uint8_t stable_cnt;	//连续一致次数
	uint8_t pressed;	//去抖后的按下状态
	uint8_t long_sent;	//本次按下是否已发过长按事件
	uint32_t press_ms;	//按下时刻
}key_state_t;

typedef struct{
	uint8_t id;
	uint8_t event;
}key_event_t;

static key_state_t keys[2];
static key_event_t event_queue[KEY_EVENT_QUEUE_SIZE];
static uint8_t event_head = 0;
static uint8_t event_tail = 0;

//事件入队，队列满则丢弃新事件
static void KEY_Push(uint8_t id,uint8_t event){
	uint8_t next = (uint8_t)((event_tail + 1) % KEY_EVENT_QUEUE_SIZE);

	if(next == event_head){
		return;
	}
	event_queue[event_tail].id = id;
	event_queue[event_tail].event = event;
	event_tail = next;
}

//取一个事件，返回 0 表示队列空
uint8_t KEY_Event_Get(uint8_t *id,uint8_t *event){
	if(event_head == event_tail){
		return 0;
	}
	*id = event_queue[event_head].id;
	*event = event_queue[event_head].event;
	event_head = (uint8_t)((event_head + 1) % KEY_EVENT_QUEUE_SIZE);
	return 1;
}

void KEY_Config(void){
	rcu_periph_clock_enable(RCU_GPIOA);
	rcu_periph_clock_enable(RCU_GPIOD);

	gpio_mode_set(GPIOA,GPIO_MODE_INPUT,GPIO_PUPD_PULLUP,GPIO_PIN_0);
	gpio_mode_set(GPIOD,GPIO_MODE_INPUT,GPIO_PUPD_PULLUP,GPIO_PIN_7);
}

//读一个按键的原始电平：返回 1 表示按下
static uint8_t KEY_Read_Raw(uint8_t id){
	if(id == KEY_ID_SW3){
		return (gpio_input_bit_get(GPIOA,GPIO_PIN_0) == RESET) ? 1 : 0;
	}
	return (gpio_input_bit_get(GPIOD,GPIO_PIN_7) == RESET) ? 1 : 0;
}

//每 10ms 调用一次：去抖、判长短按、事件入队
void KEY_Scan_10ms(void){
	uint8_t i;
	uint8_t raw;

	for(i = 0; i < 2; i++){
		raw = KEY_Read_Raw(i);

		if(raw != keys[i].last_raw){
			keys[i].last_raw = raw;
			keys[i].stable_cnt = 0;
			continue;
		}

		if(keys[i].stable_cnt < KEY_DEBOUNCE_CNT){
			keys[i].stable_cnt++;
		}
		if(keys[i].stable_cnt < KEY_DEBOUNCE_CNT){
			continue;
		}

		//电平稳定 30ms 后提交状态变化
		if((raw == 1) && (keys[i].pressed == 0)){
			keys[i].pressed = 1;
			keys[i].press_ms = SYSTICK_Get_Ms();
			keys[i].long_sent = 0;
		}else if((raw == 0) && (keys[i].pressed == 1)){
			keys[i].pressed = 0;
			if(keys[i].long_sent == 0){
				KEY_Push(i,KEY_EVENT_SHORT);
			}
			KEY_Push(i,KEY_EVENT_RELEASE);
		}

		//按住满 1s 立即发长按事件，只发一次
		if((keys[i].pressed == 1) && (keys[i].long_sent == 0)){
			if((SYSTICK_Get_Ms() - keys[i].press_ms) >= KEY_LONG_MS){
				keys[i].long_sent = 1;
				KEY_Push(i,KEY_EVENT_LONG);
			}
		}
	}
}
