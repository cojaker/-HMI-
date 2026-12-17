#include "sys_monitor.h"
#include "systick.h"
#include "lvgl.h"

//栈水印：初始化时的 SP 往下 7KB 填 0xA5（栈总共 8KB），之后扫描剩余量算最深占用
#define MON_STACK_WINDOW		7000U
#define MON_STACK_PATTERN		0xA5A5A5A5U

//tick 停滞判据：DWT 走过 100ms 而 SysTick 一步没动，就认为 tick 被长时间屏蔽
#define MON_TICK_WINDOW_MS		100U

//DWT 周期换算：600MHz 下 1ms = 600000 周期，1us = 600 周期
#define MON_CYCLES_PER_US		600U
#define MON_CYCLES_PER_MS		600000U

//独立看门狗：重装载 2047、32 分频（IRC32K/32 = 1kHz），超时约 2.05s；健康才喂狗
#define MON_FWDGT_RELOAD		2047U
#define MON_FWDGT_PRESCALER		FWDGT_PSC_DIV32

static uint64_t mon_cycles_total = 0;
static uint32_t mon_last_cycles = 0;
static uint32_t mon_ms = 0;

static uint32_t mon_loop_last_us = 0;
static uint32_t mon_loop_max_us = 0;

static uint32_t mon_tick_ref_ms = 0;
static uint32_t mon_tick_ref_mon = 0;
static uint32_t mon_stall_count = 0;
static uint8_t mon_stalled = 0;
static uint32_t mon_health_ms = 0;

static uint32_t stack_high = 0;
static uint32_t stack_low = 0;

void MON_Init(void){
	uint32_t sp;
	uint32_t p;

	//DWT 周期计数器作为独立时基，不依赖 SysTick
	CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
	DWT->CYCCNT = 0;
	DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;

	//栈水印必须在中断大量触发前填：关中断填完再开，避免覆盖中断压栈内容
	sp = __get_MSP() & ~0x7U;
	stack_high = sp;
	stack_low = sp - MON_STACK_WINDOW;
	__disable_irq();
	for(p = stack_low; p < stack_high; p += 4U){
		*(volatile uint32_t *)p = MON_STACK_PATTERN;
	}
	__enable_irq();

	mon_last_cycles = DWT->CYCCNT;
	mon_cycles_total = 0;
	mon_ms = 0;
	mon_loop_last_us = 0;
	mon_loop_max_us = 0;
	mon_tick_ref_ms = SYSTICK_Get_Ms();
	mon_tick_ref_mon = 0;
	mon_stall_count = 0;
	mon_stalled = 0;
	mon_health_ms = 0;
}

//看门狗在业务初始化完成后才启用，避免上电初始化时间超过超时窗口
void MON_Watchdog_Start(void){
	(void)fwdgt_config(MON_FWDGT_RELOAD,MON_FWDGT_PRESCALER);
	fwdgt_enable();
}

//业务初始化完成后清一次统计：否则上电初始化（LVGL/UI/SDRAM）会被算进第一轮循环耗时
void MON_Reset_Loop(void){
	mon_last_cycles = DWT->CYCCNT;
	mon_loop_last_us = 0;
	mon_loop_max_us = 0;
}

//主循环每轮调用：推进 DWT 毫秒、统计本轮耗时、比对 SysTick 判 tick 停滞
void MON_Poll(void){
	uint32_t now_cycles = DWT->CYCCNT;
	uint32_t delta = now_cycles - mon_last_cycles;
	uint32_t us;
	uint32_t systick_ms;
	uint32_t mon_delta;

	mon_last_cycles = now_cycles;
	mon_cycles_total += delta;
	mon_ms = (uint32_t)(mon_cycles_total / MON_CYCLES_PER_MS);

	us = delta / MON_CYCLES_PER_US;
	mon_loop_last_us = us;
	if(us > mon_loop_max_us){
		mon_loop_max_us = us;
	}

	mon_delta = mon_ms - mon_tick_ref_mon;
	if(mon_delta >= MON_TICK_WINDOW_MS){
		systick_ms = SYSTICK_Get_Ms();
		if(systick_ms == mon_tick_ref_ms){
			mon_stalled = 1;
			if(mon_stall_count < 0xFFFFFFFFU){
				mon_stall_count++;
			}
		}else{
			mon_stalled = 0;
			mon_health_ms = mon_ms;
		}
		mon_tick_ref_ms = systick_ms;
		mon_tick_ref_mon = mon_ms;
	}
}

//健康判据：tick 没停、且主循环最近 1s 内确实在推进
uint8_t MON_Healthy(void){
	if(mon_stalled){
		return 0;
	}
	if((mon_ms - mon_health_ms) > 1000U){
		return 0;
	}
	return 1;
}

//健康才喂狗：卡死后本函数不再被调用，看门狗自然复位，避免死循环里喂狗掩盖故障
void MON_Watchdog_Service(void){
	if(MON_Healthy()){
		fwdgt_counter_reload();
	}
}

uint32_t MON_Ms(void){
	return mon_ms;
}

uint32_t MON_Uptime_S(void){
	return mon_ms / 1000U;
}

uint32_t MON_Loop_Last_Us(void){
	return mon_loop_last_us;
}

uint32_t MON_Loop_Max_Us(void){
	return mon_loop_max_us;
}

//栈剩余：从低端往上找第一个被写过的字，返回仍保持 0xA5 的字节数
uint16_t MON_Stack_Free(void){
	uint32_t p = stack_low;

	if(stack_low == 0){
		return 0;
	}
	while(p < stack_high){
		if(*(volatile uint32_t *)p != MON_STACK_PATTERN){
			break;
		}
		p += 4U;
	}
	return (uint16_t)(p - stack_low);
}

uint8_t MON_Tick_Stall_Count(void){
	return (mon_stall_count > 255U) ? 255U : (uint8_t)mon_stall_count;
}

//LVGL 堆使用率（0~100）：内置分配器由 lv_mem_monitor 统计
uint8_t MON_Lvgl_Heap_Pct(void){
	lv_mem_monitor_t m;

	lv_mem_monitor(&m);
	return (uint8_t)m.used_pct;
}

uint32_t MON_Lvgl_Heap_Free(void){
	lv_mem_monitor_t m;

	lv_mem_monitor(&m);
	return (uint32_t)m.free_size;
}
