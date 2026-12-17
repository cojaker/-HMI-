#include "diag_port.h"
#include "app_log.h"
#include "app_store.h"
#include "app_settings.h"
#include "sys_monitor.h"
#include "vehicle_state.h"
#include "usart.h"
#include "systick.h"

//接收预算：一行最多 31 字符 + 结束符；半行 300ms 没收到结尾就丢弃
#define DIAG_LINE_MAX			32U
#define DIAG_HALF_LINE_MS		300U
//发送超时 1s，避免异常总线上把诊断口粘死
#define DIAG_TX_TIMEOUT_MS		1000U
//方向切换延时：USB 转 RS485 首包容易被截断，发完等 1.2ms 再释放总线
#define DIAG_TURNAROUND_US		1200U

static volatile uint8_t rx_ring[64];
static volatile uint8_t rx_head = 0;
static volatile uint8_t rx_tail = 0;
static volatile uint32_t rx_count = 0;
static uint32_t tx_count = 0;

static char line_buf[DIAG_LINE_MAX];
static uint8_t line_len = 0;
static uint32_t line_last_ms = 0;

static char last_cmd[DIAG_LINE_MAX];

static char tx_buf[192];
static uint16_t tx_len = 0;

static uint8_t diag_ready = 0;

void UART4_IRQHandler(void){
	uint8_t data;
	uint8_t next;

	if(usart_interrupt_flag_get(DIAG_UART,USART_INT_FLAG_RBNE) != RESET){
		data = (uint8_t)usart_data_receive(DIAG_UART);
		next = (uint8_t)((rx_head + 1U) % (uint8_t)sizeof(rx_ring));
		if(next != rx_tail){
			rx_ring[rx_head] = data;
			rx_head = next;
		}
		rx_count++;
	}
}

//微秒延时：直接数 DWT 周期，DIAG 发送前后用
static void DIAG_Delay_Us(uint32_t us){
	uint32_t start = DWT->CYCCNT;
	uint32_t cycles = us * 600U;

	while((DWT->CYCCNT - start) < cycles){
	}
}

static void TX_Reset(void){
	tx_len = 0;
}

static void TX_Char(char c){
	if(tx_len < (uint16_t)(sizeof(tx_buf) - 1U)){
		tx_buf[tx_len++] = c;
	}
}

static void TX_Str(const char *s){
	while((*s != '\0') && (tx_len < (uint16_t)(sizeof(tx_buf) - 1U))){
		tx_buf[tx_len++] = *s;
		s++;
	}
}

static void TX_U32(uint32_t value){
	char tmp[11];
	int8_t i = 0;

	if(value == 0){
		TX_Char('0');
		return;
	}
	while((value > 0) && (i < 10)){
		tmp[i++] = (char)('0' + (value % 10U));
		value /= 10U;
	}
	while(i > 0){
		TX_Char(tmp[--i]);
	}
}

//温度按“整数.一位小数”输出，输入是×2 的原始值
static void TX_Temp_X2(uint8_t value_x2){
	TX_U32(value_x2 / 2U);
	TX_Char('.');
	TX_U32((value_x2 & 1U) ? 5U : 0U);
}

//方向控制发送：拉高 DE → 发字节 → 等发送完成 → 1.2ms 转向延时 → 释放
static void TX_Flush(void){
	uint32_t start_ms;
	uint16_t i;

	if(tx_len == 0){
		return;
	}

	//统一以 CRLF 结尾，串口助手与售后工具都能按行显示
	if(tx_len < (uint16_t)(sizeof(tx_buf) - 2U)){
		tx_buf[tx_len++] = '\r';
		tx_buf[tx_len++] = '\n';
	}

	gpio_bit_set(DIAG_DE_PORT,DIAG_DE_PIN);

	start_ms = SYSTICK_Get_Ms();
	for(i = 0; i < tx_len; i++){
		while(usart_flag_get(DIAG_UART,USART_FLAG_TBE) == RESET){
			if((SYSTICK_Get_Ms() - start_ms) > DIAG_TX_TIMEOUT_MS){
				break;
			}
		}
		usart_data_transmit(DIAG_UART,(uint8_t)tx_buf[i]);
	}
	while(usart_flag_get(DIAG_UART,USART_FLAG_TC) == RESET){
		if((SYSTICK_Get_Ms() - start_ms) > DIAG_TX_TIMEOUT_MS){
			break;
		}
	}

	DIAG_Delay_Us(DIAG_TURNAROUND_US);
	gpio_bit_reset(DIAG_DE_PORT,DIAG_DE_PIN);

	tx_count++;
	tx_len = 0;
}

