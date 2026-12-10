/**
  ******************************************************************************
  * @file    bsp_lcd_display.c
  * @author  embedfire
  * @brief   
  ******************************************************************************
  * @attention
  *
  ******************************************************************************
  */

#include "bsp_lcd_display.h"
#include "screen.h"

screen_parameter_t* param;

/* 当前绘图目标图层：0 为图层0，1 为图层1 */
static uint8_t lcd_active_layer = 0;

void LCD_Display_Init(void)
{     
    
    tli_parameter_struct               tli_init_struct;
    tli_layer_parameter_struct         tli_layer_init_struct;
    
    param =  Screen_Get_Param(Screen_Get_Item());
    
    rcu_periph_clock_enable(RCU_TLI);

    /* configure the pll2 input and output clock range */
    rcu_pll_input_output_clock_range_config(IDX_PLL2, RCU_PLL2RNG_1M_2M, RCU_PLL2VCO_150M_420M);
    /* configure the PLL2 clock: CK_PLL2P/CK_PLL2Q/CK_PLL2R = HXTAL_VALUE / 25 * 500 / 3 */
    if(ERROR == rcu_pll2_config(param->PLL2_PSC, param->PLL2_N, param->PLL2_P, param->PLL2_Q, param->PLL2_R)) 
    {
        while(1);
    }
    /* enable PLL2R clock output */
    rcu_pll_clock_output_enable(RCU_PLL2R);
    rcu_tli_clock_div_config(RCU_PLL2R_DIV8);

    rcu_osci_on(RCU_PLL2_CK);

    if(ERROR == rcu_osci_stab_wait(RCU_PLL2_CK)) 
    {
        while(1);
    }

    /* 配置TLI参数结构 */
    /*信号极性配置*/
    /* 行同步信号极性 */
    tli_init_struct.signalpolarity_hs = TLI_HSYN_ACTLIVE_LOW;                                                   //水平同步极性，设置低电平或是高电平有效
    /* 垂直同步信号极性 */  
    tli_init_struct.signalpolarity_vs = TLI_VSYN_ACTLIVE_LOW;                                                   //垂直同步极性
    /* 数据使能信号极性 */
    tli_init_struct.signalpolarity_de = TLI_DE_ACTLIVE_LOW;                                                     //数据使能极性
    /* 像素同步时钟极性 */ 
    tli_init_struct.signalpolarity_pixelck = TLI_PIXEL_CLOCK_TLI;                                               //像素时钟极性
    /* LCD显示定时配置 */
    tli_init_struct.synpsz_hpsz =  param->hsw - 1;                                                  //水平同步宽度
    tli_init_struct.synpsz_vpsz = param->vsw - 1;                                                   //垂直同步宽度
    tli_init_struct.backpsz_hbpsz = param->hsw + param->hbp - 1;                                    //水平同步后沿宽度
    tli_init_struct.backpsz_vbpsz = param->vsw + param->vbp - 1;                                    //垂直同步后沿高度
    tli_init_struct.activesz_hasz = param->hsw + param->hbp + param->pixel_width - 1;               //有效宽度
    tli_init_struct.activesz_vasz = param->vsw + param->vbp + param->pixel_height - 1;              //有效高度
    tli_init_struct.totalsz_htsz = param->hsw + param->hbp + param->pixel_width + param->hfp- 1;    //总宽度
    tli_init_struct.totalsz_vtsz = param->vsw + param->vbp + param->pixel_height + param->vfp- 1;   //总高度    
    tli_init_struct.backcolor_red =     0xFF;			//屏幕背景层红色部分
    tli_init_struct.backcolor_green =   0xFF;			//屏幕背景层绿色部分
    tli_init_struct.backcolor_blue =    0xFF;			//屏幕背景色蓝色部分
    
    tli_init(&tli_init_struct);    


    /* TLI layer0配置 */
    /* TLI窗口大小配置 */
    tli_layer_init_struct.layer_window_leftpos = 00+0+param->hsw + param->hbp;
    tli_layer_init_struct.layer_window_rightpos = (param->pixel_width + param->hsw + param->hbp - 1);
    tli_layer_init_struct.layer_window_toppos = 00+0+param->vsw + param->vbp;
    tli_layer_init_struct.layer_window_bottompos = (param->pixel_height + 0 + param->vsw + param->vbp - 1);
    /* TLI窗口像素格式配置 */
    tli_layer_init_struct.layer_ppf = USB_PIXEL_FORMAT;     //TLI_LxPPF  PPF[2:0]
    // 定义变量用于存储每个像素的字节数
    uint32_t bytes_per_pixel = 0;
    /* 根据像素格式计算每个像素占用的字节数 */
    if (USB_PIXEL_FORMAT == LAYER_PPF_ARGB8888) {
        bytes_per_pixel = 4;
    } else if (USB_PIXEL_FORMAT == LAYER_PPF_RGB888) {
        bytes_per_pixel = 3;
    } else if (USB_PIXEL_FORMAT == LAYER_PPF_RGB565 || 
               USB_PIXEL_FORMAT == LAYER_PPF_ARGB1555 || 
               USB_PIXEL_FORMAT == LAYER_PPF_ARGB4444 ||
               USB_PIXEL_FORMAT == LAYER_PPF_AL88) {
        bytes_per_pixel = 2;
    } else if (USB_PIXEL_FORMAT == LAYER_PPF_L8 || 
               USB_PIXEL_FORMAT == LAYER_PPF_AL44) {
        bytes_per_pixel = 1;
    } else {
        // 默认兜底为2字节，防止除零或异常
        bytes_per_pixel = 2; 
    }
    /* TLI窗口指定alpha配置 */
    tli_layer_init_struct.layer_sa = 0xff;                   //层透明度 255为完全不透明
    /* TLI层默认alpha R、G、B值配置 */
    tli_layer_init_struct.layer_default_blue = 0x00;        //该层显示范围外的颜色
    tli_layer_init_struct.layer_default_green = 0x00;       
    tli_layer_init_struct.layer_default_red = 0x00;
    tli_layer_init_struct.layer_default_alpha = 0;
    /* TLI窗口混合配置 */
    tli_layer_init_struct.layer_acf1 = LAYER_ACF1_SA;       //层混合模式 归一化的像素 Alpha 乘以归一化的恒定 Alpha
    tli_layer_init_struct.layer_acf2 = LAYER_ACF1_SA;       //111：归一化的像素 Alpha 乘以归一化的恒定 Alpha       
    /* TLI层帧缓冲基址配置 */
    /* 该成员应写入(一行像素数据占用的字节数+3)
    Line Lenth = 行有效像素个数 x 每个像素的字节数 + 3 
    行有效像素个数 = LCD_PIXEL_WIDTH 
    每个像素的字节数 = 2（RGB565/RGB1555）/ 3 (RGB888)/ 4（ARGB8888） */
    tli_layer_init_struct.layer_frame_bufaddr = LTDC_LAYER0_FRAMEBUFFER;     //缓存地址
    tli_layer_init_struct.layer_frame_line_length = ((param->pixel_width * bytes_per_pixel) + 3);       //行长度 这个值为一行的字节数+3
    tli_layer_init_struct.layer_frame_buf_stride_offset = (param->pixel_width * bytes_per_pixel);       //步幅偏移 定义了从某行起始处到下一行起始处之间的字节数
    tli_layer_init_struct.layer_frame_total_line_number = param->pixel_height;            //总行数 定义了一帧行数
    tli_layer_init(LAYER0, &tli_layer_init_struct);
    //关闭抖动，有些颜色可能不在rgb565范围内，抖动功能打开以后就会去用其他颜色去逼近那个颜色，屏幕尺寸大同时像素密度又比较小的话，可能会有颗粒现象
    tli_dither_config(TLI_DITHER_DISABLE);
    
    tli_layer_enable(LAYER0);
    /* 重新加载配置 */
    tli_reload_config(TLI_REQUEST_RELOAD_EN);
    tli_enable();    
    
}


