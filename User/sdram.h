#ifndef _SDRAM_H_
#define _SDRAM_H_

#include "gd32h7xx.h"

#define SDRAM_BASE_ADDR		((uint32_t)0xC0000000)//EXMC 的 SDRAM 设备0 映射起始地址
#define SDRAM_SIZE_BYTE		(32 * 1024 * 1024)//IS42S16160J：16M x 16bit = 32MB

/* 末 4MB 非缓存区：显存、LVGL 渲染缓冲与对象池全部放在这里，
   CPU 写完 TLI/IPA 能立即读到，不会因 D-Cache 未回写而花屏 */
#define SDRAM_NC_BASE_ADDR	(SDRAM_BASE_ADDR + 0x01C00000U)	//0xC1C00000，4MB 起始
#define SDRAM_NC_SIZE_BYTE	(4 * 1024 * 1024)

#define LTDC_LAYER0_ADDR	(SDRAM_NC_BASE_ADDR + 0x00000000U)	//图层0 显存（RGB565）
#define LTDC_LAYER1_ADDR	(SDRAM_NC_BASE_ADDR + 0x00080000U)	//图层1 显存（ARGB1555），偏移 512KB
#define LVGL_DRAW_BUF_ADDR	(SDRAM_NC_BASE_ADDR + 0x00100000U)	//LVGL 渲染缓冲，偏移 1MB
#define LVGL_MEM_POOL_ADDR	(SDRAM_NC_BASE_ADDR + 0x00180000U)	//LVGL 对象池，偏移 1.5MB

void SDRAM_Config(void);
void SDRAM_Test(void);

#endif