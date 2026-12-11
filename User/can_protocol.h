#ifndef _CAN_PROTOCOL_H_
#define _CAN_PROTOCOL_H_

#include "can_bus.h"

//报文 ID 与 DLC（PDF 表 3-4，字节编号从 0 开始）
#define CAN_ID_AC_CONTROL		0x201U
#define CAN_ID_DRIVE_CMD		0x202U
#define CAN_ID_BODY_STATUS		0x301U
#define CAN_ID_DRIVE_STATUS		0x302U
#define CAN_DLC_AC_CONTROL		4U
#define CAN_DLC_DRIVE_CMD		1U
#define CAN_DLC_BODY_STATUS		5U
#define CAN_DLC_DRIVE_STATUS	4U

//标志字节位域（0x201 的 [2]、0x301 的 [3]）
#define CAN_FLAG_BLOW_MASK		0x03U
#define CAN_FLAG_COOLING		0x04U
#define CAN_FLAG_RECIRCULATE	0x08U
#define CAN_FLAG_SEAT_MASK		0x30U
#define CAN_FLAG_SEAT_SHIFT		4U
#define CAN_FLAG_READING_LIGHT	0x40U
#define CAN_FLAG_RESERVED		0x80U

//温度编码：目标温度直接 ×2；实温 ×2 后加 80 偏移
#define CAN_TEMP_TARGET_MIN		32U
#define CAN_TEMP_TARGET_MAX		60U
#define CAN_TEMP_REAL_OFFSET	80

#define CAN_FAN_MIN				1U
#define CAN_FAN_MAX				7U
#define CAN_BLOW_MAX			2U
#define CAN_SEAT_MAX			3U
#define CAN_DRIVE_CMD_MAX		5U

//编码错误码：0 成功
#define CAN_PROTO_OK			0U
#define CAN_PROTO_ERR_PARAM		1U
#define CAN_PROTO_ERR_FRAME		2U

//标志字节拆开后的语义
typedef struct{
	uint8_t blow_mode;		//0 吹面 / 1 吹脚 / 2 除霜
	uint8_t cooling;		//0/1
	uint8_t recirculate;	//0/1
	uint8_t seat_heat;		//0~3
	uint8_t reading_light;	//0/1
}can_air_flags_struct;

//0x201 空调控制帧
typedef struct{
	uint8_t target_temp_x2;
	uint8_t fan_speed;
	can_air_flags_struct flags;
	uint8_t seq;
}can_ac_control_struct;

//0x202 驾驶命令帧
typedef struct{
	uint8_t cmd;//0~5
}can_drive_cmd_struct;

//0x301 车身状态帧
typedef struct{
	uint8_t real_temp_raw;
	uint8_t target_temp_raw;
	uint8_t fan_speed;
	can_air_flags_struct flags;
	uint8_t fault;
}can_body_status_struct;

//0x302 行驶状态帧
typedef struct{
	uint16_t speed_x100;
	uint16_t rpm;
}can_drive_status_struct;

uint8_t CAN_Proto_Encode_ACControl(const can_ac_control_struct *ac,can_bus_frame_struct *frame);
uint8_t CAN_Proto_Encode_DriveCmd(const can_drive_cmd_struct *cmd,can_bus_frame_struct *frame);
uint8_t CAN_Proto_Decode_BodyStatus(const can_bus_frame_struct *frame,can_body_status_struct *status);
uint8_t CAN_Proto_Decode_DriveStatus(const can_bus_frame_struct *frame,can_drive_status_struct *status);
void CAN_Proto_Flags_To_Bytes(const can_air_flags_struct *flags,uint8_t *byte);
uint8_t CAN_Proto_Flags_From_Bytes(uint8_t byte,can_air_flags_struct *flags);
int16_t CAN_Proto_RealTemp_To_X2(uint8_t raw);
uint8_t CAN_Proto_X2_To_RealTemp(int16_t temp_x2);

#endif