void LCD_Display_Pin_Init(void)
{   
    /* 使能LCD使用到的引脚时钟 */
    //红色数据线
    LTDC_R3_GPIO_CLK_ENABLE(LTDC_R3_GPIO_CLK);
    LTDC_R4_GPIO_CLK_ENABLE(LTDC_R4_GPIO_CLK);
    LTDC_R5_GPIO_CLK_ENABLE(LTDC_R5_GPIO_CLK);
    LTDC_R6_GPIO_CLK_ENABLE(LTDC_R6_GPIO_CLK);
    LTDC_R7_GPIO_CLK_ENABLE(LTDC_R7_GPIO_CLK);
    //绿色数据线
    LTDC_G2_GPIO_CLK_ENABLE(LTDC_G2_GPIO_CLK);
    LTDC_G3_GPIO_CLK_ENABLE(LTDC_G3_GPIO_CLK);
    LTDC_G4_GPIO_CLK_ENABLE(LTDC_G4_GPIO_CLK);
    LTDC_G5_GPIO_CLK_ENABLE(LTDC_G5_GPIO_CLK);
    LTDC_G6_GPIO_CLK_ENABLE(LTDC_G6_GPIO_CLK);
    LTDC_G7_GPIO_CLK_ENABLE(LTDC_G7_GPIO_CLK);
    //蓝色数据线
    LTDC_B3_GPIO_CLK_ENABLE(LTDC_B3_GPIO_CLK);
    LTDC_B4_GPIO_CLK_ENABLE(LTDC_B4_GPIO_CLK);
    LTDC_B5_GPIO_CLK_ENABLE(LTDC_B5_GPIO_CLK);
    LTDC_B6_GPIO_CLK_ENABLE(LTDC_B6_GPIO_CLK);
    LTDC_B7_GPIO_CLK_ENABLE(LTDC_B7_GPIO_CLK);
    
    LTDC_CLK_GPIO_CLK_ENABLE(LTDC_CLK_GPIO_CLK);
    LTDC_HSYNC_GPIO_CLK_ENABLE(LTDC_HSYNC_GPIO_CLK);
    LTDC_VSYNC_GPIO_CLK_ENABLE(LTDC_VSYNC_GPIO_CLK);
    LTDC_DE_GPIO_CLK_ENABLE(LTDC_DE_GPIO_CLK);
    LTDC_BL_GPIO_CLK_ENABLE(LTDC_BL_GPIO_CLK);

    /* GPIO配置 */
    /* 红色数据线 */  

    gpio_af_set(LTDC_R3_GPIO_PORT, LTDC_R3_GPIO_AF, LTDC_R3_GPIO_PIN);
    gpio_mode_set(LTDC_R3_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_R3_GPIO_PIN);
    gpio_output_options_set(LTDC_R3_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_R3_GPIO_PIN);

    gpio_af_set(LTDC_R4_GPIO_PORT, LTDC_R4_GPIO_AF, LTDC_R4_GPIO_PIN);
    gpio_mode_set(LTDC_R4_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_R4_GPIO_PIN);
    gpio_output_options_set(LTDC_R4_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_R4_GPIO_PIN);

    gpio_af_set(LTDC_R5_GPIO_PORT, LTDC_R5_GPIO_AF, LTDC_R5_GPIO_PIN);
    gpio_mode_set(LTDC_R5_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_R5_GPIO_PIN);
    gpio_output_options_set(LTDC_R5_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_R5_GPIO_PIN);
    
    gpio_af_set(LTDC_R6_GPIO_PORT, LTDC_R6_GPIO_AF, LTDC_R6_GPIO_PIN);
    gpio_mode_set(LTDC_R6_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_R6_GPIO_PIN);
    gpio_output_options_set(LTDC_R6_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_R6_GPIO_PIN);
    
    gpio_af_set(LTDC_R7_GPIO_PORT, LTDC_R7_GPIO_AF, LTDC_R7_GPIO_PIN);
    gpio_mode_set(LTDC_R7_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_R7_GPIO_PIN);
    gpio_output_options_set(LTDC_R7_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_R7_GPIO_PIN);
    
    //绿色数据线
    gpio_af_set(LTDC_G2_GPIO_PORT, LTDC_G2_GPIO_AF, LTDC_G2_GPIO_PIN);
    gpio_mode_set(LTDC_G2_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_G2_GPIO_PIN);
    gpio_output_options_set(LTDC_G2_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_G2_GPIO_PIN);
    
    gpio_af_set(LTDC_G3_GPIO_PORT, LTDC_G3_GPIO_AF, LTDC_G3_GPIO_PIN);
    gpio_mode_set(LTDC_G3_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_G3_GPIO_PIN);
    gpio_output_options_set(LTDC_G3_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_G3_GPIO_PIN);

    gpio_af_set(LTDC_G4_GPIO_PORT, LTDC_G4_GPIO_AF, LTDC_G4_GPIO_PIN);
    gpio_mode_set(LTDC_G4_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_G4_GPIO_PIN);
    gpio_output_options_set(LTDC_G4_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_G4_GPIO_PIN);

    gpio_af_set(LTDC_G5_GPIO_PORT, LTDC_G5_GPIO_AF, LTDC_G5_GPIO_PIN);
    gpio_mode_set(LTDC_G5_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_G5_GPIO_PIN);
    gpio_output_options_set(LTDC_G5_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_G5_GPIO_PIN);
    
    gpio_af_set(LTDC_G6_GPIO_PORT, LTDC_G6_GPIO_AF, LTDC_G6_GPIO_PIN);
    gpio_mode_set(LTDC_G6_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_G6_GPIO_PIN);
    gpio_output_options_set(LTDC_G6_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_G6_GPIO_PIN);
    
    gpio_af_set(LTDC_G7_GPIO_PORT, LTDC_G7_GPIO_AF, LTDC_G7_GPIO_PIN);
    gpio_mode_set(LTDC_G7_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_G7_GPIO_PIN);
    gpio_output_options_set(LTDC_G7_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_G7_GPIO_PIN);
  
    //蓝色数据线
    gpio_af_set(LTDC_B3_GPIO_PORT, LTDC_B3_GPIO_AF, LTDC_B3_GPIO_PIN);
    gpio_mode_set(LTDC_B3_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_B3_GPIO_PIN);
    gpio_output_options_set(LTDC_B3_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_B3_GPIO_PIN);

    gpio_af_set(LTDC_B4_GPIO_PORT, LTDC_B4_GPIO_AF, LTDC_B4_GPIO_PIN);
    gpio_mode_set(LTDC_B4_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_B4_GPIO_PIN);
    gpio_output_options_set(LTDC_B4_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_B4_GPIO_PIN);

    gpio_af_set(LTDC_B5_GPIO_PORT, LTDC_B5_GPIO_AF, LTDC_B5_GPIO_PIN);
    gpio_mode_set(LTDC_B5_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_B5_GPIO_PIN);
    gpio_output_options_set(LTDC_B5_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_B5_GPIO_PIN);
    
    gpio_af_set(LTDC_B6_GPIO_PORT, LTDC_B6_GPIO_AF, LTDC_B6_GPIO_PIN);
    gpio_mode_set(LTDC_B6_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_B6_GPIO_PIN);
    gpio_output_options_set(LTDC_B6_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_B6_GPIO_PIN);
    
    gpio_af_set(LTDC_B7_GPIO_PORT, LTDC_B7_GPIO_AF, LTDC_B7_GPIO_PIN);
    gpio_mode_set(LTDC_B7_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_B7_GPIO_PIN);
    gpio_output_options_set(LTDC_B7_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_B7_GPIO_PIN);
  
    //控制信号线
  
    gpio_af_set(LTDC_CLK_GPIO_PORT, LTDC_CLK_GPIO_AF, LTDC_CLK_GPIO_PIN);
    gpio_mode_set(LTDC_CLK_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_CLK_GPIO_PIN);
    gpio_output_options_set(LTDC_CLK_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_CLK_GPIO_PIN);
  
  
    gpio_af_set(LTDC_HSYNC_GPIO_PORT, LTDC_HSYNC_GPIO_AF, LTDC_HSYNC_GPIO_PIN);
    gpio_mode_set(LTDC_HSYNC_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_HSYNC_GPIO_PIN);
    gpio_output_options_set(LTDC_HSYNC_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_HSYNC_GPIO_PIN);
  
    gpio_af_set(LTDC_VSYNC_GPIO_PORT, LTDC_VSYNC_GPIO_AF, LTDC_VSYNC_GPIO_PIN);
    gpio_mode_set(LTDC_VSYNC_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_VSYNC_GPIO_PIN);
    gpio_output_options_set(LTDC_VSYNC_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_VSYNC_GPIO_PIN);
  
    gpio_af_set(LTDC_DE_GPIO_PORT, LTDC_DE_GPIO_AF, LTDC_DE_GPIO_PIN);
    gpio_mode_set(LTDC_DE_GPIO_PORT, GPIO_MODE_AF, GPIO_PUPD_NONE, LTDC_DE_GPIO_PIN);
    gpio_output_options_set(LTDC_DE_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_DE_GPIO_PIN);

    //背光BL                            
    gpio_mode_set(LTDC_BL_GPIO_PORT, GPIO_MODE_OUTPUT, GPIO_PUPD_PULLUP, LTDC_BL_GPIO_PIN);
    gpio_output_options_set(LTDC_BL_GPIO_PORT, GPIO_OTYPE_PP, GPIO_OSPEED_100_220MHZ, LTDC_BL_GPIO_PIN);
    gpio_bit_reset(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN);
}


