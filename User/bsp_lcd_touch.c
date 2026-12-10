#include "bsp_lcd_touch.h"
#include "i2c_touch.h"
#include "usart.h"
#include "systick.h"

//GT1158 触摸：RST=PB1，INT=PH6，SCL=PH7，SDA=PH8（硬件 I2C2，AF4）
#define TOUCH_RST_PORT	GPIOB
#define TOUCH_RST_PIN	GPIO_PIN_1
#define TOUCH_INT_PORT	GPIOH
#define TOUCH_INT_PIN	GPIO_PIN_6

//汇顶 GT9xx 系列寄存器
#define GT_REG_ID		0x8140	//产品 ID，4 字节
#define GT_REG_STATUS	0x814E	//bit7 数据就绪，bit3~0 触点数
#define GT_REG_POINT	0x8150	//第一个触点数据，8 字节

#define TOUCH_HOLD_TIMEOUT_MS	3000	//无新数据时最多保持按下 3s，防止抬手事件丢失后一直按住

static uint8_t touch_addr = 0;		//探测成功后记录实际地址
static uint8_t touch_down = 0;		//当前是否处于按下状态
static uint32_t touch_down_ms = 0;	//最近一次按下有效的时刻
static uint16_t touch_last_x = 0;	//最近一次有效坐标
static uint16_t touch_last_y = 0;

//粗略软件延时，复位时序只要求最小值
static void TOUCH_Delay(volatile uint32_t count){
	while(count--){
		__NOP();
	}
}

static void TOUCH_Gpio_Init(void){
	rcu_periph_clock_enable(RCU_GPIOB);
	rcu_periph_clock_enable(RCU_GPIOH);

	//RST 推挽输出，默认拉低
	gpio_mode_set(TOUCH_RST_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,TOUCH_RST_PIN);
	gpio_output_options_set(TOUCH_RST_PORT,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,TOUCH_RST_PIN);
	gpio_bit_reset(TOUCH_RST_PORT,TOUCH_RST_PIN);

	//INT 复位期间做输出，用来选择 I2C 地址
	gpio_mode_set(TOUCH_INT_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,TOUCH_INT_PIN);
	gpio_output_options_set(TOUCH_INT_PORT,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,TOUCH_INT_PIN);
}

//完整复位时序：INT 电平在 RST 上升沿被芯片采样，决定 I2C 地址
static void TOUCH_Reset(uint8_t int_level){
	gpio_mode_set(TOUCH_INT_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,TOUCH_INT_PIN);
	if(int_level){
		gpio_bit_set(TOUCH_INT_PORT,TOUCH_INT_PIN);
	}else{
		gpio_bit_reset(TOUCH_INT_PORT,TOUCH_INT_PIN);
	}

	gpio_bit_reset(TOUCH_RST_PORT,TOUCH_RST_PIN);
	TOUCH_Delay(1200000);//约 10ms
	gpio_bit_set(TOUCH_RST_PORT,TOUCH_RST_PIN);
	TOUCH_Delay(1200000);

	//复位完成后 INT 改为输入，释放给芯片驱动
	gpio_mode_set(TOUCH_INT_PORT,GPIO_MODE_INPUT,GPIO_PUPD_PULLUP,TOUCH_INT_PIN);
	TOUCH_Delay(6000000);//约 50ms，等芯片启动完成
}

//读 4 字节产品 ID 判断该地址是否有芯片应答
static uint8_t TOUCH_Probe(uint8_t addr){
	uint8_t id[4] = {0};

	if(I2C_Touch_Read_Reg(addr,GT_REG_ID,id,4)){
		return 1;
	}
	if(id[0] < 0x20 || id[0] > 0x7E || id[1] < 0x20 || id[1] > 0x7E){
		return 1;
	}

	usart_SendString(USART0,"touch id=");
	usart_SendByte(USART0,id[0]);
	usart_SendByte(USART0,id[1]);
	usart_SendByte(USART0,id[2]);
	usart_SendByte(USART0,id[3]);
	usart_SendString(USART0,"\r\n");
	return 0;
}

