#ifndef __BSP_IPA_H
#define __BSP_IPA_H

#include "gd32h7xx.h"

//把 RGB565 源缓冲整屏搬运到 TLI 图层0 显存，配置完还需调用 ipa_transfer_enable() 启动
void ipa_config(uint32_t src_addr);

#endif