static uint8_t Cmd_Equal(const char *a,const char *b){
	while((*a != '\0') && (*b != '\0')){
		if(*a != *b){
			return 0;
		}
		a++;
		b++;
	}
	return (*a == '\0') && (*b == '\0') ? 1U : 0U;
}

static void Diag_Reply_State(void){
	const vehicle_state_struct *v = Vehicle_State_Get();

	TX_Str("OK STATE,up=");
	TX_U32(MON_Uptime_S());
	TX_Str("s,can=");
	if(v->can_bus_off){
		TX_Str("busoff");
	}else if(v->can_error_passive){
		TX_Str("passive");
	}else if(v->can_timeout){
		TX_Str("timeout");
	}else if(v->can_connected){
		TX_Str("ok");
	}else{
		TX_Str("wait");
	}
	TX_Str(",rx=");
	TX_U32(v->body_rx_count + v->drive_rx_count);
	TX_Str(",tx=");
	TX_U32(v->ac_send_ok_count);
	TX_Str(",loop=");
	TX_U32(MON_Loop_Max_Us());
	TX_Str("us,stack=");
	TX_U32(MON_Stack_Free());
	TX_Str(",heap=");
	TX_U32(MON_Lvgl_Heap_Pct());
	TX_Str("%,stall=");
	TX_U32(MON_Tick_Stall_Count());
	TX_Str(",dog=");
	TX_Str(MON_Healthy() ? "ok" : "stall");
}

static void Diag_Reply_Params(void){
	const vehicle_state_struct *v = Vehicle_State_Get();
	const app_settings_struct *cfg = APP_Settings_Get();
	const app_store_record_struct *rec = APP_Store_Get();

	TX_Str("OK PARAMS,t=");
	TX_Temp_X2(v->last_ac.target_temp_x2);
	TX_Str(",f=");
	TX_U32(v->last_ac.fan_speed);
	TX_Str(",blow=");
	TX_U32(v->last_ac.flags.blow_mode);
	TX_Str(",cool=");
	TX_U32(v->last_ac.flags.cooling);
	TX_Str(",recirc=");
	TX_U32(v->last_ac.flags.recirculate);
	TX_Str(",seat=");
	TX_U32(v->last_ac.flags.seat_heat);
	TX_Str(",light=");
	TX_U32(v->last_ac.flags.reading_light);
	TX_Str(",bl=");
	TX_U32(cfg->backlight);
	TX_Str(",beep=");
	TX_U32(cfg->key_beep);
	TX_Str(",seq=");
	TX_U32(rec->seq);
	TX_Str(",page=");
	TX_Char(APP_Store_Active_Page());
}

static void Diag_Reply_Logs(void){
	const app_log_item_struct *item;
	uint16_t i;

	TX_Str("OK LOGS,");
	TX_U32(APP_Log_Count());

	for(i = 0; i < APP_Log_Count() && i < 6U; i++){
		item = APP_Log_At(i);
		if(item == 0){
			break;
		}
		TX_Str(";");
		TX_U32(item->ms);
		TX_Str("|");
		TX_Str(APP_Log_Code_Ascii(item->code));
		TX_Str("|");
		TX_U32(item->value);
	}
}

static void Diag_Execute(char *cmd){
	char *p = cmd;

	while((*p == ' ') || (*p == '\t')){
		p++;
	}

	TX_Reset();
	if(*p == '\0'){
		TX_Str("OK EMPTY,ERR");
		TX_Flush();
		return;
	}

	if(Cmd_Equal(p,"VER")){
		TX_Str("OK VER,");
		TX_Str(DIAG_VERSION_TEXT);
		TX_Str(",GD32H759,LVGL9.2");
	}else if(Cmd_Equal(p,"STATE")){
		Diag_Reply_State();
	}else if(Cmd_Equal(p,"PARAMS")){
		Diag_Reply_Params();
	}else if(Cmd_Equal(p,"LOGS")){
		Diag_Reply_Logs();
	}else if(Cmd_Equal(p,"CLEAR LOGS")){
		APP_Log_Clear();
		TX_Str("OK CLEAR LOGS,cleared");
	}else if(Cmd_Equal(p,"HELP")){
		TX_Str("OK HELP,VER STATE PARAMS LOGS CLEAR LOGS HELP");
	}else{
		APP_Log_Add(APP_LOG_DIAG_ERROR,(uint16_t)line_len);
		TX_Str("OK ");
		TX_Str(p);
		TX_Str(",ERR");
	}

	TX_Flush();
}

