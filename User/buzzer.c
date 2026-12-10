#include "buzzer.h"
#include "systick.h"

//PB0 经 NPN 三极管驱动有源蜂鸣器：输出高电平导通发声
#define BUZZER_PORT	GPIOB
#define BUZZER_PIN	GPIO_PIN_0

static uint8_t buzzer_on = 0;
static uint32_t buzzer_off_ms = 0;

void BUZZER_Config(void){
	rcu_periph_clock_enable(RCU_GPIOB);

	gpio_mode_set(BUZZER_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,BUZZER_PIN);
	gpio_output_options_set(BUZZER_PORT,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,BUZZER_PIN);
	gpio_bit_reset(BUZZER_PORT,BUZZER_PIN);
}

void BUZZER_On(void){
	gpio_bit_set(BUZZER_PORT,BUZZER_PIN);
}

void BUZZER_Off(void){
	gpio_bit_reset(BUZZER_PORT,BUZZER_PIN);
	buzzer_on = 0;
}

//非阻塞蜂鸣：只记录结束时刻，由 BUZZER_Task 负责关断
void BUZZER_Beep(uint16_t ms){
	BUZZER_On();
	buzzer_on = 1;
	buzzer_off_ms = SYSTICK_Get_Ms() + ms;
}

//每 10ms 调用一次：到点关断
void BUZZER_Task(void){
	if((buzzer_on != 0) && ((int32_t)(SYSTICK_Get_Ms() - buzzer_off_ms) >= 0)){
		BUZZER_Off();
	}
}
