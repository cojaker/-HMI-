#include "vehicle_state.h"
#include "can_bus.h"
#include "systick.h"
#include "usart.h"
#include "led.h"
#include "app_log.h"
#include "app_store.h"

static vehicle_state_struct vehicle;

//发送失败时缓存最新一帧，50ms 后重试，最多 3 次
static can_bus_frame_struct ac_pending_frame;
static uint8_t ac_pending_valid = 0;
static uint8_t ac_pending_tries = 0;
static uint32_t ac_pending_ms = 0;
static uint32_t bus_off_ms = 0;

static void Vehicle_State_Ac_Sent(void);

//把“超出范围的输入”夹回合法区间，避免把非法值发上总线
static uint8_t clamp_u8(int16_t value,uint8_t min,uint8_t max){
	if(value < (int16_t)min){
		return min;
	}
	if(value > (int16_t)max){
		return max;
	}
	return (uint8_t)value;
}

//7 个语义字段逐项比较：目标温度、风量、出风、制冷、内循环、座椅加热、阅读灯
static uint8_t Vehicle_State_FieldsMatch(const can_body_status_struct *body){
	if(body->target_temp_raw != vehicle.last_ac.target_temp_x2){
		return 0;
	}
	if(body->fan_speed != vehicle.last_ac.fan_speed){
		return 0;
	}
	if(body->flags.blow_mode != vehicle.last_ac.flags.blow_mode){
		return 0;
	}
	if(body->flags.cooling != vehicle.last_ac.flags.cooling){
		return 0;
	}
	if(body->flags.recirculate != vehicle.last_ac.flags.recirculate){
		return 0;
	}
	if(body->flags.seat_heat != vehicle.last_ac.flags.seat_heat){
		return 0;
	}
	if(body->flags.reading_light != vehicle.last_ac.flags.reading_light){
		return 0;
	}
	return 1;
}

//默认空调状态：24.0℃、风量 3、吹面、制冷开
static void Vehicle_State_Default(void){
	vehicle.last_ac.target_temp_x2 = 48;
	vehicle.last_ac.fan_speed = 3;
	vehicle.last_ac.flags.blow_mode = 0;
	vehicle.last_ac.flags.cooling = 1;
	vehicle.last_ac.flags.recirculate = 0;
	vehicle.last_ac.flags.seat_heat = 0;
	vehicle.last_ac.flags.reading_light = 0;
	vehicle.last_ac.seq = 0;
}

//清空全局状态并置默认空调参数
void Vehicle_State_Init(void){
	uint8_t *raw = (uint8_t *)&vehicle;
	uint32_t i;

	for(i = 0; i < sizeof(vehicle); i++){
		raw[i] = 0;
	}
	Vehicle_State_Default();
	vehicle.ack_state = VEHICLE_ACK_READY;
	ac_pending_valid = 0;
	ac_pending_tries = 0;
	ac_pending_ms = 0;
	bus_off_ms = 0;
}

//解析一帧：0x301 刷车身状态并参与确认比对，0x302 刷行驶状态
static void Vehicle_State_OnFrame(const can_bus_frame_struct *frame){
	can_body_status_struct body;
	can_drive_status_struct drive;

	if(frame->id == CAN_ID_BODY_STATUS){
		if(CAN_Proto_Decode_BodyStatus(frame,&body) != CAN_PROTO_OK){
			return;//非法帧不写状态
		}
		vehicle.body = body;
		vehicle.body_valid = 1;
		vehicle.body_rx_count++;
		vehicle.last_status_ms = SYSTICK_Get_Ms();

		if(vehicle.can_connected == 0){
			vehicle.can_connected = 1;//只置位，不回落
		}
		vehicle.can_timeout = 0;

		//等待确认期间，收到状态帧就逐字段比对
		if(vehicle.ack_state == VEHICLE_ACK_WAIT){
			if(Vehicle_State_FieldsMatch(&body)){
				vehicle.ack_state = VEHICLE_ACK_CONFIRMED;
				APP_Log_Add(APP_LOG_ACK_OK,(uint16_t)vehicle.last_ac.seq);
				usart_SendString(USART0,"[ac] CONFIRMED seq=");
				usart_SendUint(USART0,vehicle.last_ac.seq);
				usart_SendString(USART0,"\r\n");
			}else{
				vehicle.ack_mismatch_count++;
			}
		}
		return;
	}

	if(frame->id == CAN_ID_DRIVE_STATUS){
		if(CAN_Proto_Decode_DriveStatus(frame,&drive) != CAN_PROTO_OK){
			return;
		}
		vehicle.drive = drive;
		vehicle.drive_valid = 1;
		vehicle.drive_rx_count++;
		vehicle.last_status_ms = SYSTICK_Get_Ms();
		if(vehicle.can_connected == 0){
			vehicle.can_connected = 1;
		}
		vehicle.can_timeout = 0;
	}
}

