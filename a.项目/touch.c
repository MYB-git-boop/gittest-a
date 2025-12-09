#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include "touch.h"
#include <stdlib.h>


/*
    获取手指点击坐标,通过函数返回值返回
*/
Point Get_xy()
{
    Point p ; //保存获取到的坐标
    p.x = -1 ;
    p.y = -1 ;
    //1.打开触摸屏文件
    int fd = open("/dev/input/event6",O_RDWR);
    if(fd == -1)
    {
        perror("open event :");
        return p ;
    }

    //2.从文件中读取数据
    struct input_event ev ; //保存从文件中读取到的数据
    while(1)
    {
        int ret = read(fd,&ev,sizeof(ev));
        //如果读取到的数据缺失，就舍弃这一组数据，重新读
        if(ret != sizeof(ev))
        {
            continue ;
        }

        //3.解析数据
        //3.1先解析横坐标
        if(ev.type == EV_ABS && ev.code == ABS_X)
        {
            //value 的值就是横坐标的值
            p.x = ev.value ;
        }
        else if(ev.type == EV_ABS && ev.code == ABS_Y)
        {
            p.y = ev.value ;
        }
        //完整获取到一组坐标，就直接退出
        if(p.x != -1 && p.y != -1)
        {
            break ;
        }
    }

    //4.关闭文件
    close(fd);

    return p ;
}


/*
    获取手指滑动方向,通过函数返回值返回
*/
int Get_Dir()
{
    int dir = ERR ; //保存滑动方向
    Point p1 ,p2; //保存获取到的坐标
    p1.x = -1 ; //保存起点坐标
    p1.y = -1 ;
    p2.x = -1 ; //保存终点坐标
    p2.y = -1 ;

    //1.打开触摸屏文件
    int fd = open("/dev/input/event6",O_RDWR);
    if(fd == -1)
    {
        perror("open event :");
        return ERR ;
    }

    //2.从文件中读取数据
    struct input_event ev ; //保存从文件中读取到的数据
    while(1)
    {
        int ret = read(fd,&ev,sizeof(ev));
        //如果读取到的数据缺失，就舍弃这一组数据，重新读
        if(ret != sizeof(ev))
        {
            continue ;
        }

        //3.解析数据
        //3.1先解析横坐标
        if(ev.type == EV_ABS && ev.code == ABS_X)
        {
            //将第一组获取到的坐标赋值给p1
            if(p1.x == -1)
            {
                p1.x = ev.value ;
            }
            else
            {
                //其余的坐标全部更新p2
                p2.x = ev.value ;
            }
        }
        else if(ev.type == EV_ABS && ev.code == ABS_Y)
        {
            if(p1.y == -1)
                p1.y = ev.value ;
            else
                p2.y = ev.value ;
        }
        //4.p2需要保存手指离开屏幕时的最后一组坐标
        if(ev.type == EV_KEY && ev.code == BTN_TOUCH && ev.value == 0)
        {
            //这个时候的p2才是最后一组坐标
            printf("begin: (%d,%d)\n",p1.x , p1.y);
            printf("end: (%d,%d)\n",p2.x , p2.y);
            break ;
        }
    }
      //增加单击的判断
    if(p2.x == -1 && p2.y == -1)
    {
        //判定为单击
        dir = AT ;
        close(fd);
        return dir ;
    }

    //5.通过这两个坐标来判断方向
    int X = abs(p1.x - p2.x) ;
    int Y = abs(p1.y - p2.y) ; //保存横坐标和纵坐标的变化值

    //发生横向滑动
    if(X > Y)
    {
        //左滑
        if(p1.x > p2.x)
        {
            dir = LEFT ;
        }
        //右滑
        else if(p1.x < p2.x)
        {
            dir = RIGHT ;
        }
    }
    //发生纵向滑动
    else if(X < Y)
    {
        //上滑
        if(p1.y > p2.y)
        {
            dir = UP ;
        }
        //下滑
        else if(p1.y < p2.y)
        {
            dir = DOWN ;
        }
    }

    //6.关闭文件
    close(fd);

    return dir ;
}


