#include "can_protocol.h"
#include "usart.h"

//标志字节打包：bit7 固定写 0
void CAN_Proto_Flags_To_Bytes(const can_air_flags_struct *flags,uint8_t *byte){
	uint8_t value = 0;

	if((flags == 0) || (byte == 0)){
		return;
	}

	value |= (uint8_t)(flags->blow_mode & CAN_FLAG_BLOW_MASK);
	if(flags->cooling){
		value |= CAN_FLAG_COOLING;
	}
	if(flags->recirculate){
		value |= CAN_FLAG_RECIRCULATE;
	}
	value |= (uint8_t)((flags->seat_heat & 0x03U) << CAN_FLAG_SEAT_SHIFT);
	if(flags->reading_light){
		value |= CAN_FLAG_READING_LIGHT;
	}

	*byte = value;
}

//标志字节解包：bit7 必须为 0，越界取值判非法
uint8_t CAN_Proto_Flags_From_Bytes(uint8_t byte,can_air_flags_struct *flags){
	uint8_t seat;

	if(flags == 0){
		return CAN_PROTO_ERR_PARAM;
	}
	if(byte & CAN_FLAG_RESERVED){
		return CAN_PROTO_ERR_FRAME;
	}

	seat = (uint8_t)((byte & CAN_FLAG_SEAT_MASK) >> CAN_FLAG_SEAT_SHIFT);
	if(seat > CAN_SEAT_MAX){
		return CAN_PROTO_ERR_FRAME;
	}

	flags->blow_mode = (uint8_t)(byte & CAN_FLAG_BLOW_MASK);
	if(flags->blow_mode > CAN_BLOW_MAX){
		return CAN_PROTO_ERR_FRAME;
	}
	flags->cooling = (byte & CAN_FLAG_COOLING) ? 1U : 0U;
	flags->recirculate = (byte & CAN_FLAG_RECIRCULATE) ? 1U : 0U;
	flags->seat_heat = seat;
	flags->reading_light = (byte & CAN_FLAG_READING_LIGHT) ? 1U : 0U;
	return CAN_PROTO_OK;
}

//实温原始值转 ×2 温度：raw = temp×2 + 80
int16_t CAN_Proto_RealTemp_To_X2(uint8_t raw){
	if(raw < CAN_TEMP_REAL_OFFSET){
		return 0;
	}
	return (int16_t)(raw - CAN_TEMP_REAL_OFFSET);
}

//×2 温度转实温原始值，超出单字节范围时夹紧
uint8_t CAN_Proto_X2_To_RealTemp(int16_t temp_x2){
	int16_t raw;

	if(temp_x2 < 0){
		temp_x2 = 0;
	}
	raw = (int16_t)(temp_x2 + CAN_TEMP_REAL_OFFSET);
	if(raw > 255){
		raw = 255;
	}
	return (uint8_t)raw;
}

//编码 0x201：校验范围后才写字节
uint8_t CAN_Proto_Encode_ACControl(const can_ac_control_struct *ac,can_bus_frame_struct *frame){
	uint8_t flag_byte = 0;
	uint8_t i;

	if((ac == 0) || (frame == 0)){
		return CAN_PROTO_ERR_PARAM;
	}
	if((ac->target_temp_x2 < CAN_TEMP_TARGET_MIN) || (ac->target_temp_x2 > CAN_TEMP_TARGET_MAX)){
		return CAN_PROTO_ERR_PARAM;
	}
	if((ac->fan_speed < CAN_FAN_MIN) || (ac->fan_speed > CAN_FAN_MAX)){
		return CAN_PROTO_ERR_PARAM;
	}
	if((ac->flags.blow_mode > CAN_BLOW_MAX) || (ac->flags.seat_heat > CAN_SEAT_MAX)){
		return CAN_PROTO_ERR_PARAM;
	}

	CAN_Proto_Flags_To_Bytes(&ac->flags,&flag_byte);

	frame->id = CAN_ID_AC_CONTROL;
	frame->dlc = CAN_DLC_AC_CONTROL;
	for(i = 0; i < 8U; i++){
		frame->data[i] = 0;
	}
	frame->data[0] = ac->target_temp_x2;
	frame->data[1] = ac->fan_speed;
	frame->data[2] = flag_byte;
	frame->data[3] = ac->seq;
	return CAN_PROTO_OK;
}

//编码 0x202：命令码 0~5
uint8_t CAN_Proto_Encode_DriveCmd(const can_drive_cmd_struct *cmd,can_bus_frame_struct *frame){
	uint8_t i;

	if((cmd == 0) || (frame == 0)){
		return CAN_PROTO_ERR_PARAM;
	}
	if(cmd->cmd > CAN_DRIVE_CMD_MAX){
		return CAN_PROTO_ERR_PARAM;
	}

	frame->id = CAN_ID_DRIVE_CMD;
	frame->dlc = CAN_DLC_DRIVE_CMD;
	for(i = 0; i < 8U; i++){
		frame->data[i] = 0;
	}
	frame->data[0] = cmd->cmd;
	return CAN_PROTO_OK;
}

//解码 0x301：先校验 ID/DLC，再解析，任何一步失败都不写状态
uint8_t CAN_Proto_Decode_BodyStatus(const can_bus_frame_struct *frame,can_body_status_struct *status){
	can_air_flags_struct flags;
	uint8_t ret;

	if((frame == 0) || (status == 0)){
		return CAN_PROTO_ERR_PARAM;
	}
	if((frame->id != CAN_ID_BODY_STATUS) || (frame->dlc != CAN_DLC_BODY_STATUS)){
		return CAN_PROTO_ERR_FRAME;
	}

	ret = CAN_Proto_Flags_From_Bytes(frame->data[3],&flags);
	if(ret != CAN_PROTO_OK){
		return ret;
	}
	if((frame->data[2] < CAN_FAN_MIN) || (frame->data[2] > CAN_FAN_MAX)){
		return CAN_PROTO_ERR_FRAME;
	}

	status->real_temp_raw = frame->data[0];
	status->target_temp_raw = frame->data[1];
	status->fan_speed = frame->data[2];
	status->flags = flags;
	status->fault = frame->data[4];
	return CAN_PROTO_OK;
}

//解码 0x302：车速与转速均为小端 16 位
uint8_t CAN_Proto_Decode_DriveStatus(const can_bus_frame_struct *frame,can_drive_status_struct *status){
	if((frame == 0) || (status == 0)){
		return CAN_PROTO_ERR_PARAM;
	}
	if((frame->id != CAN_ID_DRIVE_STATUS) || (frame->dlc != CAN_DLC_DRIVE_STATUS)){
		return CAN_PROTO_ERR_FRAME;
	}

	status->speed_x100 = (uint16_t)((uint16_t)frame->data[0] | ((uint16_t)frame->data[1] << 8));
	status->rpm = (uint16_t)((uint16_t)frame->data[2] | ((uint16_t)frame->data[3] << 8));
	return CAN_PROTO_OK;
}