//周期任务（10ms）：收帧、判 1.2s 超时、判 500ms 确认超时
void Vehicle_State_Poll(void){
	can_bus_frame_struct frame;
	can_bus_error_struct can_err;
	uint32_t now = SYSTICK_Get_Ms();
	uint8_t ret;

	while(CAN_Bus_Receive(&frame) == CAN_BUS_OK){
		Vehicle_State_OnFrame(&frame);
	}

	if(vehicle.can_connected){
		if((now - vehicle.last_status_ms) > VEHICLE_STATUS_TIMEOUT_MS){
			if(vehicle.can_timeout == 0){
				APP_Log_Add(APP_LOG_CAN_TIMEOUT,0);
			}
			vehicle.can_timeout = 1;
		}
	}

	if(vehicle.ack_state == VEHICLE_ACK_WAIT){
		if((now - vehicle.ack_wait_ms) > VEHICLE_ACK_TIMEOUT_MS){
			vehicle.ack_state = VEHICLE_ACK_TIMEOUT;
			APP_Log_Add(APP_LOG_ACK_TIMEOUT,(uint16_t)vehicle.last_ac.seq);
			usart_SendString(USART0,"[ac] TIMEOUT seq=");
			usart_SendUint(USART0,vehicle.last_ac.seq);
			usart_SendString(USART0,"\r\n");
		}
	}

	//发送重试：50ms 一次，最多 3 次；补发成功重新进入确认等待
	if(ac_pending_valid && ((now - ac_pending_ms) >= VEHICLE_SEND_RETRY_MS)){
		ac_pending_tries++;
		ret = CAN_Bus_Send(&ac_pending_frame);
		if(ret == CAN_BUS_OK){
			ac_pending_valid = 0;
			vehicle.ac_retry_ok_count++;
			Vehicle_State_Ac_Sent();
			usart_SendString(USART0,"[ac] RETRY ok\r\n");
		}else if(ac_pending_tries >= VEHICLE_SEND_RETRY_MAX){
			ac_pending_valid = 0;
			vehicle.ac_retry_fail_count++;
			vehicle.ack_state = VEHICLE_ACK_SEND_FAIL;
			usart_SendString(USART0,"[ac] RETRY fail=");
			usart_SendUint(USART0,ret);
			usart_SendString(USART0,"\r\n");
		}else{
			ac_pending_ms = now;
		}
	}

	//总线错误：进入 bus-off 记录一次；硬件 128×11 隐性位后自动恢复，超 2s 未恢复则软件重初始化
	CAN_Bus_Error_Get(&can_err);
	vehicle.can_tec = can_err.tec;
	vehicle.can_rec = can_err.rec;
	vehicle.can_error_passive = can_err.error_passive;
	vehicle.can_error_warning = can_err.error_warning;

	//ACK 错误：总线上没有任何节点应答时持续出现，作为断线判据记录一次
	if(can_err.ack_error){
		if(vehicle.can_ack_error == 0){
			vehicle.can_ack_error = 1;
			vehicle.can_ackerr_count++;
			APP_Log_Add(APP_LOG_ACKERR,(uint16_t)can_err.tec);
			usart_SendString(USART0,"[can] ACKERR tec=");
			usart_SendUint(USART0,can_err.tec);
			usart_SendString(USART0," rec=");
			usart_SendUint(USART0,can_err.rec);
			usart_SendString(USART0,"\r\n");
		}
	}else{
		vehicle.can_ack_error = 0;
	}

	if(can_err.bus_off){
		if(vehicle.can_bus_off == 0){
			vehicle.can_bus_off = 1;
			vehicle.can_busoff_count++;
			bus_off_ms = now;
			APP_Log_Add(APP_LOG_BUSOFF,(uint16_t)can_err.tec);
			usart_SendString(USART0,"[can] BUSOFF tec=");
			usart_SendUint(USART0,can_err.tec);
			usart_SendString(USART0," rec=");
			usart_SendUint(USART0,can_err.rec);
			usart_SendString(USART0,"\r\n");
		}else if((now - bus_off_ms) > 200){
			bus_off_ms = now;
			CAN_Bus_Recover();
			usart_SendString(USART0,"[can] software recover\r\n");
		}
	}else if(vehicle.can_bus_off){
		vehicle.can_bus_off = 0;
		vehicle.can_recover_count++;
		usart_SendString(USART0,"[can] RECOVERED\r\n");
	}
}

