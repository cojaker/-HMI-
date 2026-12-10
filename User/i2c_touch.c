#include "i2c_touch.h"

//触摸屏硬件 I2C2：SCL=PH7，SDA=PH8，复用 AF4，开漏输出
//GD32H7 的 I2C 为 v2 架构（TIMINGR），时序参数取官方 EVAL 例程值（约 100kHz）
#define I2C_TOUCH_PERIPH	I2C2
#define I2C_TOUCH_PORT		GPIOH
#define I2C_TOUCH_SCL_PIN	GPIO_PIN_7
#define I2C_TOUCH_SDA_PIN	GPIO_PIN_8

#define I2C_TOUCH_TIMEOUT	200000

static void I2C_Touch_Delay(void){
	volatile uint32_t i;
	for(i = 0; i < 60; i++){
		__NOP();
	}
}

//等待标志位置位，超时返回 1
static uint8_t I2C_Touch_Wait_Flag(uint32_t flag){
	volatile uint32_t timeout = I2C_TOUCH_TIMEOUT;

	while((RESET == i2c_flag_get(I2C_TOUCH_PERIPH,flag)) && (timeout > 0)){
		timeout--;
	}
	return (timeout > 0) ? 0 : 1;
}

//等待总线空闲，超时返回 1
static uint8_t I2C_Touch_Wait_Idle(void){
	volatile uint32_t timeout = I2C_TOUCH_TIMEOUT;

	while((SET == i2c_flag_get(I2C_TOUCH_PERIPH,I2C_FLAG_I2CBSY)) && (timeout > 0)){
		timeout--;
	}
	return (timeout > 0) ? 0 : 1;
}

//外设参数配置：时钟源 64MHz 分频，约 100kHz
static void I2C_Touch_Periph_Config(void){
	rcu_i2c_clock_config(IDX_I2C2,RCU_I2CSRC_IRC64MDIV);
	i2c_timing_config(I2C_TOUCH_PERIPH,0x0,0x6,0);
	i2c_master_clock_config(I2C_TOUCH_PERIPH,0x26,0x73);
	i2c_enable(I2C_TOUCH_PERIPH);
}

//引脚切回复用开漏
static void I2C_Touch_Pins_AF(void){
	gpio_af_set(I2C_TOUCH_PORT,GPIO_AF_4,I2C_TOUCH_SCL_PIN | I2C_TOUCH_SDA_PIN);
	gpio_mode_set(I2C_TOUCH_PORT,GPIO_MODE_AF,GPIO_PUPD_PULLUP,I2C_TOUCH_SCL_PIN | I2C_TOUCH_SDA_PIN);
	gpio_output_options_set(I2C_TOUCH_PORT,GPIO_OTYPE_OD,GPIO_OSPEED_60MHZ,I2C_TOUCH_SCL_PIN | I2C_TOUCH_SDA_PIN);
}

//总线卡死恢复：把 SCL/SDA 当普通 IO，打 9 个时钟 + 停止位，再从机释放后重配外设
static void I2C_Touch_Bus_Recover(void){
	uint8_t i;

	gpio_mode_set(I2C_TOUCH_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_PULLUP,I2C_TOUCH_SCL_PIN | I2C_TOUCH_SDA_PIN);
	gpio_output_options_set(I2C_TOUCH_PORT,GPIO_OTYPE_OD,GPIO_OSPEED_60MHZ,I2C_TOUCH_SCL_PIN | I2C_TOUCH_SDA_PIN);
	gpio_bit_set(I2C_TOUCH_PORT,I2C_TOUCH_SDA_PIN);

	for(i = 0; i < 9; i++){
		gpio_bit_reset(I2C_TOUCH_PORT,I2C_TOUCH_SCL_PIN);
		I2C_Touch_Delay();
		gpio_bit_set(I2C_TOUCH_PORT,I2C_TOUCH_SCL_PIN);
		I2C_Touch_Delay();
	}
	//补一个停止位：SCL 高电平期间 SDA 由低变高
	gpio_bit_reset(I2C_TOUCH_PORT,I2C_TOUCH_SDA_PIN);
	I2C_Touch_Delay();
	gpio_bit_set(I2C_TOUCH_PORT,I2C_TOUCH_SCL_PIN);
	I2C_Touch_Delay();
	gpio_bit_set(I2C_TOUCH_PORT,I2C_TOUCH_SDA_PIN);
	I2C_Touch_Delay();

	I2C_Touch_Pins_AF();
	i2c_deinit(I2C_TOUCH_PERIPH);
	I2C_Touch_Periph_Config();
}

//起始前检查总线：卡住先恢复，再确认空闲
static uint8_t I2C_Touch_Prepare(void){
	if(I2C_Touch_Wait_Idle()){
		I2C_Touch_Bus_Recover();
		if(I2C_Touch_Wait_Idle()){
			return 1;
		}
	}
	return 0;
}

