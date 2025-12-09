// timer.h
#ifndef TIMER_H
#define TIMER_H

#include <pthread.h>
#include <stdbool.h>

// 计时器结构体
typedef struct {
    int remaining_seconds;    // 剩余秒数
    bool is_running;          // 计时器是否运行
    bool is_timeout;          // 是否超时
    pthread_t thread_id;      // 线程ID
    pthread_mutex_t mutex;    // 互斥锁
    void (*on_tick)(int);     // 每秒回调函数(参数:剩余秒数)
    void (*on_timeout)();     // 超时回调函数
} Timer;

// 初始化计时器
void timer_init(Timer *timer, int initial_seconds, 
               void (*on_tick)(int), void (*on_timeout)());

// 启动计时器
void timer_start(Timer *timer);

// 停止计时器
void timer_stop(Timer *timer);

// 重置计时器(不改变运行状态)
void timer_reset(Timer *timer, int new_seconds);

// 销毁计时器(释放资源)
void timer_destroy(Timer *timer);

// 检查是否超时
bool timer_is_timeout(Timer *timer);

// 获取剩余秒数
int timer_get_remaining(Timer *timer);

#endif // TIMER_H
    