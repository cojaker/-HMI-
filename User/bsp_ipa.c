#include "bsp_ipa.h"
#include "bsp_lcd_display.h"

//IPA 整屏搬运：源为 LVGL 渲染缓冲（RGB565），目标为 TLI 图层0 显存（RGB565）
//配置完成后由调用者执行 ipa_transfer_enable() 启动搬运，再等 FTF 标志
void ipa_config(uint32_t src_addr){
	ipa_destination_parameter_struct	ipa_destination_init_struct;
	ipa_foreground_parameter_struct		ipa_fg_init_struct;
	uint16_t width = LCD_Get_Active_Width();
	uint16_t height = LCD_Get_Active_Height();

	rcu_periph_clock_enable(RCU_IPA);

	ipa_deinit();
	//前景内存直接搬到目标内存，不做像素格式转换
	ipa_pixel_format_convert_mode_set(IPA_FGTODE);

	//目标：图层0 显存，RGB565，整屏，行偏移为 0
	ipa_destination_init_struct.destination_pf = IPA_DPF_RGB565;
	ipa_destination_init_struct.destination_memaddr = LTDC_LAYER0_FRAMEBUFFER;
	ipa_destination_init_struct.destination_pregreen = 0;
	ipa_destination_init_struct.destination_preblue = 0;
	ipa_destination_init_struct.destination_prered = 0;
	ipa_destination_init_struct.destination_prealpha = 0;
	ipa_destination_init_struct.destination_lineoff = 0;
	ipa_destination_init_struct.image_height = height;
	ipa_destination_init_struct.image_width = width;
	ipa_destination_init_struct.image_rotate = DESTINATION_ROTATE_0;
	ipa_destination_init_struct.image_hor_decimation = DESTINATION_HORDECIMATE_DISABLE;
	ipa_destination_init_struct.image_ver_decimation = DESTINATION_VERDECIMATE_DISABLE;
	ipa_destination_init_struct.image_bilinear_xscale = 0;
	ipa_destination_init_struct.image_bilinear_yscale = 0;
	ipa_destination_init_struct.image_scaling_width = 0;
	ipa_destination_init_struct.image_scaling_height = 0;
	ipa_destination_init(&ipa_destination_init_struct);

	//前景：源缓冲，RGB565，无 Alpha 混合，不使用隔行
	ipa_fg_init_struct.foreground_memaddr = src_addr;
	ipa_fg_init_struct.foreground_pf = FOREGROUND_PPF_RGB565;
	ipa_fg_init_struct.foreground_alpha_algorithm = IPA_FG_ALPHA_MODE_0;
	ipa_fg_init_struct.foreground_prealpha = 0x0;
	ipa_fg_init_struct.foreground_lineoff = 0x0;
	ipa_fg_init_struct.foreground_preblue = 0x0;
	ipa_fg_init_struct.foreground_pregreen = 0x0;
	ipa_fg_init_struct.foreground_prered = 0x0;
	ipa_fg_init_struct.foreground_interlace_mode = 0;
	ipa_fg_init_struct.foreground_efuv_memaddr = 0;
	ipa_foreground_init(&ipa_fg_init_struct);

	//清掉上一次传输完成的标志，否则调用者的等待循环会立即返回
	ipa_interrupt_flag_clear(IPA_INT_FLAG_FTF);
}
