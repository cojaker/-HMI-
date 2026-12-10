#include "sdram.h"
#include "usart.h"

/* 模式寄存器内容（IS42S16160J 数据手册） */
#define SDRAM_MODEREG_BURST_LENGTH_1				((uint16_t)0x0000)
#define SDRAM_MODEREG_BURST_TYPE_SEQUENTIAL			((uint16_t)0x0000)
#define SDRAM_MODEREG_CAS_LATENCY_3					((uint16_t)0x0030)
#define SDRAM_MODEREG_OPERATING_MODE_STANDARD		((uint16_t)0x0000)
#define SDRAM_MODEREG_WRITEBURST_MODE_SINGLE		((uint16_t)0x0200)

#define SDRAM_TIMEOUT								((uint32_t)0x0000FFFF)

//软件延时：count 每 100 约 10ms
static void SDRAM_Delay(uint32_t count){
	__IO uint32_t index;
	for(index = (100 * count); index != 0; index--){
	}
}

//把一组引脚复用为 EXMC（AF12）
static void SDRAM_Gpio_Init(uint32_t port,uint32_t pins){
	gpio_af_set(port,GPIO_AF_12,pins);
	gpio_mode_set(port,GPIO_MODE_AF,GPIO_PUPD_NONE,pins);
	gpio_output_options_set(port,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,pins);
}

//GPIO 配置
static void SDRAM_Gpio_Config(void){
	rcu_periph_clock_enable(RCU_GPIOA);
	rcu_periph_clock_enable(RCU_GPIOC);
	rcu_periph_clock_enable(RCU_GPIOD);
	rcu_periph_clock_enable(RCU_GPIOE);
	rcu_periph_clock_enable(RCU_GPIOF);
	rcu_periph_clock_enable(RCU_GPIOG);
	rcu_periph_clock_enable(RCU_GPIOH);
	rcu_periph_clock_enable(RCU_EXMC);

	SDRAM_Gpio_Init(GPIOA,GPIO_PIN_5);//DQ9

	SDRAM_Gpio_Init(GPIOC,GPIO_PIN_2);//CS0
	SDRAM_Gpio_Init(GPIOC,GPIO_PIN_3);//CKE

	SDRAM_Gpio_Init(GPIOD,GPIO_PIN_14|GPIO_PIN_15);//DQ0、DQ1
	SDRAM_Gpio_Init(GPIOD,GPIO_PIN_0|GPIO_PIN_1);//DQ2、DQ3
	SDRAM_Gpio_Init(GPIOD,GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10);//DQ13~DQ15

	SDRAM_Gpio_Init(GPIOE,GPIO_PIN_0|GPIO_PIN_1);//DM0、DM1
	SDRAM_Gpio_Init(GPIOE,GPIO_PIN_7|GPIO_PIN_8|GPIO_PIN_9|GPIO_PIN_10|GPIO_PIN_11);//DQ4~DQ8
	SDRAM_Gpio_Init(GPIOE,GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15);//DQ10~DQ12

	SDRAM_Gpio_Init(GPIOF,GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2|GPIO_PIN_3|GPIO_PIN_4|GPIO_PIN_5);//A0~A5
	SDRAM_Gpio_Init(GPIOF,GPIO_PIN_11);//RAS
	SDRAM_Gpio_Init(GPIOF,GPIO_PIN_12|GPIO_PIN_13|GPIO_PIN_14|GPIO_PIN_15);//A6~A9

	SDRAM_Gpio_Init(GPIOG,GPIO_PIN_0|GPIO_PIN_1|GPIO_PIN_2);//A10~A12
	SDRAM_Gpio_Init(GPIOG,GPIO_PIN_4|GPIO_PIN_5);//BA0、BA1
	SDRAM_Gpio_Init(GPIOG,GPIO_PIN_8);//CLK
	SDRAM_Gpio_Init(GPIOG,GPIO_PIN_15);//CAS

	SDRAM_Gpio_Init(GPIOH,GPIO_PIN_5);//WE
}