void LCD_Display_BL_ENABLE(uint8_t state)
{
	if ( state == 1 )
    {
		 gpio_bit_set(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN);
    }        
	else if ( state == 0 )
    {
        gpio_bit_reset(LTDC_BL_GPIO_PORT, LTDC_BL_GPIO_PIN);
    } 
}


uint16_t LCD_Get_Layer0_Width(void)
{
    return param->pixel_width;  
}

uint16_t LCD_Get_Layer0_Height(void)
{
    return param->pixel_height;   
}

uint32_t LCD_Get_Layer0_FrameBuffer(void)
{
    return LTDC_LAYER0_FRAMEBUFFER;   
}

/*********************************************END OF FILE**********************/

/* 图层1初始化：像素格式 ARGB1555，与图层0做 Alpha 融合 */
void LCD_Layer1_Init(void)
{
    tli_layer_parameter_struct tli_layer1_init_struct;

    param = Screen_Get_Param(Screen_Get_Item());

    /* 窗口与图层0保持一致，铺满整个有效显示区 */
    tli_layer1_init_struct.layer_window_leftpos = param->hsw + param->hbp;
    tli_layer1_init_struct.layer_window_rightpos = (param->pixel_width + param->hsw + param->hbp - 1);
    tli_layer1_init_struct.layer_window_toppos = param->vsw + param->vbp;
    tli_layer1_init_struct.layer_window_bottompos = (param->pixel_height + param->vsw + param->vbp - 1);

    /* 像素格式：ARGB1555，最高位为 Alpha */
    tli_layer1_init_struct.layer_ppf = LAYER1_PIXEL_FORMAT;
    /* 常量 Alpha 给满，融合比例完全由每个像素的 Alpha 位决定 */
    tli_layer1_init_struct.layer_sa = 0xff;

    /* 图层显示范围外（窗口外）输出黑色全透明 */
    tli_layer1_init_struct.layer_default_blue = 0x00;
    tli_layer1_init_struct.layer_default_green = 0x00;
    tli_layer1_init_struct.layer_default_red = 0x00;
    tli_layer1_init_struct.layer_default_alpha = 0;

    /* 混合因子：像素 Alpha × 常量 Alpha */
    tli_layer1_init_struct.layer_acf1 = LAYER_ACF1_PASA;
    tli_layer1_init_struct.layer_acf2 = LAYER_ACF2_PASA;

    /* 帧缓冲基址：位于图层0之后 512KB，同在末 4MB 非缓存区 */
    tli_layer1_init_struct.layer_frame_bufaddr = LTDC_LAYER1_FRAMEBUFFER;
    tli_layer1_init_struct.layer_frame_line_length = ((param->pixel_width * 2) + 3);
    tli_layer1_init_struct.layer_frame_buf_stride_offset = (param->pixel_width * 2);
    tli_layer1_init_struct.layer_frame_total_line_number = param->pixel_height;

    tli_layer_init(LAYER1, &tli_layer1_init_struct);

    tli_layer_enable(LAYER1);
    tli_reload_config(TLI_REQUEST_RELOAD_EN);
}

