#ifndef __BSP_LCD_DISPLAY_H
#define	__BSP_LCD_DISPLAY_H

#include "gd32h7xx.h"
#include "sdram.h"

#define LTDC_LAYER0_FRAMEBUFFER     LTDC_LAYER0_ADDR
#define USB_PIXEL_FORMAT            LAYER_PPF_RGB565

/* 图层1：叠加层，显存在图层0之后 512KB 处；位于 SDRAM 末 4MB 非缓存区内 */
#define LTDC_LAYER1_FRAMEBUFFER     LTDC_LAYER1_ADDR
#define LAYER1_PIXEL_FORMAT         LAYER_PPF_ARGB1555

//红色数据线

#define LTDC_R3_GPIO_PORT        	    GPIOA
#define LTDC_R3_GPIO_CLK        	    RCU_GPIOA
#define LTDC_R3_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_R3_GPIO_PIN         	    GPIO_PIN_15
#define LTDC_R3_GPIO_AF			        GPIO_AF_9

#define LTDC_R4_GPIO_PORT        	    GPIOH
#define LTDC_R4_GPIO_CLK       	        RCU_GPIOH
#define LTDC_R4_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_R4_GPIO_PIN         	    GPIO_PIN_10
#define LTDC_R4_GPIO_AF			        GPIO_AF_14

#define LTDC_R5_GPIO_PORT        	    GPIOH
#define LTDC_R5_GPIO_CLK       	        RCU_GPIOH
#define LTDC_R5_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_R5_GPIO_PIN         	    GPIO_PIN_11
#define LTDC_R5_GPIO_AF			        GPIO_AF_14

#define LTDC_R6_GPIO_PORT        	    GPIOA
#define LTDC_R6_GPIO_CLK        	    RCU_GPIOA
#define LTDC_R6_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_R6_GPIO_PIN         	    GPIO_PIN_8
#define LTDC_R6_GPIO_AF			        GPIO_AF_14

#define LTDC_R7_GPIO_PORT        	    GPIOG
#define LTDC_R7_GPIO_CLK       	        RCU_GPIOG
#define LTDC_R7_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_R7_GPIO_PIN         	    GPIO_PIN_6
#define LTDC_R7_GPIO_AF			        GPIO_AF_14

//绿色数据线
#define LTDC_G2_GPIO_PORT        	    GPIOC
#define LTDC_G2_GPIO_CLK        	    RCU_GPIOC
#define LTDC_G2_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_G2_GPIO_PIN         	    GPIO_PIN_0
#define LTDC_G2_GPIO_AF			        GPIO_AF_11

#define LTDC_G3_GPIO_PORT        	    GPIOG
#define LTDC_G3_GPIO_CLK        	    RCU_GPIOG
#define LTDC_G3_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_G3_GPIO_PIN         	    GPIO_PIN_10
#define LTDC_G3_GPIO_AF			        GPIO_AF_9

#define LTDC_G4_GPIO_PORT        	    GPIOH
#define LTDC_G4_GPIO_CLK       	        RCU_GPIOH
#define LTDC_G4_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_G4_GPIO_PIN         	    GPIO_PIN_15
#define LTDC_G4_GPIO_AF			        GPIO_AF_14

#define LTDC_G5_GPIO_PORT        	    GPIOH
#define LTDC_G5_GPIO_CLK       	        RCU_GPIOH
#define LTDC_G5_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_G5_GPIO_PIN         	    GPIO_PIN_4
#define LTDC_G5_GPIO_AF			        GPIO_AF_9

#define LTDC_G6_GPIO_PORT        	    GPIOC
#define LTDC_G6_GPIO_CLK        	    RCU_GPIOC
#define LTDC_G6_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_G6_GPIO_PIN         	    GPIO_PIN_7
#define LTDC_G6_GPIO_AF			        GPIO_AF_14

#define LTDC_G7_GPIO_PORT        	    GPIOD
#define LTDC_G7_GPIO_CLK       	        RCU_GPIOD
#define LTDC_G7_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_G7_GPIO_PIN         	    GPIO_PIN_3
#define LTDC_G7_GPIO_AF			        GPIO_AF_14

//蓝色数据线
#define LTDC_B3_GPIO_PORT        	    GPIOG
#define LTDC_B3_GPIO_CLK       	        RCU_GPIOG
#define LTDC_B3_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_B3_GPIO_PIN         	    GPIO_PIN_11
#define LTDC_B3_GPIO_AF			        GPIO_AF_14

