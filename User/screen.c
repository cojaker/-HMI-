/**
  ******************************************************************************
  * @file    screen
  * @author  embedfire
  * @brief   
  ******************************************************************************
  * @attention
  *
  ******************************************************************************
  */

#include "screen.h"

screen_item_t      screen_select;

screen_parameter_t screen_device[SCREEN_ITEM_NUM] =
{ 
   /* rgb_888_800_480_default
      LTDC Clock= 25M / 5 * 48 / 10 =24M
   */ 
   {  
     .hsw = 1,
     .hbp = 46,
     .hfp = 40,
       
     .vsw = 3,
     .vbp = 23,
     .vfp = 13, 

     .pixel_width = 800,
     .pixel_height = 480,
       
     .PLL2_PSC = 25,
     .PLL2_N   = 300,
     .PLL2_P   = 3,   
     .PLL2_Q   = 3,
     .PLL2_R   = 3        
   },
      
   
   /* rgb_888_800_480_5inch_1
      LTDC Clock= 25M / 5 * 48 / 10 =24M
   */      
   {
     .hsw = 1,
     .hbp = 46,
     .hfp = 40,
       
     .vsw = 3,
     .vbp = 23,
     .vfp = 13, 

     .pixel_width = 800,
     .pixel_height = 480,
      
     .PLL2_PSC = 25,
     .PLL2_N   = 360,
     .PLL2_P   = 2,   
     .PLL2_Q   = 2,
     .PLL2_R   = 2     
   },

   
   /* rgb_888_800_480_7inch_1
      LTDC Clock= 25M / 5 * 48 / 10 =24M
   */     
   {
     .hsw = 1,
     .hbp = 46,
     .hfp = 40,
       
     .vsw = 3,
     .vbp = 23,
     .vfp = 13, 

     .pixel_width = 800,
     .pixel_height = 480,
       
     .PLL2_PSC = 25,
     .PLL2_N   = 360,
     .PLL2_P   = 2,   
     .PLL2_Q   = 2,
     .PLL2_R   = 2        
   },

    
   /* rgb_888_480_272_4_3inch_1
      LTDC Clock= 25M / 5 * 48 / 10 =24M
   */   
   {
     .hsw = 41,
     .hbp = 8,
     .hfp = 4,
       
     .vsw = 10,
     .vbp = 2,
     .vfp = 4, 

     .pixel_width = 480,
     .pixel_height = 272,
       
     .PLL2_PSC = 25,
     .PLL2_N   = 300,
     .PLL2_P   = 3,   
     .PLL2_Q   = 3,
     .PLL2_R   = 3         
   },
};


void Screen_Set_Item(screen_item_t screen)
{
   screen_select = screen;   
}


screen_item_t Screen_Get_Item(void)
{
   return  screen_select;   
}


screen_parameter_t* Screen_Get_Param(screen_item_t screen)
{
    return &screen_device[screen];
}


/*********************************************END OF FILE**********************/
