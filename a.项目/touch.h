#ifndef __TOUCH_H__
#define __TOUCH_H__
#include <linux/input.h>

//宏定义四个滑动方向
#define ERR 0
#define UP 1
#define DOWN 2
#define LEFT 3
#define RIGHT 4
#define AT   5  //单击

//坐标结构体
typedef struct point
{
    int x;  //保存横坐标的值
    int y;  //保存纵坐标的值
}Point;



/*
    获取手指点击坐标,通过函数返回值返回
*/
Point Get_xy();

/*
    获取手指滑动方向,通过函数返回值返回
*/
int Get_Dir();



#endif