//发送成功：进入 500ms 确认等待
static void Vehicle_State_Ac_Sent(void){
	vehicle.ac_send_ok_count++;
	vehicle.ack_state = VEHICLE_ACK_WAIT;
	vehicle.ack_wait_ms = SYSTICK_Get_Ms();
	usart_SendString(USART0,"[ac] WAIT seq=");
	usart_SendUint(USART0,vehicle.last_ac.seq);
	usart_SendString(USART0," t=");
	usart_SendUint(USART0,vehicle.last_ac.target_temp_x2);
	usart_SendString(USART0," f=");
	usart_SendUint(USART0,vehicle.last_ac.fan_speed);
	usart_SendString(USART0,"\r\n");
}

//发 0x201：成功进入等待；邮箱忙则缓存最新帧，交给 Poll 重试
uint8_t Vehicle_State_Send_AC(void){
	can_bus_frame_struct frame;
	uint8_t ret;

	vehicle.last_ac.seq++;
	if(CAN_Proto_Encode_ACControl(&vehicle.last_ac,&frame) != CAN_PROTO_OK){
		vehicle.ack_state = VEHICLE_ACK_SEND_FAIL;
		vehicle.ac_send_fail_count++;
		return 1;
	}

	ret = CAN_Bus_Send(&frame);
	if(ret == CAN_BUS_OK){
		Vehicle_State_Ac_Sent();
		return 0;
	}

	//同类型帧合并：新帧覆盖尚未发出的旧帧
	ac_pending_frame = frame;
	ac_pending_valid = 1;
	ac_pending_tries = 0;
	ac_pending_ms = SYSTICK_Get_Ms();
	vehicle.ack_state = VEHICLE_ACK_SEND_FAIL;
	vehicle.ac_send_fail_count++;
	usart_SendString(USART0,"[ac] SENDFAIL ret=");
	usart_SendUint(USART0,ret);
	usart_SendString(USART0," queued\r\n");
	return 1;
}

//目标温度按 0.5℃ 步进，raw = 目标温度×2，范围 32~60；到边界返回 0
uint8_t Vehicle_State_Temp_Bump(int8_t step_x2){
	int16_t next = (int16_t)vehicle.last_ac.target_temp_x2 + step_x2;
	uint8_t clamped = clamp_u8(next,CAN_TEMP_TARGET_MIN,CAN_TEMP_TARGET_MAX);

	if(clamped == vehicle.last_ac.target_temp_x2){
		return 0;
	}
	vehicle.last_ac.target_temp_x2 = clamped;
	APP_Store_Mark_Dirty();
	return 1;
}

//风量 1~7：加满后回到 1，减少到 0 后回到 7
uint8_t Vehicle_State_Fan_Bump(int8_t step){
	int16_t next = (int16_t)vehicle.last_ac.fan_speed + step;

	if(next > (int16_t)CAN_FAN_MAX){
		next = CAN_FAN_MIN;
	}
	if(next < (int16_t)CAN_FAN_MIN){
		next = CAN_FAN_MAX;
	}
	vehicle.last_ac.fan_speed = (uint8_t)next;
	APP_Store_Mark_Dirty();
	return 1;
}

