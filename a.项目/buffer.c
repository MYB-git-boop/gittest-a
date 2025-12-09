#include "buffer.h"       // 包含双缓冲功能相关的头文件声明
#include <stdlib.h>       // 包含内存分配函数（malloc）的头文件
#include <string.h>       // 包含内存操作函数（memset、memcpy）的头文件
#include "lcd.h"          // 包含LCD屏幕操作相关的头文件（如plcd指针声明）

// 静态全局变量：指向后缓冲区的指针，仅在当前文件可见
// 后缓冲区用于后台绘制，避免直接操作屏幕导致的闪烁
static int *back_buffer = NULL;

// 静态全局变量：标识双缓冲机制是否启用，仅在当前文件可见
static bool double_buffer_enabled = false;

// 外部声明的LCD屏幕缓冲区指针，指向实际用于屏幕显示的内存区域
// 该指针在lcd.h或其他文件中定义，用于直接操作屏幕显示内容
extern int *plcd;


/**
 * @brief 初始化双缓冲机制，创建后缓冲区并初始化
 * 
 * 该函数会为后缓冲区分配与屏幕缓冲区相同大小的内存（1024×600分辨率，每个像素为int类型），
 * 并将后缓冲区初始化为全黑。只有当屏幕缓冲区指针plcd有效时才会执行初始化。
 */
void Init_Double_Buffer() {
    // 如果屏幕缓冲区指针无效，则无法初始化双缓冲，直接返回
    if (plcd == NULL) return;
    
    // 为后缓冲区分配内存：1024×600个int类型元素（对应屏幕分辨率）
    back_buffer = malloc(1024 * 600 * sizeof(int));
    // 如果内存分配成功
    if (back_buffer) {
        // 将后缓冲区初始化为全黑（颜色值0x000000）
        // memset按字节填充，此处因int为4字节且初始值为0，效果等同于每个像素设为0
        memset(back_buffer, 0, 1024 * 600 * sizeof(int));
        // 标记双缓冲机制已启用
        double_buffer_enabled = true;
    }
}

/**
 * @brief 将后缓冲区的内容复制到屏幕缓冲区，实现画面更新
 * 
 * 仅在双缓冲启用且后缓冲区存在时有效，通过memcpy一次性复制所有像素数据，
 * 避免逐像素绘制导致的屏幕闪烁问题。
 */
void Swap_Buffers() {
    // 检查双缓冲是否启用且后缓冲区有效
    if (double_buffer_enabled && back_buffer) {
        // 将后缓冲区的全部内容（1024×600个int）复制到屏幕缓冲区plcd
        memcpy(plcd, back_buffer, 1024 * 600 * sizeof(int));
    }
}

/**
 * @brief 清空缓冲区（后缓冲区或屏幕缓冲区）为指定颜色
 * 
 * 根据双缓冲是否启用，清空对应的缓冲区（启用时清空后缓冲区，否则直接清空屏幕缓冲区）。
 * @param color 要填充的颜色值（int类型，具体格式取决于LCD颜色定义）
 */
void Clear_Back_Buffer(int color) {
    // 获取当前应操作的缓冲区指针（后缓冲区或屏幕缓冲区）
    int *buf = Get_Back_Buffer();
    // 如果缓冲区指针有效
    if (buf) {
        // 遍历缓冲区的每个像素，设置为指定颜色
        for (int i = 0; i < 1024 * 600; i++) {
            buf[i] = color;
        }
    }
}

/**
 * @brief 获取当前应使用的缓冲区指针
 * 
 * 提供统一的缓冲区访问接口，简化绘制逻辑：
 * - 双缓冲启用时，返回后缓冲区指针（后台绘制）
 * - 双缓冲未启用时，直接返回屏幕缓冲区指针（直接绘制）
 * @return int* 缓冲区指针（后缓冲区或屏幕缓冲区）
 */
int* Get_Back_Buffer() {
    if (double_buffer_enabled) {
        return back_buffer;  // 双缓冲启用，返回后缓冲区
    }
    return plcd;            // 双缓冲未启用，返回屏幕缓冲区
}

/**
 * @brief 查询双缓冲机制是否启用
 * @return bool 双缓冲启用状态（true为启用，false为未启用）
 */
bool Is_Double_Buffer_Enabled() {
    return double_buffer_enabled;
}