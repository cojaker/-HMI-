#include "led.h"
#include "pwm.h"

//三颗 LED 都是低电平点亮：LED1=PD11（PWM），LED2=PF7，LED3=PD4
void LED_Config(void){
	rcu_periph_clock_enable(RCU_GPIOD);
	rcu_periph_clock_enable(RCU_GPIOF);

	//LED1 与 LED3 在 GPIOD
	gpio_mode_set(GPIOD,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,GPIO_PIN_11 | GPIO_PIN_4);
	gpio_output_options_set(GPIOD,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,GPIO_PIN_11 | GPIO_PIN_4);
	gpio_bit_set(GPIOD,GPIO_PIN_11 | GPIO_PIN_4);//默认输出高，灯灭

	//LED2 在 GPIOF
	gpio_mode_set(GPIOF,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,GPIO_PIN_7);
	gpio_output_options_set(GPIOF,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,GPIO_PIN_7);
	gpio_bit_set(GPIOF,GPIO_PIN_7);
}

//on=1 点亮，on=0 熄灭；LED1 走 PWM 占空比，其余直接拉引脚
void LED_Set(uint8_t id,uint8_t on){
	switch(id){
		case LED_ID_1:
			PWM_Set_Duty(on ? 100 : 0);
			break;
		case LED_ID_2:
			if(on){
				gpio_bit_reset(GPIOF,GPIO_PIN_7);
			}else{
				gpio_bit_set(GPIOF,GPIO_PIN_7);
			}
			break;
		case LED_ID_3:
			if(on){
				gpio_bit_reset(GPIOD,GPIO_PIN_4);
			}else{
				gpio_bit_set(GPIOD,GPIO_PIN_4);
			}
			break;
		default:
			break;
	}
}