//出风模式循环：吹面 → 吹脚 → 除霜 → 吹面
uint8_t Vehicle_State_Blow_Next(void){
	vehicle.last_ac.flags.blow_mode++;
	if(vehicle.last_ac.flags.blow_mode > CAN_BLOW_MAX){
		vehicle.last_ac.flags.blow_mode = 0;
	}
	APP_Store_Mark_Dirty();
	return 1;
}

uint8_t Vehicle_State_Cooling_Toggle(void){
	vehicle.last_ac.flags.cooling = vehicle.last_ac.flags.cooling ? 0U : 1U;
	APP_Store_Mark_Dirty();
	return 1;
}

uint8_t Vehicle_State_Recirc_Toggle(void){
	vehicle.last_ac.flags.recirculate = vehicle.last_ac.flags.recirculate ? 0U : 1U;
	APP_Store_Mark_Dirty();
	return 1;
}

//座椅加热 0~3，到边界返回 0（不发帧）
uint8_t Vehicle_State_Seat_Bump(int8_t step){
	int16_t next = (int16_t)vehicle.last_ac.flags.seat_heat + step;
	uint8_t clamped = clamp_u8(next,0,CAN_SEAT_MAX);

	if(clamped == vehicle.last_ac.flags.seat_heat){
		return 0;
	}
	vehicle.last_ac.flags.seat_heat = clamped;
	APP_Store_Mark_Dirty();
	return 1;
}

//阅读灯：状态位 + 板上 LED1 同步
uint8_t Vehicle_State_ReadingLight_Toggle(void){
	vehicle.last_ac.flags.reading_light = vehicle.last_ac.flags.reading_light ? 0U : 1U;
	LED_Set(LED_ID_1,vehicle.last_ac.flags.reading_light);
	APP_Store_Mark_Dirty();
	return 1;
}

//从持久化记录恢复空调状态：只写状态与 LED1，不发帧
void Vehicle_State_Load_AC(uint8_t target_temp_x2,uint8_t fan_speed,uint8_t blow_mode,
	uint8_t cooling,uint8_t recirculate,uint8_t seat_heat,uint8_t reading_light){
	vehicle.last_ac.target_temp_x2 = clamp_u8((int16_t)target_temp_x2,CAN_TEMP_TARGET_MIN,CAN_TEMP_TARGET_MAX);
	vehicle.last_ac.fan_speed = clamp_u8((int16_t)fan_speed,CAN_FAN_MIN,CAN_FAN_MAX);
	vehicle.last_ac.flags.blow_mode = clamp_u8((int16_t)blow_mode,0,CAN_BLOW_MAX);
	vehicle.last_ac.flags.cooling = cooling ? 1 : 0;
	vehicle.last_ac.flags.recirculate = recirculate ? 1 : 0;
	vehicle.last_ac.flags.seat_heat = clamp_u8((int16_t)seat_heat,0,CAN_SEAT_MAX);
	vehicle.last_ac.flags.reading_light = reading_light ? 1 : 0;
	LED_Set(LED_ID_1,vehicle.last_ac.flags.reading_light);
}

//恢复默认空调参数：回到 24.0℃、风量 3、吹面、制冷开、灯灭
void Vehicle_State_Reset_AC(void){
	Vehicle_State_Default();
	LED_Set(LED_ID_1,0);
	APP_Store_Mark_Dirty();
}

//驾驶命令帧：Day3 只用于车辆页的加速/减速按钮
uint8_t Vehicle_State_Send_DriveCmd(uint8_t cmd){
	can_drive_cmd_struct command;
	can_bus_frame_struct frame;

	command.cmd = cmd;
	if(CAN_Proto_Encode_DriveCmd(&command,&frame) != CAN_PROTO_OK){
		return 1;
	}
	return (CAN_Bus_Send(&frame) == CAN_BUS_OK) ? 0U : 1U;
}

const vehicle_state_struct *Vehicle_State_Get(void){
	return &vehicle;
}
