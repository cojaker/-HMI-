#include "can_bus.h"
#include "usart.h"
#include "systick.h"

//HXTAL 25MHz 作 CAN 时钟：25MHz / 5 / 10TQ = 500kbps，采样点 (1+2+5)/10 = 80%
#define CAN_BUS_PRESCALER		5U
#define CAN_BUS_SJW				2U
#define CAN_BUS_PTS				2U
#define CAN_BUS_SEG1			5U
#define CAN_BUS_SEG2			2U

//公有过滤掩码：bit18~28 为标准帧 ID 位，1 表示参与比较
#define CAN_BUS_FILTER_ID_MASK	0x1FFC0000U

#define CAN_BUS_SELFTEST_TIMEOUT_MS	100U

static can_bus_stat_struct can_stat;
static uint8_t can_bus_ready = 0;

//PD12 接收、PD13 发送，复用 AF5
static void CAN_Bus_Gpio_Config(void){
	rcu_periph_clock_enable(RCU_GPIOD);

	gpio_af_set(GPIOD,GPIO_AF_5,GPIO_PIN_12);
	gpio_mode_set(GPIOD,GPIO_MODE_AF,GPIO_PUPD_PULLUP,GPIO_PIN_12);
	gpio_output_options_set(GPIOD,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,GPIO_PIN_12);

	gpio_af_set(GPIOD,GPIO_AF_5,GPIO_PIN_13);
	gpio_mode_set(GPIOD,GPIO_MODE_AF,GPIO_PUPD_NONE,GPIO_PIN_13);
	gpio_output_options_set(GPIOD,GPIO_OTYPE_PP,GPIO_OSPEED_100_220MHZ,GPIO_PIN_13);
}

//装一个接收邮箱：CODE=EMPTY 表示等待接收，ID 由公有过滤掩码逐位比较
static void CAN_Bus_Rx_Mailbox_Init(uint32_t index,uint32_t id){
	can_mailbox_descriptor_struct md;

	can_struct_para_init(CAN_MDSC_STRUCT,&md);
	md.ide = 0;//标准帧
	md.rtr = 0;//数据帧
	md.id = id;
	md.code = CAN_MB_RX_STATUS_EMPTY;
	md.data = 0;
	md.data_bytes = 0;

	can_mailbox_config(CAN_BUS_PERIPH,index,&md);
}

//发送邮箱预置为 INACTIVE：can_init 会把邮箱 RAM 清零，CODE=0 不代表发送空闲
static void CAN_Bus_Tx_Mailbox_Init(void){
	can_mailbox_descriptor_struct md;

	can_struct_para_init(CAN_MDSC_STRUCT,&md);
	md.ide = 0;
	md.rtr = 0;
	md.id = 0;
	md.code = CAN_MB_TX_STATUS_INACTIVE;
	md.data = 0;
	md.data_bytes = 0;

	can_mailbox_config(CAN_BUS_PERIPH,CAN_BUS_TX_MAILBOX,&md);
}

//初始化 CAN2：时钟源、引脚、位时序、过滤器、三个邮箱、进入正常模式
uint8_t CAN_Bus_Config(void){
	can_parameter_struct param;

	can_stat.tx_ok = 0;
	can_stat.tx_busy = 0;
	can_stat.rx_ok = 0;
	can_stat.rx_drop = 0;
	can_bus_ready = 0;

	rcu_periph_clock_enable(RCU_CAN2);
	rcu_can_clock_config(IDX_CAN2,RCU_CANSRC_HXTAL);//25MHz 晶振直供，不随 APB2 分频变化
	CAN_Bus_Gpio_Config();

	can_deinit(CAN_BUS_PERIPH);
	can_struct_para_init(CAN_INIT_STRUCT,&param);
	param.memory_size = CAN_MEMSIZE_4_UNIT;//4 个邮箱单元：1 发 + 2 收 + 1 余量
	param.mb_public_filter = CAN_BUS_FILTER_ID_MASK;
	param.prescaler = CAN_BUS_PRESCALER;
	param.resync_jump_width = CAN_BUS_SJW;
	param.prop_time_segment = CAN_BUS_PTS;
	param.time_segment_1 = CAN_BUS_SEG1;
	param.time_segment_2 = CAN_BUS_SEG2;
	param.self_reception = ENABLE;//回环自测需要；正常模式下自身发的 0x201 不会命中 0x301/0x302 过滤器

	if(can_init(CAN_BUS_PERIPH,&param) != SUCCESS){
		return 1;
	}

	CAN_Bus_Tx_Mailbox_Init();
	CAN_Bus_Rx_Mailbox_Init(CAN_BUS_RX_MAILBOX_301,CAN_BUS_ID_BODY_STATUS);
	CAN_Bus_Rx_Mailbox_Init(CAN_BUS_RX_MAILBOX_302,CAN_BUS_ID_DRIVE_STATUS);

	if(can_operation_mode_enter(CAN_BUS_PERIPH,CAN_NORMAL_MODE) != SUCCESS){
		return 2;
	}

	can_auto_busoff_recovery_enable(CAN_BUS_PERIPH);//总线关闭后自动恢复，避免拔插线后永久离线
	can_bus_ready = 1;
	return 0;
}

