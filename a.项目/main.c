

#include "touch.h"
#include "lcd.h"
#include "bmp.h"
#include <stdio.h>
#include "DouDizhu.h"
#include "buffer.h"  // 添加头文件
#include "mplayer.h"
#include"2048.h"


#define BUTTON_OPENGAME_DOUDIZHU_X  280
#define BUTTON_OPENGAME_DOUDIZHU_Y  382
#define BUTTON_OPENGAME_DOUYIN_X  480
#define BUTTON_OPENGAME_DOUYIN_Y  382
#define BUTTON_OPENGAME_2048_X 680
#define BUTTON_OPENGAME_2048_Y 382

#define BUTTON_OPENGAME_WIDTH 150
#define BUTTON_OPENGAME_HEIGHT 150
int istouchopen(int x, int y)
{
  //开始游戏按钮位置doudizhu_game.bmp
    if (x >= BUTTON_OPENGAME_DOUDIZHU_X && x <= (BUTTON_OPENGAME_DOUDIZHU_X + BUTTON_OPENGAME_WIDTH) &&
        y >= BUTTON_OPENGAME_DOUDIZHU_Y && y <= (BUTTON_OPENGAME_DOUDIZHU_Y + BUTTON_OPENGAME_HEIGHT))
    {
        return 0;
    }
    if(x>= BUTTON_OPENGAME_DOUYIN_X && x <= (BUTTON_OPENGAME_DOUYIN_X + BUTTON_OPENGAME_WIDTH) &&
        y >= BUTTON_OPENGAME_DOUYIN_Y && y <= (BUTTON_OPENGAME_DOUYIN_Y + BUTTON_OPENGAME_HEIGHT))
    {
        return 1; // 返回1表示点击了视频播放器
    }
    if(x>=BUTTON_OPENGAME_2048_X&&x<(BUTTON_OPENGAME_2048_X+BUTTON_OPENGAME_WIDTH)&&
        y>=BUTTON_OPENGAME_2048_Y&&y<=(BUTTON_OPENGAME_2048_Y+BUTTON_OPENGAME_HEIGHT))
        {
            return 2;
        }
    return -1;
}


void background_show(){
  Show_Bmp("./pic/ui_background.bmp",0 ,0);
  Show_Bmp("./pic/game_doudizhu.bmp",BUTTON_OPENGAME_DOUDIZHU_X ,BUTTON_OPENGAME_DOUDIZHU_Y);
  Show_Bmp("./pic/douyin.bmp",BUTTON_OPENGAME_DOUYIN_X ,BUTTON_OPENGAME_DOUYIN_Y); 
 Show_Bmp("./pic/2048game.bmp",BUTTON_OPENGAME_2048_X,BUTTON_OPENGAME_2048_Y);
}
int main()
{
    // 初始化LCD
    Lcd_Init();
    
    // 初始化双缓冲
    Init_Double_Buffer();
    while (1)
    {
      background_show();
      Swap_Buffers();  // 确保背景显示
      Point touch = Get_xy();
        if (touch.x != -1 && touch.y != -1) {
            // 检查是否点击了开始游戏按钮
          switch (istouchopen(touch.x, touch.y))
          {
            // 如果点击了开始游戏按钮斗地主
          case 0:
             game_over_set();
            /* code */
            break;
            //视频播放器
          case 1:
            mplayer_playing();
            // 退出游戏
            break;
          case 2:
            gameplaying2048();
            break;
          default:
            break;
          }
        }
    }
    
    // 释放资源
    Lcd_Free();
    
    return 0;
}