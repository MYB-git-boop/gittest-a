#ifndef __BMP_H__
#define __BMP_H__
#include <stdbool.h>
extern int fd_bmp; //保存图片的像素点信息
extern int laizi;
/*
    打开一张图片，并判断他是否为BMP格式
*/
bool Bmp_Init(const char* pathname);

/*
    读取BMP图片的像素点信息
*/
char* Read_Bmp(int* w , int* h , short* d);

/*
    将读取出来的像素点信息写入到LCD文件中
    以(x,y)为起点，显示指定的像素点信息
*/
void Write_Bmp(char* p ,int w ,int h ,short d,int x , int y);

/*
    以(x,y)为起点，显示路径名为 pathname的BMP图片
*/
void Show_Bmp(const char* pathname , int x , int y);

/*
    显示图片的部分区域
    src_x, src_y: 源图片中的起始坐标
    width, height: 要显示的区域大小
    dest_x, dest_y: 在屏幕上的目标位置
*/
void Show_Partial_Bmp(const char *bmp_path, int src_x, int src_y, int width, int height, int dest_x, int dest_y);

#endif