//发送一帧标准数据帧：邮箱空闲才写，忙则返回 BUSY
uint8_t CAN_Bus_Send(const can_bus_frame_struct *frame){
	can_mailbox_descriptor_struct md;

	if((frame == 0) || (frame->id > 0x7FFU) || (frame->dlc > 8U)){
		return CAN_BUS_ERR_PARAM;
	}
	if(can_bus_ready == 0){
		return CAN_BUS_ERR_PARAM;
	}

	if(can_mailbox_code_get(CAN_BUS_PERIPH,CAN_BUS_TX_MAILBOX) != CAN_MB_TX_STATUS_INACTIVE){
		//上一帧仍挂在邮箱里（无节点应答会一直重发），先中止再尝试一次
		can_transmit_abort_enable(CAN_BUS_PERIPH);
		can_mailbox_transmit_abort(CAN_BUS_PERIPH,CAN_BUS_TX_MAILBOX);
		can_transmit_abort_disable(CAN_BUS_PERIPH);
		if(can_mailbox_code_get(CAN_BUS_PERIPH,CAN_BUS_TX_MAILBOX) != CAN_MB_TX_STATUS_INACTIVE){
			can_stat.tx_busy++;
			return CAN_BUS_ERR_BUSY;
		}
	}

	can_struct_para_init(CAN_MDSC_STRUCT,&md);
	md.ide = 0;
	md.rtr = 0;
	md.id = frame->id;
	md.code = CAN_MB_TX_STATUS_DATA;//写入即触发发送
	md.data = (uint32_t *)frame->data;
	md.data_bytes = frame->dlc;

	can_mailbox_config(CAN_BUS_PERIPH,CAN_BUS_TX_MAILBOX,&md);
	can_stat.tx_ok++;
	return CAN_BUS_OK;
}

//收一帧：先看 0x301 邮箱，再看 0x302 邮箱；读完重新装填邮箱以便继续接收
uint8_t CAN_Bus_Receive(can_bus_frame_struct *frame){
	can_mailbox_descriptor_struct md;
	uint32_t index;
	uint32_t code;
	uint8_t i;

	if((frame == 0) || (can_bus_ready == 0)){
		return CAN_BUS_ERR_PARAM;
	}

	for(i = 0; i < 2U; i++){
		index = (i == 0U) ? CAN_BUS_RX_MAILBOX_301 : CAN_BUS_RX_MAILBOX_302;
		code = can_mailbox_code_get(CAN_BUS_PERIPH,index);
		if((code != CAN_MB_RX_STATUS_FULL) && (code != CAN_MB_RX_STATUS_OVERRUN)){
			continue;
		}

		can_struct_para_init(CAN_MDSC_STRUCT,&md);
		md.data = (uint32_t *)frame->data;
		if(can_mailbox_receive_data_read(CAN_BUS_PERIPH,index,&md) != SUCCESS){
			can_stat.rx_drop++;
			CAN_Bus_Rx_Mailbox_Init(index,(index == CAN_BUS_RX_MAILBOX_301) ? CAN_BUS_ID_BODY_STATUS : CAN_BUS_ID_DRIVE_STATUS);
			return CAN_BUS_ERR_EMPTY;
		}

		frame->id = md.id;
		frame->dlc = (uint8_t)md.dlc;

		//重新装填，等待下一帧
		CAN_Bus_Rx_Mailbox_Init(index,(index == CAN_BUS_RX_MAILBOX_301) ? CAN_BUS_ID_BODY_STATUS : CAN_BUS_ID_DRIVE_STATUS);

		//交叉核对 ID，防止过滤器配置异常时把别的帧当状态帧
		if((frame->id != CAN_BUS_ID_BODY_STATUS) && (frame->id != CAN_BUS_ID_DRIVE_STATUS)){
			can_stat.rx_drop++;
			return CAN_BUS_ERR_PARAM;
		}

		can_stat.rx_ok++;
		return CAN_BUS_OK;
	}

	return CAN_BUS_ERR_EMPTY;
}

const can_bus_stat_struct *CAN_Bus_Get_Stat(void){
	return &can_stat;
}
