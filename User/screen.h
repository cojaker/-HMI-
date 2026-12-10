#ifndef __SCREEN_H
#define	__SCREEN_H

#include "stdint.h"

typedef enum 
{
   rgb_800_480_default = 0,
   rgb_800_480_5inch_1,
   rgb_800_480_7inch_1,
   rgb_480_272_4_3inch_1,    
   SCREEN_ITEM_NUM 
}screen_item_t;


/*
  根据实际所用液晶屏幕数据手册参数配置
  配置值不唯一，多实测调整为准
  注意此定义的像素时钟PLL M N R参数与实际芯片、晶振、时钟源有关
*/   
typedef struct 
{   
    uint8_t hsw;  	  //HSYNC宽度  
    uint8_t hbp;      //HSYNC后的无效像素
    uint8_t hfp;  	  //HSYNC前的无效像素
    
    uint8_t vsw;      //VSYNC宽度
    uint8_t vbp;      //VSYNC后的无效行数
    uint8_t vfp;  	  //VSYNC前的无效行数
  
    uint16_t pixel_width;   //分辨率宽
    uint16_t pixel_height;  //分辨率高
    
    uint16_t PLL2_PSC;   //像素时钟源对应的PLL2_PSC
    uint16_t PLL2_N;     //像素时钟源对应的PLL2_N
    uint16_t PLL2_P;     //像素时钟源对应的PLL2_P 
    uint16_t PLL2_Q;     //像素时钟源对应的PLL2_Q 
    uint16_t PLL2_R;     //像素时钟源对应的PLL2_R 
    
}screen_parameter_t;
  


void                Screen_Set_Item(screen_item_t screen);
screen_item_t       Screen_Get_Item(void);
screen_parameter_t* Screen_Get_Param(screen_item_t screen);

#endif /* __SCREEN_H */
