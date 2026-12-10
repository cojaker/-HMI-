#include "i2c_soft.h"

//触摸屏 I2C：SCL=PH7，SDA=PH8，开漏输出 + 外部 10K 上拉
#define I2C_PORT	GPIOH
#define I2C_SCL_PIN	GPIO_PIN_7
#define I2C_SDA_PIN	GPIO_PIN_8

static void I2C_Delay(void){
	__IO uint32_t i;
	for(i = 0; i < 400; i++){//约 50kHz，兼顾长排线的上升沿
	}
}

static void SCL_H(void){ gpio_bit_set(I2C_PORT,I2C_SCL_PIN); }
static void SCL_L(void){ gpio_bit_reset(I2C_PORT,I2C_SCL_PIN); }
static void SDA_H(void){ gpio_bit_set(I2C_PORT,I2C_SDA_PIN); }
static void SDA_L(void){ gpio_bit_reset(I2C_PORT,I2C_SDA_PIN); }

//读 SDA：先切成输入，读完再切回开漏输出
static uint8_t SDA_Read(void){
	uint8_t level;

	gpio_mode_set(I2C_PORT,GPIO_MODE_INPUT,GPIO_PUPD_PULLUP,I2C_SDA_PIN);
	__NOP();
	__NOP();
	level = (uint8_t)gpio_input_bit_get(I2C_PORT,I2C_SDA_PIN);
	gpio_mode_set(I2C_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_PULLUP,I2C_SDA_PIN);
	gpio_output_options_set(I2C_PORT,GPIO_OTYPE_OD,GPIO_OSPEED_100_220MHZ,I2C_SDA_PIN);
	return level;
}

//起始信号：SCL 高电平期间 SDA 由高变低
static void I2C_Start(void){
	SDA_H();
	SCL_H();
	I2C_Delay();
	SDA_L();
	I2C_Delay();
	SCL_L();
	I2C_Delay();
}

//停止信号：SCL 高电平期间 SDA 由低变高
static void I2C_Stop(void){
	SDA_L();
	SCL_H();
	I2C_Delay();
	SDA_H();
	I2C_Delay();
}

//写一个字节，返回从机应答：0 应答，1 无应答
static uint8_t I2C_Write_Byte(uint8_t data){
	uint8_t i;
	uint8_t ack;

	for(i = 0; i < 8; i++){
		if(data & 0x80){
			SDA_H();
		}else{
			SDA_L();
		}
		data <<= 1;
		I2C_Delay();
		SCL_H();
		I2C_Delay();
		SCL_L();
	}
	SDA_H();
	I2C_Delay();
	SCL_H();
	I2C_Delay();
	ack = SDA_Read();
	SCL_L();
	I2C_Delay();
	return ack;
}

//读一个字节，ack=0 发送应答，ack=1 发送非应答
static uint8_t I2C_Read_Byte(uint8_t ack){
	uint8_t i;
	uint8_t data = 0;

	SDA_H();
	for(i = 0; i < 8; i++){
		data <<= 1;
		SCL_H();
		I2C_Delay();
		if(SDA_Read()){
			data |= 0x01;
		}
		SCL_L();
		I2C_Delay();
	}
	if(ack){
		SDA_H();
	}else{
		SDA_L();
	}
	I2C_Delay();
	SCL_H();
	I2C_Delay();
	SCL_L();
	I2C_Delay();
	SDA_H();
	return data;
}

void I2C_Soft_Init(void){
	rcu_periph_clock_enable(RCU_GPIOH);

	gpio_mode_set(I2C_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_PULLUP,I2C_SCL_PIN);
	gpio_output_options_set(I2C_PORT,GPIO_OTYPE_OD,GPIO_OSPEED_100_220MHZ,I2C_SCL_PIN);
	gpio_mode_set(I2C_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_PULLUP,I2C_SDA_PIN);
	gpio_output_options_set(I2C_PORT,GPIO_OTYPE_OD,GPIO_OSPEED_100_220MHZ,I2C_SDA_PIN);

	SCL_H();
	SDA_H();
}

//写寄存器：先发设备地址+寄存器地址，再连续写数据
uint8_t I2C_Soft_Write_Reg(uint8_t addr,uint16_t reg,const uint8_t *buf,uint16_t len){
	uint16_t i;

	I2C_Start();
	if(I2C_Write_Byte((uint8_t)(addr << 1))){ I2C_Stop(); return 1; }
	if(I2C_Write_Byte((uint8_t)(reg >> 8))){ I2C_Stop(); return 1; }
	if(I2C_Write_Byte((uint8_t)(reg & 0xFF))){ I2C_Stop(); return 1; }
	for(i = 0; i < len; i++){
		if(I2C_Write_Byte(buf[i])){ I2C_Stop(); return 1; }
	}
	I2C_Stop();
	return 0;
}

//读寄存器：写地址后重新起始，读 len 个字节
uint8_t I2C_Soft_Read_Reg(uint8_t addr,uint16_t reg,uint8_t *buf,uint16_t len){
	uint16_t i;

	I2C_Start();
	if(I2C_Write_Byte((uint8_t)(addr << 1))){ I2C_Stop(); return 1; }
	if(I2C_Write_Byte((uint8_t)(reg >> 8))){ I2C_Stop(); return 1; }
	if(I2C_Write_Byte((uint8_t)(reg & 0xFF))){ I2C_Stop(); return 1; }

	I2C_Start();
	if(I2C_Write_Byte((uint8_t)((addr << 1) | 0x01))){ I2C_Stop(); return 1; }
	for(i = 0; i < len; i++){
		buf[i] = I2C_Read_Byte((i == (len - 1)) ? 1 : 0);
	}
	I2C_Stop();
	return 0;
}
