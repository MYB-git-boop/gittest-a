#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include <sys/mman.h>
#include "lcd.h"
#include <math.h> // 需要数学库支持
#include<stdlib.h>
#include "buffer.h"  // 添加头文件

int fd_lcd = -1 ; //保存LCD屏幕文件的文件描述符
int* plcd = NULL ; //保存映射空间的首地址

/*
    LCD初始化：
    打开LCD屏幕文件，开启映射
*/
int Lcd_Init()
{
    fd_lcd = open("/dev/fb0",O_RDWR);
    if(fd_lcd == -1)
    {
        perror("lcd open:");
        return 0 ;
    }
    //2.开启映射
    plcd = mmap(   NULL,
                    1024*600*4,
                    PROT_READ | PROT_WRITE,
                    MAP_SHARED,
                    fd_lcd,
                    0
                );
    if(plcd == NULL )
    {
        printf("mmap error\n");
        return 0 ;
    }
}


/*
    LCD释放：
    接触映射，关闭LCD屏幕文件
*/
void Lcd_Free()
{
    munmap(plcd,1024*600*4);
    close(fd_lcd);
}

/*
    画点函数：
    给LCD上的任意一点(x,y)赋值为一个color
*/

void Draw_Point(int x, int y, int color)
{
    int *buf = Get_Back_Buffer();  // 获取当前绘制缓冲区
    if (x >= 0 && x < 1024 && y >= 0 && y < 600)
    {
        *(buf + x + 1024 * y) = color;
    }
}

void Draw_Color(int color)
{
    int *buf = Get_Back_Buffer();  // 获取后缓冲区
    for (int i = 0; i < 600; i++) {
        for (int j = 0; j < 1024; j++) {
            *(buf + j + 1024 * i) = color;
        }
    }
}



/*
    自动播放器：
        每隔一秒钟自动切换一个颜色显示
*/
void AT_Player()
{
    int color_buf[10] = {0xff0000 ,0xff00 ,0xff ,0xffffff,0,0xabcd,0x1234,0xff0,0xf8b,0x0bf8};
    int i = 0 ;
    int count = 0 ;
    while(1)
    {
        Draw_Color(color_buf[i++]);
        count++;
        if(count >= 50)
        {
            break;
        }
        if( i == 10)
        {
            i = 0 ;
        }
        sleep(1); //休眠一秒
    }
}


/*
画⚪函数

*/

void Draw_circle(int circle_x, int circle_y, int r, int color) {
    // 仅遍历圆的边界区域，提升效率
    for (int y = circle_y - r; y <= circle_y + r; y++) {
        for (int x = circle_x - r; x <= circle_x + r; x++) {
            // 检查像素是否在圆内
            if ((x - circle_x) * (x - circle_x) + (y - circle_y) * (y - circle_y) <= r * r) {
                // 确保坐标在屏幕范围内
                if (x >= 0 && x < 1024 && y >= 0 && y < 600) {
                    Draw_Point(x, y, color);
                }
            }
        }
    }
}


/*
清屏函数
*/
void Lcd_clear()
{
    for(int i=0;i<600;i++)
    {
        for(int j=0;j<1024;j++)
        {
            Draw_Point(j,i,0);
        }
    }
}