//SDRAM 初始化：严格按 IS42S16160J 的上电时序，由 EXMC 发送命令完成
void SDRAM_Config(void){
	exmc_sdram_parameter_struct sdram_init;
	exmc_sdram_timing_parameter_struct timing;
	exmc_sdram_command_parameter_struct cmd;
	uint32_t timeout;
	uint32_t mode_content;

	SDRAM_Gpio_Config();
	exmc_sdram_struct_para_init(&sdram_init);

	//1、时序参数，单位为 CK_EXMC 时钟周期
	timing.load_mode_register_delay = 2;//LMRD
	timing.exit_selfrefresh_delay = 12;//XSRD
	timing.row_address_select_delay = 8;//RASD
	timing.auto_refresh_delay = 11;//ARFD
	timing.write_recovery_delay = 2;//WRD
	timing.row_precharge_delay = 4;//RPD
	timing.row_to_column_delay = 4;//RCD

	//2、控制参数：9 位列地址、13 位行地址、16 位数据、4 个内部 bank、CAS=3
	sdram_init.sdram_device = EXMC_SDRAM_DEVICE0;
	sdram_init.column_address_width = EXMC_SDRAM_COW_ADDRESS_9;
	sdram_init.row_address_width = EXMC_SDRAM_ROW_ADDRESS_13;
	sdram_init.data_width = EXMC_SDRAM_DATABUS_WIDTH_16B;
	sdram_init.internal_bank_number = EXMC_SDRAM_4_INTER_BANK;
	sdram_init.cas_latency = EXMC_CAS_LATENCY_3_SDCLK;
	sdram_init.write_protection = DISABLE;
	sdram_init.sdclock_config = EXMC_SDCLK_PERIODS_3_CK_EXMC;
	sdram_init.burst_read_switch = ENABLE;
	sdram_init.pipeline_read_delay = EXMC_PIPELINE_DELAY_1_CK_EXMC;
	sdram_init.timing = &timing;
	exmc_sdram_init(&sdram_init);

	//3、时钟使能命令
	cmd.command = EXMC_SDRAM_CLOCK_ENABLE;
	cmd.bank_select = EXMC_SDRAM_DEVICE0_SELECT;
	cmd.auto_refresh_number = EXMC_SDRAM_AUTO_REFLESH_1_SDCLK;
	cmd.mode_register_content = 0;
	timeout = SDRAM_TIMEOUT;
	while((exmc_flag_get(EXMC_SDRAM_DEVICE0,EXMC_SDRAM_FLAG_NREADY) != RESET) && (timeout > 0)){
		timeout--;
	}
	exmc_sdram_command_config(&cmd);

	//4、上电后必须等待 10ms 以上
	SDRAM_Delay(100);

	//5、预充电所有 bank
	cmd.command = EXMC_SDRAM_PRECHARGE_ALL;
	timeout = SDRAM_TIMEOUT;
	while((exmc_flag_get(EXMC_SDRAM_DEVICE0,EXMC_SDRAM_FLAG_NREADY) != RESET) && (timeout > 0)){
		timeout--;
	}
	exmc_sdram_command_config(&cmd);

	//6、自动刷新 8 次
	cmd.command = EXMC_SDRAM_AUTO_REFRESH;
	cmd.auto_refresh_number = EXMC_SDRAM_AUTO_REFLESH_8_SDCLK;
	timeout = SDRAM_TIMEOUT;
	while((exmc_flag_get(EXMC_SDRAM_DEVICE0,EXMC_SDRAM_FLAG_NREADY) != RESET) && (timeout > 0)){
		timeout--;
	}
	exmc_sdram_command_config(&cmd);

	//7、加载模式寄存器：突发长度 1、顺序、CAS=3、单次写
	mode_content = (uint32_t)SDRAM_MODEREG_BURST_LENGTH_1 |
				   SDRAM_MODEREG_BURST_TYPE_SEQUENTIAL |
				   SDRAM_MODEREG_CAS_LATENCY_3 |
				   SDRAM_MODEREG_OPERATING_MODE_STANDARD |
				   SDRAM_MODEREG_WRITEBURST_MODE_SINGLE;
	cmd.command = EXMC_SDRAM_LOAD_MODE_REGISTER;
	cmd.auto_refresh_number = EXMC_SDRAM_AUTO_REFLESH_1_SDCLK;
	cmd.mode_register_content = mode_content;
	timeout = SDRAM_TIMEOUT;
	while((exmc_flag_get(EXMC_SDRAM_DEVICE0,EXMC_SDRAM_FLAG_NREADY) != RESET) && (timeout > 0)){
		timeout--;
	}
	exmc_sdram_command_config(&cmd);

	//8、设置自动刷新计数：64ms 内刷新 8192 次，SDCLK=200MHz 时为 1542
	exmc_sdram_refresh_count_set(1542);
	timeout = SDRAM_TIMEOUT;
	while((exmc_flag_get(EXMC_SDRAM_DEVICE0,EXMC_SDRAM_FLAG_NREADY) != RESET) && (timeout > 0)){
		timeout--;
	}
}