static void Diag_OnLine(void){
	line_buf[line_len] = '\0';
	if(line_len > 0){
		uint8_t i;
		for(i = 0; i < (uint8_t)(sizeof(last_cmd) - 1U); i++){
			last_cmd[i] = line_buf[i];
			if(line_buf[i] == '\0'){
				break;
			}
		}
		last_cmd[sizeof(last_cmd) - 1U] = '\0';
		APP_Log_Add(APP_LOG_DIAG_RX,line_len);
		Diag_Execute(line_buf);
	}
	line_len = 0;
}

void DIAG_Init(void){
	rcu_periph_clock_enable(RCU_GPIOB);
	rcu_periph_clock_enable(RCU_UART4);

	//PB6=UART4_TX（AF14），PB12=UART4_RX（AF14）
	gpio_af_set(GPIOB,GPIO_AF_14,GPIO_PIN_6);
	gpio_mode_set(GPIOB,GPIO_MODE_AF,GPIO_PUPD_PULLUP,GPIO_PIN_6);
	gpio_output_options_set(GPIOB,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,GPIO_PIN_6);

	gpio_af_set(GPIOB,GPIO_AF_14,GPIO_PIN_12);
	gpio_mode_set(GPIOB,GPIO_MODE_AF,GPIO_PUPD_PULLUP,GPIO_PIN_12);
	gpio_output_options_set(GPIOB,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,GPIO_PIN_12);

	//PB4 控制 DE/RE：低=接收，高=发送
	gpio_mode_set(DIAG_DE_PORT,GPIO_MODE_OUTPUT,GPIO_PUPD_NONE,DIAG_DE_PIN);
	gpio_output_options_set(DIAG_DE_PORT,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,DIAG_DE_PIN);
	gpio_bit_reset(DIAG_DE_PORT,DIAG_DE_PIN);

	usart_deinit(DIAG_UART);
	usart_baudrate_set(DIAG_UART,DIAG_BAUDRATE);
	usart_word_length_set(DIAG_UART,USART_WL_8BIT);
	usart_parity_config(DIAG_UART,USART_PM_NONE);
	usart_stop_bit_set(DIAG_UART,USART_STB_1BIT);
	usart_transmit_config(DIAG_UART,USART_TRANSMIT_ENABLE);
	usart_receive_config(DIAG_UART,USART_RECEIVE_ENABLE);
	usart_interrupt_enable(DIAG_UART,USART_INT_RBNE);
	nvic_irq_enable(UART4_IRQn,3,0);
	usart_enable(DIAG_UART);

	rx_head = 0;
	rx_tail = 0;
	rx_count = 0;
	tx_count = 0;
	line_len = 0;
	last_cmd[0] = '\0';
	diag_ready = 1;
}

//10ms 轮询：把中断收到的字节拼成行；半行超时丢弃，防止异常帧把口粘死
void DIAG_Poll(void){
	uint8_t data;
	uint32_t now;

	if(diag_ready == 0){
		return;
	}

	while(rx_tail != rx_head){
		data = rx_ring[rx_tail];
		rx_tail = (uint8_t)((rx_tail + 1U) % (uint8_t)sizeof(rx_ring));
		line_last_ms = SYSTICK_Get_Ms();

		if((data == '\r') || (data == '\n')){
			Diag_OnLine();
			continue;
		}
		if((data == 0x08U) || (data == 0x7FU)){
			if(line_len > 0){
				line_len--;
			}
			continue;
		}
		if(line_len < (DIAG_LINE_MAX - 1U)){
			line_buf[line_len++] = (char)data;
		}
	}

	now = SYSTICK_Get_Ms();
	if((line_len > 0) && ((now - line_last_ms) > DIAG_HALF_LINE_MS)){
		line_len = 0;//半行超时，整行丢弃
	}
}

uint32_t DIAG_Rx_Count(void){
	return rx_count;
}

uint32_t DIAG_Tx_Count(void){
	return tx_count;
}

const char *DIAG_Last_Cmd(void){
	return last_cmd;
}
