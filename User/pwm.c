#include "pwm.h"

//获取 TIMER40 的输入时钟：APB2 分频为 1 或 2 时等于 AHB，否则为 APB2 的 2 倍
static uint32_t PWM_Timer_Clock_Get(void){
	uint32_t ahb = rcu_clock_freq_get(CK_AHB);
	uint32_t apb2 = rcu_clock_freq_get(CK_APB2);
	
	if((apb2 == ahb) || (apb2 * 2 == ahb)){
		return ahb;
	}
	return apb2 * 2;
}

//LED1(PD11) 硬件 PWM：TIMER40_CH1 复用输出，1kHz，占空比分辨率 0.1%
//TIMER40 属于带互补输出的定时器，通道波形受主输出 POEN 控制，
//只配置通道而不使能 POEN，引脚上不会有任何波形
void PWM_Config(void){
	timer_parameter_struct tp;
	uint32_t timer_clock = PWM_Timer_Clock_Get();

	rcu_periph_clock_enable(RCU_GPIOD);
	rcu_periph_clock_enable(RCU_TIMER40);

	//TIMER40 只作 PWM 时基：计数频率 1MHz，周期 1000 → 1kHz
	timer_deinit(TIMER40);
	timer_struct_para_init(&tp);
	tp.prescaler = (uint16_t)(timer_clock / 1000000 - 1);
	tp.alignedmode = TIMER_COUNTER_EDGE;
	tp.counterdirection = TIMER_COUNTER_UP;
	tp.period = 1000 - 1;
	tp.clockdivision = TIMER_CKDIV_DIV1;
	tp.repetitioncounter = 0;
	timer_init(TIMER40,&tp);

	//PD11 复用为 TIMER40_CH1
	gpio_af_set(GPIOD,GPIO_AF_0,GPIO_PIN_11);
	gpio_mode_set(GPIOD,GPIO_MODE_AF,GPIO_PUPD_NONE,GPIO_PIN_11);
	gpio_output_options_set(GPIOD,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,GPIO_PIN_11);

	//通道配置：LED1 是低电平点亮，极性取低，占空比即亮度
	timer_oc_parameter_struct ocpara = {0};
	ocpara.outputstate = TIMER_CCX_ENABLE;//通道输出使能
	ocpara.ocpolarity = TIMER_OC_POLARITY_LOW;//低电平有效
	ocpara.ocidlestate = TIMER_OC_IDLE_STATE_HIGH;//空闲时输出高电平，灯灭
	timer_channel_output_config(TIMER40,TIMER_CH_1,&ocpara);

	//PWM 模式 0，初始占空比 0%
	timer_channel_output_mode_config(TIMER40,TIMER_CH_1,TIMER_OC_MODE_PWM0);
	timer_channel_output_pulse_value_config(TIMER40,TIMER_CH_1,0);
	timer_channel_output_shadow_config(TIMER40,TIMER_CH_1,TIMER_OC_SHADOW_ENABLE);

	//使能主输出，否则通道波形不会送到引脚
	timer_primary_output_config(TIMER40,ENABLE);
	timer_enable(TIMER40);
}

//设置 LED1 亮度：percent 取 0~100，0 最暗，100 最亮
void PWM_Set_Duty(uint8_t percent){
	if(percent > 100){
		percent = 100;
	}
	//TIMER40 周期为 1000 个计数，按百分比换算比较值
	timer_channel_output_pulse_value_config(TIMER40,TIMER_CH_1,(uint32_t)percent * 10);
}