//串口打印 32 位十六进制数
static void SDRAM_Print_Hex(uint32_t value){
	int8_t i;
	uint8_t nibble;

	usart_SendString(USART0,"0x");
	for(i = 28; i >= 0; i -= 4){
		nibble = (uint8_t)((value >> i) & 0x0F);
		if(nibble < 10){
			usart_SendByte(USART0,(uint8_t)('0' + nibble));
		}else{
			usart_SendByte(USART0,(uint8_t)('A' + nibble - 10));
		}
	}
}

//串口打印十进制数
static void SDRAM_Print_Dec(uint32_t value){
	uint8_t buf[10];
	int8_t i = 0;

	if(value == 0){
		usart_SendByte(USART0,'0');
		return;
	}
	while(value > 0){
		buf[i] = (uint8_t)('0' + (value % 10));
		i++;
		value /= 10;
	}
	while(i > 0){
		i--;
		usart_SendByte(USART0,buf[i]);
	}
}

//SDRAM 读写自检：先按地址写入特征值，再读回逐字比较
void SDRAM_Test(void){
	volatile uint16_t *base = (volatile uint16_t *)SDRAM_BASE_ADDR;
	uint32_t words = SDRAM_SIZE_BYTE / 2;//按 16 位访问的字数
	uint32_t i;
	uint32_t errors = 0;
	uint32_t first_err = 0;
	uint16_t wr;
	uint16_t rd;

	usart_SendString(USART0,"\r\n===== SDRAM Test =====\r\n");
	usart_SendString(USART0,"base=");
	SDRAM_Print_Hex(SDRAM_BASE_ADDR);
	usart_SendString(USART0,"  size=");
	SDRAM_Print_Dec(SDRAM_SIZE_BYTE / 1024);
	usart_SendString(USART0,"KB\r\n");

	//第一步：写入，每个地址写入与地址相关的特征值，避免全 0/全 1 掩盖问题
	usart_SendString(USART0,"write...\r\n");
	for(i = 0; i < words; i++){
		base[i] = (uint16_t)((i & 0xFFFF) ^ 0xA5A5);
	}

	//第二步：读回并逐字比较
	usart_SendString(USART0,"read & compare...\r\n");
	for(i = 0; i < words; i++){
		wr = (uint16_t)((i & 0xFFFF) ^ 0xA5A5);
		rd = base[i];
		if(rd != wr){
			if(errors == 0){
				first_err = i;
			}
			errors++;
			if(errors <= 5){
				usart_SendString(USART0,"  error @");
				SDRAM_Print_Hex(SDRAM_BASE_ADDR + i * 2);
				usart_SendString(USART0," wr=");
				SDRAM_Print_Hex(wr);
				usart_SendString(USART0," rd=");
				SDRAM_Print_Hex(rd);
				usart_SendString(USART0,"\r\n");
			}
		}
	}

	//第三步：输出统计结果
	if(errors == 0){
		usart_SendString(USART0,"result: PASS\r\n");
	}else{
		usart_SendString(USART0,"errors=");
		SDRAM_Print_Dec(errors);
		usart_SendString(USART0,"  first=@");
		SDRAM_Print_Hex(SDRAM_BASE_ADDR + first_err * 2);
		usart_SendString(USART0,"\r\nresult: FAIL\r\n");
	}
}