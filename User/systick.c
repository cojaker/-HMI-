#include "systick.h"
#include "lvgl.h"

//周期任务：中断里只倒计数并置标志，主循环消费标志执行
typedef struct{
	void (*task)(void);	//任务函数
	uint16_t period;	//任务周期(ms)
	uint16_t count;		//剩余时间(ms)
	uint8_t flag;		//到期标志
}systick_task_struct;

static systick_task_struct task_list[SYSTICK_TASK_MAX];	//周期任务表
static uint8_t task_count = 0;				//已注册任务数
static volatile uint32_t ms_tick = 0;			//上电以来的毫秒数

//SysTick 配成 1ms 中断：裸机非阻塞调度的唯一时基
void SYSTICK_Config(void){
	if(SysTick_Config(SystemCoreClock / 1000)){
		while(1);	//配置失败直接停住，避免带病运行
	}
	NVIC_SetPriority(SysTick_IRQn,15);	//最低优先级，不抢占任何业务中断
}

//注册周期任务，period_ms 为执行周期
void SYSTICK_Task_Add(void (*task)(void),uint16_t period_ms){
	if((task == 0) || (period_ms == 0) || (task_count >= SYSTICK_TASK_MAX)){
		return;
	}
	task_list[task_count].task = task;
	task_list[task_count].period = period_ms;
	task_list[task_count].count = period_ms;
	task_list[task_count].flag = 0;
	task_count++;
}

//1ms 中断服务程序调用：只做计数与置标志，不做任何耗时操作
void SYSTICK_1ms_Handler(void){
	uint8_t i;

	ms_tick++;
	lv_tick_inc(1);	//给 LVGL 提供 1ms 时基

	for(i = 0; i < task_count; i++){
		if(task_list[i].count > 0){
			task_list[i].count--;
		}
		if(task_list[i].count == 0){
			task_list[i].count = task_list[i].period;
			task_list[i].flag = 1;
		}
	}
}

//主循环调用：执行所有到期任务，执行后清标志
void SYSTICK_Task_Run(void){
	uint8_t i;

	for(i = 0; i < task_count; i++){
		if(task_list[i].flag){
			task_list[i].flag = 0;
			task_list[i].task();
		}
	}
}

//返回上电以来的毫秒数，供去抖、超时、节流等逻辑计时
uint32_t SYSTICK_Get_Ms(void){
	return ms_tick;
}
