#ifndef _VEHICLE_STATE_H_
#define _VEHICLE_STATE_H_

#include "can_protocol.h"

//控制确认五态：就绪/等待/已确认/超时/发送失败
typedef enum{
	VEHICLE_ACK_READY = 0,
	VEHICLE_ACK_WAIT,
	VEHICLE_ACK_CONFIRMED,
	VEHICLE_ACK_TIMEOUT,
	VEHICLE_ACK_SEND_FAIL
}vehicle_ack_state_enum;

#define VEHICLE_STATUS_TIMEOUT_MS	1200U
#define VEHICLE_ACK_TIMEOUT_MS		500U
#define VEHICLE_SEND_RETRY_MS		50U
#define VEHICLE_SEND_RETRY_MAX		3U

//全局车辆状态：显示层只读，CAN 解析层只写
typedef struct{
	//0x301 车身状态
	can_body_status_struct body;
	uint8_t body_valid;
	uint32_t body_rx_count;

	//0x302 行驶状态
	can_drive_status_struct drive;
	uint8_t drive_valid;
	uint32_t drive_rx_count;

	//链路状态：connected 只置位，断线由 timeout 表达
	uint8_t can_connected;
	uint8_t can_timeout;
	uint32_t last_status_ms;

	//总线错误状态：bus-off、错误被动/警告、TEC/REC 与恢复计数
	uint8_t can_bus_off;
	uint8_t can_error_passive;
	uint8_t can_error_warning;
	uint8_t can_ack_error;
	uint8_t can_tec;
	uint8_t can_rec;
	uint32_t can_busoff_count;
	uint32_t can_recover_count;
	uint32_t can_ackerr_count;

	//0x201 控制确认
	can_ac_control_struct last_ac;
	vehicle_ack_state_enum ack_state;
	uint32_t ack_wait_ms;
	uint8_t ack_mismatch_count;
	uint32_t ac_send_ok_count;
	uint32_t ac_send_fail_count;
	uint32_t ac_retry_ok_count;
	uint32_t ac_retry_fail_count;
}vehicle_state_struct;

void Vehicle_State_Init(void);
void Vehicle_State_Poll(void);
uint8_t Vehicle_State_Send_AC(void);

//本地控制：返回 1 表示状态真的变了（需要发帧），0 表示到边界未变化
uint8_t Vehicle_State_Temp_Bump(int8_t step_x2);
uint8_t Vehicle_State_Fan_Bump(int8_t step);
uint8_t Vehicle_State_Blow_Next(void);
uint8_t Vehicle_State_Cooling_Toggle(void);
uint8_t Vehicle_State_Recirc_Toggle(void);
uint8_t Vehicle_State_Seat_Bump(int8_t step);
uint8_t Vehicle_State_ReadingLight_Toggle(void);
void Vehicle_State_Load_AC(uint8_t target_temp_x2,uint8_t fan_speed,uint8_t blow_mode,
	uint8_t cooling,uint8_t recirculate,uint8_t seat_heat,uint8_t reading_light);

uint8_t Vehicle_State_Send_DriveCmd(uint8_t cmd);
void Vehicle_State_Reset_AC(void);
const vehicle_state_struct *Vehicle_State_Get(void);

#endif