/* 切换后续绘图操作的目标图层 */
void LCD_Select_Layer(uint8_t layer)
{
    lcd_active_layer = (layer == 0) ? 0 : 1;
}

uint8_t LCD_Get_Active_Layer(void)
{
    return lcd_active_layer;
}

uint32_t LCD_Get_Active_FrameBuffer(void)
{
    return (lcd_active_layer == 0) ? LTDC_LAYER0_FRAMEBUFFER : LTDC_LAYER1_FRAMEBUFFER;
}

uint16_t LCD_Get_Active_Width(void)
{
    return LCD_Get_Layer0_Width();
}

uint16_t LCD_Get_Active_Height(void)
{
    return LCD_Get_Layer0_Height();
}

uint32_t LCD_Get_Active_Format(void)
{
    return (lcd_active_layer == 0) ? USB_PIXEL_FORMAT : LAYER1_PIXEL_FORMAT;
}
/* 图层1 窗口配置：在 480x272 屏上开一个 (x,y) 起点、w*h 大小的叠加窗口
 * 说明：显存仍按整屏宽度（480 像素）排列，只是把窗口左上角对应到显存中的 (x,y)，
 *       这样绘图函数可以继续用屏幕绝对坐标，不需要换算成窗口内坐标 */
void LCD_Layer1_Window_Config(uint16_t x, uint16_t y, uint16_t w, uint16_t h)
{
    tli_layer_parameter_struct tli_layer1_init_struct;
    uint32_t screen_width;
    uint32_t fb_offset;

    param = Screen_Get_Param(Screen_Get_Item());
    screen_width = param->pixel_width;

    /* 边界保护：窗口不能超出屏幕 */
    if ((x + w) > param->pixel_width) {
        w = param->pixel_width - x;
    }
    if ((y + h) > param->pixel_height) {
        h = param->pixel_height - y;
    }

    /* 窗口在屏幕上的位置 */
    tli_layer1_init_struct.layer_window_leftpos = param->hsw + param->hbp + x;
    tli_layer1_init_struct.layer_window_rightpos = param->hsw + param->hbp + x + w - 1;
    tli_layer1_init_struct.layer_window_toppos = param->vsw + param->vbp + y;
    tli_layer1_init_struct.layer_window_bottompos = param->vsw + param->vbp + y + h - 1;

    /* 像素格式 ARGB1555，带 Alpha 位才能和图层0融合 */
    tli_layer1_init_struct.layer_ppf = LAYER1_PIXEL_FORMAT;
    tli_layer1_init_struct.layer_sa = 0xff;
    tli_layer1_init_struct.layer_default_blue = 0x00;
    tli_layer1_init_struct.layer_default_green = 0x00;
    tli_layer1_init_struct.layer_default_red = 0x00;
    tli_layer1_init_struct.layer_default_alpha = 0;

    /* 混合因子：像素 Alpha × 常量 Alpha */
    tli_layer1_init_struct.layer_acf1 = LAYER_ACF1_PASA;
    tli_layer1_init_struct.layer_acf2 = LAYER_ACF2_PASA;

    /* 显存起点：整屏显存中 (x,y) 对应的地址，行跨度仍按整屏宽度 */
    fb_offset = ((uint32_t)y * screen_width + x) * 2U;
    tli_layer1_init_struct.layer_frame_bufaddr = LTDC_LAYER1_FRAMEBUFFER + fb_offset;
    tli_layer1_init_struct.layer_frame_line_length = ((uint32_t)w * 2U + 3U);
    tli_layer1_init_struct.layer_frame_buf_stride_offset = (screen_width * 2U);
    tli_layer1_init_struct.layer_frame_total_line_number = h;

    tli_layer_init(LAYER1, &tli_layer1_init_struct);
    tli_layer_enable(LAYER1);
    tli_reload_config(TLI_REQUEST_RELOAD_EN);
}