//发一个字节：等发送缓冲空 → 写数据 → 等移位完成
static uint8_t I2C_Touch_Send_Byte(uint8_t data){
	if(I2C_Touch_Wait_Flag(I2C_FLAG_TBE)){
		return 1;
	}
	i2c_data_transmit(I2C_TOUCH_PERIPH,data);
	if(I2C_Touch_Wait_Flag(I2C_FLAG_TI)){
		return 1;
	}
	return 0;
}

//等停止位产生并清标志
static uint8_t I2C_Touch_Wait_Stop(void){
	uint8_t err = I2C_Touch_Wait_Flag(I2C_FLAG_STPDET);

	if(err == 0){
		i2c_flag_clear(I2C_TOUCH_PERIPH,I2C_FLAG_STPDET);
	}
	return err;
}

//连续写寄存器：设备地址 → 两字节寄存器地址 → 数据
uint8_t I2C_Touch_Write_Reg(uint8_t addr,uint16_t reg,const uint8_t *buf,uint16_t len){
	uint16_t i;
	uint8_t err;

	if(I2C_Touch_Prepare()){
		return 1;
	}

	I2C_STAT(I2C_TOUCH_PERIPH) |= I2C_STAT_TBE;//清 TDATA
	i2c_master_addressing(I2C_TOUCH_PERIPH,(uint32_t)(addr << 1),I2C_MASTER_TRANSMIT);
	i2c_transfer_byte_number_config(I2C_TOUCH_PERIPH,(uint32_t)(len + 2));
	i2c_automatic_end_enable(I2C_TOUCH_PERIPH);//字节数到齐后硬件自动发停止位

	i2c_start_on_bus(I2C_TOUCH_PERIPH);
	err = I2C_Touch_Send_Byte((uint8_t)(reg >> 8));
	if(err == 0){
		err = I2C_Touch_Send_Byte((uint8_t)(reg & 0xFF));
	}
	for(i = 0; (i < len) && (err == 0); i++){
		err = I2C_Touch_Send_Byte(buf[i]);
	}
	if(err == 0){
		err = I2C_Touch_Wait_Stop();
	}
	return err;
}

//连续读寄存器：写寄存器地址 → 重复起始 → 切读方向 → 收满 len 字节自动停止
uint8_t I2C_Touch_Read_Reg(uint8_t addr,uint16_t reg,uint8_t *buf,uint16_t len){
	uint16_t i;
	uint8_t err;

	if(I2C_Touch_Prepare()){
		return 1;
	}

	//第一段：只发 2 字节寄存器地址，不自动结束
	I2C_STAT(I2C_TOUCH_PERIPH) |= I2C_STAT_TBE;
	i2c_master_addressing(I2C_TOUCH_PERIPH,(uint32_t)(addr << 1),I2C_MASTER_TRANSMIT);
	i2c_transfer_byte_number_config(I2C_TOUCH_PERIPH,2);
	i2c_automatic_end_disable(I2C_TOUCH_PERIPH);

	i2c_start_on_bus(I2C_TOUCH_PERIPH);
	err = I2C_Touch_Send_Byte((uint8_t)(reg >> 8));
	if(err == 0){
		err = I2C_Touch_Send_Byte((uint8_t)(reg & 0xFF));
	}
	if(err == 0){
		err = I2C_Touch_Wait_Flag(I2C_FLAG_TC);//等地址段发完
	}

	//第二段：重复起始，切读方向；reload 打开再关，与官方例程一致
	if(err == 0){
		i2c_master_addressing(I2C_TOUCH_PERIPH,(uint32_t)((addr << 1) | 0x01),I2C_MASTER_RECEIVE);
		i2c_reload_enable(I2C_TOUCH_PERIPH);
		i2c_transfer_byte_number_config(I2C_TOUCH_PERIPH,len);
		i2c_reload_disable(I2C_TOUCH_PERIPH);
		i2c_automatic_end_enable(I2C_TOUCH_PERIPH);
		i2c_start_on_bus(I2C_TOUCH_PERIPH);
	}
	if(err == 0){
		err = I2C_Touch_Wait_Flag(I2C_FLAG_TBE);
	}
	for(i = 0; (i < len) && (err == 0); i++){
		if(I2C_Touch_Wait_Flag(I2C_FLAG_RBNE)){
			err = 1;
		}
		if(err == 0){
			buf[i] = (uint8_t)i2c_data_receive(I2C_TOUCH_PERIPH);
		}
	}
	if(err == 0){
		err = I2C_Touch_Wait_Stop();
	}
	return err;
}

//I2C2 初始化
void I2C_Touch_Init(void){
	rcu_periph_clock_enable(RCU_GPIOH);
	rcu_periph_clock_enable(RCU_I2C2);

	I2C_Touch_Pins_AF();
	i2c_deinit(I2C_TOUCH_PERIPH);
	I2C_Touch_Periph_Config();
}
