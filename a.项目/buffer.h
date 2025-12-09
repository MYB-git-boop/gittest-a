#ifndef __BUFFER_H__
#define __BUFFER_H__

#include <stdbool.h>
#include "lcd.h"

// 双缓冲初始化
void Init_Double_Buffer();

// 交换缓冲区
void Swap_Buffers();

// 获取后缓冲区
int* Get_Back_Buffer();

// 检查双缓冲是否启用
bool Is_Double_Buffer_Enabled();

void Clear_Back_Buffer(int color);
#endif