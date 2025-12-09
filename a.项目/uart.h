#ifndef __UART_H__
#define __UART_H__
#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>

int Uart_Init(const char* filename , int baudrate);

/*
    US-100获取测距
        @filename : 需要打开的串口文本
*/
void US_100(const char* filename);

/*
    GY-39获取光照强度数据：
         @filename : 需要打开的串口文件
*/
void GY39_Get_GZ(const char* filename);


#endif