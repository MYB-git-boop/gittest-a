#ifndef __LCD_H__
#define __LCD_H__

/*
    LCD初始化：
    打开LCD屏幕文件，开启映射
*/
int Lcd_Init();

/*
    LCD释放：
    接触映射，关闭LCD屏幕文件
*/
void Lcd_Free();

/*
    画点函数：
    给LCD上的任意一点(x,y)赋值为一个color
*/
void Draw_Point(int x , int y , int color);

/*
    满屏显示 color 颜色
*/
void Draw_Color(int color);

/*
    自动播放器：
        每隔一秒钟自动切换一个颜色显示
*/
void AT_Player();

/*
    在LCD的(x,y)处为起点，显示一个长为l,宽为n,颜色为 color的长方形
*/
void Draw_Square(int x , int y , int l , int n , int color);

/*
    在LCD 的(x,y)处为圆心，显示一个半径为 r ，颜色为 color 的实心圆
*/
void Draw_Cy(int x , int y , int r , int color);

/*
    在 LCD的(x,y)处为起点，边长为 n 为 ,颜色为 color 的正方形
*/
void Draw_ZFX(int x , int y , int n , int color);

/*
    手动切换显示UI
*/
void Change_UI(int flag);

/*
    自动切换UI
*/
void AT_UI();



#endif