#define LTDC_B4_GPIO_PORT        	    GPIOG
#define LTDC_B4_GPIO_CLK       	        RCU_GPIOG
#define LTDC_B4_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_B4_GPIO_PIN         	    GPIO_PIN_12
#define LTDC_B4_GPIO_AF			        GPIO_AF_9

#define LTDC_B5_GPIO_PORT        	    GPIOB
#define LTDC_B5_GPIO_CLK       	        RCU_GPIOB
#define LTDC_B5_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_B5_GPIO_PIN         	    GPIO_PIN_5
#define LTDC_B5_GPIO_AF			        GPIO_AF_3

#define LTDC_B6_GPIO_PORT        	    GPIOB
#define LTDC_B6_GPIO_CLK      	        RCU_GPIOB
#define LTDC_B6_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_B6_GPIO_PIN         	    GPIO_PIN_8
#define LTDC_B6_GPIO_AF		            GPIO_AF_14

#define LTDC_B7_GPIO_PORT        	    GPIOB
#define LTDC_B7_GPIO_CLK        	    RCU_GPIOB
#define LTDC_B7_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_B7_GPIO_PIN         	    GPIO_PIN_9
#define LTDC_B7_GPIO_AF			        GPIO_AF_14

//控制信号线
/*像素时钟CLK*/
#define LTDC_CLK_GPIO_PORT              GPIOB
#define LTDC_CLK_GPIO_CLK       	    RCU_GPIOB
#define LTDC_CLK_GPIO_CLK_ENABLE        rcu_periph_clock_enable
#define LTDC_CLK_GPIO_PIN               GPIO_PIN_3
#define LTDC_CLK_GPIO_AF			    GPIO_AF_2
/*水平同步信号HSYNC*/
#define LTDC_HSYNC_GPIO_PORT            GPIOC
#define LTDC_HSYNC_GPIO_CLK             RCU_GPIOC
#define LTDC_HSYNC_GPIO_CLK_ENABLE      rcu_periph_clock_enable
#define LTDC_HSYNC_GPIO_PIN             GPIO_PIN_6
#define LTDC_HSYNC_GPIO_AF			    GPIO_AF_14
/*垂直同步信号VSYNC*/
#define LTDC_VSYNC_GPIO_PORT            GPIOA
#define LTDC_VSYNC_GPIO_CLK             RCU_GPIOA
#define LTDC_VSYNC_GPIO_CLK_ENABLE      rcu_periph_clock_enable
#define LTDC_VSYNC_GPIO_PIN             GPIO_PIN_4
#define LTDC_VSYNC_GPIO_AF			    GPIO_AF_14

/*数据使能信号DE*/
#define LTDC_DE_GPIO_PORT               GPIOF
#define LTDC_DE_GPIO_CLK                RCU_GPIOF
#define LTDC_DE_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_DE_GPIO_PIN                GPIO_PIN_10
#define LTDC_DE_GPIO_AF			        GPIO_AF_14

/*液晶屏背光信号，高电平使能*/
#define LTDC_BL_GPIO_PORT               GPIOG
#define LTDC_BL_GPIO_CLK                RCU_GPIOG
#define LTDC_BL_GPIO_CLK_ENABLE         rcu_periph_clock_enable
#define LTDC_BL_GPIO_PIN                GPIO_PIN_3
#define LTDC_BL_GPIO_AF			        GPIO_AF_14



void LCD_Display_Init(void);
void LCD_Display_Pin_Init(void);

void LCD_Display_BL_ENABLE(uint8_t state);
uint16_t LCD_Get_Layer0_Width(void);
uint16_t LCD_Get_Layer0_Height(void);
uint32_t LCD_Get_Layer0_FrameBuffer(void);

void LCD_Layer1_Init(void);
void LCD_Layer1_Window_Config(uint16_t x, uint16_t y, uint16_t w, uint16_t h);
void LCD_Select_Layer(uint8_t layer);
uint8_t LCD_Get_Active_Layer(void);
uint32_t LCD_Get_Active_FrameBuffer(void);
uint16_t LCD_Get_Active_Width(void);
uint16_t LCD_Get_Active_Height(void);
uint32_t LCD_Get_Active_Format(void);

#endif /* __BSP_LCD_DISPLAY_H */
