#include "usart.h"


void USART_Config(){
	
	//打开使能外设时钟
	rcu_periph_clock_enable(RCU_GPIOA);
	rcu_periph_clock_enable(RCU_USART0);
	
	//配置GPIO端口模式
	gpio_af_set(GPIOA,GPIO_AF_7,GPIO_PIN_9);
	gpio_mode_set(GPIOA,GPIO_MODE_AF,GPIO_PUPD_NONE,GPIO_PIN_9);
	gpio_output_options_set(GPIOA,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,GPIO_PIN_9);
	
	gpio_af_set(GPIOA,GPIO_AF_7,GPIO_PIN_10);
	gpio_mode_set(GPIOA,GPIO_MODE_AF,GPIO_PUPD_PULLUP,GPIO_PIN_10);
	gpio_output_options_set(GPIOA,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,GPIO_PIN_10);
	
	//配置串口
	usart_deinit(USART0);
	usart_baudrate_set(USART0,115200);//波特率
	usart_word_length_set(USART0,USART_WL_8BIT);//字长
	usart_parity_config(USART0,USART_PM_NONE);//校验位
	usart_stop_bit_set(USART0,USART_STB_1BIT);//停止位
	usart_transmit_config(USART0,USART_TRANSMIT_ENABLE);//发送位使能
	usart_receive_config(USART0,USART_RECEIVE_ENABLE);//接受位使能
	usart_hardware_flow_rts_config(USART0,USART_RTS_DISABLE);//配置硬件流控制RTS关
	usart_hardware_flow_cts_config(USART0,USART_CTS_DISABLE);//配置硬件流控制CTS关
	
	//使能接收非空中断
	usart_interrupt_enable(USART0,USART_INT_RFNE);
	
	//配置优先级
	nvic_irq_enable(USART0_IRQn,2,0);
	
	//使能通道
	usart_enable(USART0);
}

void usart_SendByte(uint32_t usart_periph,uint8_t ch){
	usart_data_transmit(usart_periph,ch);
	while(usart_flag_get(usart_periph,USART_FLAG_TBE) == RESET);
}

void usart_SendString(uint32_t usart_periph,const char *str){
	while(*str != '\0'){//逐个字符发送，直到遇到字符串结束符
		usart_SendByte(usart_periph,(uint8_t)*str);
		str++;
	}
	while(usart_flag_get(usart_periph,USART_FLAG_TC) == RESET);//等待最后一个字节真正发送完成，TC 置位后返回
}

//十进制发送无符号整数，仅用于调试打点
void usart_SendUint(uint32_t usart_periph,uint32_t num){
	char buf[11];
	int8_t i = 0;

	if(num == 0){
		usart_SendByte(usart_periph,'0');
		return;
	}
	while((num > 0) && (i < 10)){
		buf[i++] = (char)('0' + (num % 10));
		num /= 10;
	}
	while(i > 0){
		usart_SendByte(usart_periph,(uint8_t)buf[--i]);
	}
}

void USART0_IRQHandler(){
	uint8_t Res;
	if(usart_interrupt_flag_get(USART0,USART_INT_FLAG_RBNE) != RESET){
	  Res = usart_data_receive(USART0);
		usart_data_transmit(USART0,Res);
	}
}
