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
#include "app_clock.h"
#include "app_settings.h"
#include "app_log.h"
#include "alarm_manager.h"
#include "app_store.h"
#include "diag_port.h"
#include "sys_monitor.h"
#include "ui_framework.h"
#include "ui_theme.h"
#include "ui_page_aircon.h"
#include "ui_page_comfort.h"
#include "ui_page_vehicle.h"
#include "ui_page_alarm.h"
#include "ui_page_settings.h"
#include "lvgl.h"
#include "lv_port_disp_template.h"
#include "lv_port_indev_template.h"
#include <stdio.h>

static uint8_t led2_on = 0;
static uint32_t last_rx_count = 0;

//500ms：顶栏时间、链路状态、告警判定、CAN 活动灯
static void APP_UI_Tick(void){
	char buf[12];
	const vehicle_state_struct *v = Vehicle_State_Get();
	uint32_t rx_count = v->body_rx_count + v->drive_rx_count;

	APP_Clock_Format(buf,sizeof(buf));
	UI_Framework_Set_Time_Text(buf);

	if(v->can_bus_off){
		UI_Framework_Set_Status_Text("CAN 总线关闭");
	}else if(v->can_error_passive){
		UI_Framework_Set_Status_Text("CAN 错误被动");
	}else if(v->can_timeout){
		UI_Framework_Set_Status_Text("CAN 超时");
	}else if(v->can_connected){
		UI_Framework_Set_Status_Text("CAN 正常");
	}else{
		UI_Framework_Set_Status_Text("CAN 等待");
	}

	Alarm_Manager_Poll();
	UI_Framework_Set_Alarm_Level(Alarm_Manager_Level(),Alarm_Manager_Unacked_Count());

	//LED2：有新帧就翻转，作为 CAN 活动指示
	if(rx_count != last_rx_count){
		last_rx_count = rx_count;
		led2_on = led2_on ? 0U : 1U;
		LED_Set(LED_ID_2,led2_on);
	}
}

//100ms：只刷新当前页，隐藏页等切过去再刷新
static void APP_Page_Refresh(void){
	switch(UI_Framework_Current()){
		case UI_PAGE_AIRCON:
			UI_Page_Aircon_Refresh();
			break;
		case UI_PAGE_COMFORT:
			UI_Page_Comfort_Refresh();
			break;
		case UI_PAGE_VEHICLE:
			UI_Page_Vehicle_Refresh();
			break;
		case UI_PAGE_ALARM:
			UI_Page_Alarm_Refresh();
			break;
		case UI_PAGE_SETTINGS:
			UI_Page_Settings_Refresh();
			break;
		default:
			break;
	}
}

//消费按键事件：背光优先点亮、按键音可关、再交给框架按当前页分发
static void APP_Key_Process(void){
	uint8_t id;
	uint8_t ev;

	while(KEY_Event_Get(&id,&ev)){
		if(ev == KEY_EVENT_RELEASE){
			continue;
		}
		if(APP_Settings_Get()->backlight == 0){
			APP_Settings_Toggle_Backlight();
		}
		if(APP_Settings_Get()->key_beep){
			BUZZER_Beep((ev == KEY_EVENT_LONG) ? 120 : 50);
		}
		UI_Framework_Key_Input(id,ev);
	}
}

int main(void)
{
	uint32_t last_refresh = 0;
	uint8_t can_ret;
	uint8_t loop_warm = 0;

	MON_Init();//最早执行：开 DWT 时基并填栈水印，后面才能算栈剩余与主循环耗时

	MPU_Config();//最先执行：配好非缓存区与缓存，再访问 SDRAM
	nvic_priority_group_set(NVIC_PRIGROUP_PRE4_SUB0);//4 位抢占优先级、0 位子优先级
	LED_Config();
	KEY_Config();
	BUZZER_Config();
	USART_Config();
	APP_Log_Init();

	usart_SendString(USART0,"\r\n[1] usart ok\r\n");
	usart_SendString(USART0,"[2] sysclk=");
	usart_SendUint(USART0,rcu_clock_freq_get(CK_SYS) / 1000000);
	usart_SendString(USART0,"MHz\r\n");

	SYSTICK_Config();//SysTick 1ms 时基
	PWM_Config();//TIMER40_CH1 输出 PWM 到 LED1(PD11)
	SYSTICK_Task_Add(KEY_Scan_10ms,10);
	SYSTICK_Task_Add(BUZZER_Task,10);
	usart_SendString(USART0,"[3] systick/pwm ok\r\n");

	can_ret = CAN_Bus_Config();//CAN2：PD12/PD13，500kbps，HXTAL 时钟源
	usart_SendString(USART0,"[can] init=");
	usart_SendUint(USART0,can_ret);
	usart_SendString(USART0,"\r\n");

	Vehicle_State_Init();
	SYSTICK_Task_Add(Vehicle_State_Poll,10);//10ms 收帧与超时判定

	SDRAM_Config();//外部 SDRAM：末 4MB 用作显存与 LVGL 内存池
	usart_SendString(USART0,"[4] sdram init ok\r\n");

	lv_init();
	lv_port_disp_init();

	APP_Clock_Init();//软件时钟，上电 12:00:00
	APP_Settings_Init();//按键音/背光默认开
	Alarm_Manager_Init();
	APP_Store_Init();//上电恢复时间/设置/空调状态，无记录则用默认值
	UI_Framework_Init();//五页框架：顶栏/内容区/底栏
	UI_Page_Aircon_Create();//Day3 五个页面
	UI_Page_Comfort_Create();
	UI_Page_Vehicle_Create();
	UI_Page_Alarm_Create();
	UI_Page_Settings_Create();
	UI_Framework_Show(UI_PAGE_AIRCON);//页面建完后重设一次，让默认焦点生效
	usart_SendString(USART0,"[5] lvgl display ok\r\n");

	lv_port_indev_init();
	usart_SendString(USART0,"[6] lvgl indev ok\r\n");

	SYSTICK_Task_Add(APP_UI_Tick,500);//顶栏时间/链路状态/告警轮询
	SYSTICK_Task_Add(APP_Page_Refresh,100);//当前页数据刷新
	SYSTICK_Task_Add(APP_Store_Poll,500);//持久化：去抖保存与定时存时间

	DIAG_Init();//RS485 DIAG1：UART4 + PB4 方向控制
	SYSTICK_Task_Add(DIAG_Poll,10);//10ms 组行与命令解析

	usart_SendString(USART0,"[7] app ready\r\n");

	MON_Watchdog_Start();//看门狗：2047/64 分频，约 2.18s，健康才喂
	usart_SendString(USART0,"[8] fwdgt on, healthy feed\r\n");

	APP_Log_Add(APP_LOG_BOOT,0);

	MON_Reset_Loop();//初始化耗时不算进主循环统计

	while(1){
		uint32_t now = SYSTICK_Get_Ms();
		if((now - last_refresh) >= 50){
			last_refresh = now;
			lv_timer_handler();
		}
		SYSTICK_Task_Run();
		APP_Key_Process();

		//上电 3s 后再清一次：排除开机首帧全屏渲染，统计反映稳态
		if((loop_warm == 0) && (MON_Uptime_S() >= 3U)){
			loop_warm = 1;
			MON_Reset_Loop();
		}

		MON_Poll();//DWT 时基、tick 停滞、主循环耗时
		MON_Watchdog_Service();//只有 tick 在推进且主循环在跑才喂狗
	}
}
