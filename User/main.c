#include "gd32h7xx.h"
#include "led.h"
#include "key.h"
#include "buzzer.h"
#include "usart.h"
#include "systick.h"
#include "sdram.h"
#include "mpu.h"
#include "pwm.h"
#include "can_bus.h"
#include "vehicle_state.h"
#include "ui_test.h"
#include "lvgl.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"

static uint8_t led2_on = 0;
static uint8_t led3_on = 0;

//消费按键事件：SW3 调温度、SW4 调风量，每次调整发一帧 0x201
static void APP_Key_Process(void){
	uint8_t id;
	uint8_t ev;

	while(KEY_Event_Get(&id,&ev)){
		if(ev == KEY_EVENT_SHORT){
			BUZZER_Beep(60);//按键提示音
			if(id == KEY_ID_SW3){
				led2_on = (uint8_t)(led2_on ? 0 : 1);
				LED_Set(LED_ID_2,led2_on);
				Vehicle_State_Temp_Step(1);//温度 +0.5℃
				Vehicle_State_Send_AC();
			}else{
				led3_on = (uint8_t)(led3_on ? 0 : 1);
				LED_Set(LED_ID_3,led3_on);
				Vehicle_State_Fan_Step(1);//风量 +1，7 后回到 1
				Vehicle_State_Send_AC();
			}
		}else if(ev == KEY_EVENT_LONG){
			BUZZER_Beep(200);//长按提示音
			LED_Set(LED_ID_1,1);
		}else{
			LED_Set(LED_ID_1,0);
		}
	}
}

int main(void)
{
	uint32_t last_refresh = 0;
	uint8_t can_ret;

	MPU_Config();//最先执行：配好非缓存区与缓存，再访问 SDRAM
	nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0);//4 位抢占优先级、0 位子优先级
	LED_Config();
	KEY_Config();
	BUZZER_Config();
	USART_Config();

	usart_SendString(USART0,"\r\n[1] usart ok\r\n");
	usart_SendString(USART0,"[2] sysclk=");
	usart_SendUint(USART0,rcu_clock_freq_get(CK_SYS) / 1000000);
	usart_SendString(USART0,"MHz\r\n");

	SYSTICK_Config();//SysTick 1ms 时基：中断只置标志，主循环消费
	PWM_Config();//TIMER40_CH1 输出 PWM 到 LED1(PD11)
	SYSTICK_Task_Add(KEY_Scan_10ms,10);//按键去抖与长短按判定
	SYSTICK_Task_Add(BUZZER_Task,10);//蜂鸣器到点关断
	usart_SendString(USART0,"[3] systick/pwm ok\r\n");

	can_ret = CAN_Bus_Config();//CAN2：PD12/PD13，500kbps，HXTAL 时钟源
	usart_SendString(USART0,"[can] init=");
	usart_SendUint(USART0,can_ret);
	usart_SendString(USART0,"\r\n");

	Vehicle_State_Init();
	SYSTICK_Task_Add(Vehicle_State_Poll,10);//10ms 收帧与超时判定

	SDRAM_Config();//外部 SDRAM：末 4MB 用作显存与 LVGL 内存池
	usart_SendString(USART0,"[4] sdram init ok\r\n");

	lv_init();//LVGL 内核初始化，对象池落在 SDRAM 末 4MB 内
	lv_port_disp_init();//显示移植层：TLI 图层0 显存 + IPA 搬运
	UI_Test_Create();//Day1 最小测试页：色块 + 计数按钮 + 焦点组
	usart_SendString(USART0,"[5] lvgl display ok\r\n");

	lv_port_indev_init();//触摸移植层：GT1158 走硬件 I2C2 作为 LVGL 输入设备
	usart_SendString(USART0,"[6] lvgl indev ok\r\n");

	usart_SendString(USART0,"[7] app ready\r\n");

	while(1){
		uint32_t now = SYSTICK_Get_Ms();
		if((now - last_refresh) >= 50){//50ms 节流：只刷当前页，避免多控件同时重绘撕裂
			last_refresh = now;
			lv_timer_handler();
		}
		SYSTICK_Task_Run();//消费 SysTick 周期任务
		APP_Key_Process();//消费按键事件
	}
}