//触摸芯片初始化：两种复位电平各试一次，返回 0 表示成功
uint8_t TOUCH_Config(void){
	TOUCH_Gpio_Init();
	I2C_Touch_Init();

	//INT 低电平复位 → 期望地址 0x5D
	TOUCH_Reset(0);
	if(TOUCH_Probe(TOUCH_I2C_ADDR_5D) == 0){
		touch_addr = TOUCH_I2C_ADDR_5D;
		return 0;
	}

	//INT 高电平复位 → 期望地址 0x14
	TOUCH_Reset(1);
	if(TOUCH_Probe(TOUCH_I2C_ADDR_14) == 0){
		touch_addr = TOUCH_I2C_ADDR_14;
		return 0;
	}

	touch_addr = 0;
	return 1;
}

//读一个触点：按下状态保持到芯片给出抬手事件，避免两次轮询之间丢失点击
uint8_t TOUCH_Scan(uint16_t *x,uint16_t *y){
	uint8_t status = 0;
	uint8_t buf[8] = {0};
	uint8_t clear = 0;
	uint16_t rx;
	uint16_t ry;

	if(touch_addr == 0){
		return 0;
	}

	if(I2C_Touch_Read_Reg(touch_addr,GT_REG_STATUS,&status,1)){
		return touch_down;//读失败时保持原状态，等总线恢复
	}

	//没有新数据：保持上一次的按下状态，超时才强制松开
	if((status & 0x80) == 0){
		if(touch_down){
			if((SYSTICK_Get_Ms() - touch_down_ms) > TOUCH_HOLD_TIMEOUT_MS){
				touch_down = 0;
				return 0;
			}
			*x = touch_last_x;
			*y = touch_last_y;
			return 1;
		}
		return 0;
	}

	//有新数据且触点数为 0：抬手
	if((status & 0x0FU) == 0){
		I2C_Touch_Write_Reg(touch_addr,GT_REG_STATUS,&clear,1);
		touch_down = 0;
		return 0;
	}

	//GT1158 触点格式：[0..1]=X 低/高  [2..3]=Y 低/高  [4..5]=面积
	if(I2C_Touch_Read_Reg(touch_addr,GT_REG_POINT,buf,8)){
		I2C_Touch_Write_Reg(touch_addr,GT_REG_STATUS,&clear,1);
		return touch_down;
	}
	//读完必须写 0 清状态，否则不会再产生新数据
	I2C_Touch_Write_Reg(touch_addr,GT_REG_STATUS,&clear,1);

	//12 位分辨率合并：低字节在前，高 4 位有效
	rx = (uint16_t)((buf[0] | ((uint16_t)buf[1] << 8)) & 0x0FFFU);
	ry = (uint16_t)((buf[2] | ((uint16_t)buf[3] << 8)) & 0x0FFFU);

	//坐标范围与屏幕一致，越界做裁剪
	if(rx >= 480){
		rx = 479;
	}
	if(ry >= 272){
		ry = 271;
	}

	touch_last_x = rx;
	touch_last_y = ry;
	touch_down_ms = SYSTICK_Get_Ms();
	touch_down = 1;

	*x = rx;
	*y = ry;
	return 1;
}

//LVGL 移植层接口：lv_port_indev_template.c 调用这两个函数
void LCD_Touch_Config(void){
	TOUCH_Config();
}

//读触摸坐标，返回 1 表示按下，坐标单位为像素
uint8_t GTP_Execu(int32_t *x,int32_t *y){
	uint16_t tx;
	uint16_t ty;

	if(TOUCH_Scan(&tx,&ty)){
		*x = (int32_t)tx;
		*y = (int32_t)ty;
		return 1;
	}
	return 0;
}
