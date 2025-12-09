// timer.c
#include "timer.h"
#include <time.h>
#include <unistd.h>

// 计时器线程函数
static void* timer_thread(void *arg) {
    Timer *timer = (Timer*)arg;
    time_t last_update = time(NULL);
    
    while (1) {
        // 加锁访问共享数据
        pthread_mutex_lock(&timer->mutex);
        
        // 检查是否需要停止
        if (!timer->is_running) {
            pthread_mutex_unlock(&timer->mutex);
            break;
        }
        
        // 计算时间差
        time_t current_time = time(NULL);
        double diff = difftime(current_time, last_update);
        
        // 每过1秒更新一次
        if (diff >= 1) {
            timer->remaining_seconds--;
            last_update = current_time;
            
            // 触发每秒回调
            if (timer->on_tick != NULL) {
                timer->on_tick(timer->remaining_seconds);
            }
            
            // 检查是否超时
            if (timer->remaining_seconds <= 0) {
                timer->is_timeout = true;
                timer->is_running = false;
                
                // 触发超时回调
                if (timer->on_timeout != NULL) {
                    timer->on_timeout();
                }
                
                pthread_mutex_unlock(&timer->mutex);
                break;
            }
        }
        
        // 解锁
        pthread_mutex_unlock(&timer->mutex);
        
        // 短暂休眠，降低CPU占用
        usleep(100000); // 100ms
    }
    
    return NULL;
}

// 初始化计时器
void timer_init(Timer *timer, int initial_seconds, 
               void (*on_tick)(int), void (*on_timeout)()) {
    timer->remaining_seconds = initial_seconds;
    timer->is_running = false;
    timer->is_timeout = false;
    timer->on_tick = on_tick;
    timer->on_timeout = on_timeout;
    
    // 初始化互斥锁
    pthread_mutex_init(&timer->mutex, NULL);
}

// 启动计时器
void timer_start(Timer *timer) {
    if (timer->is_running) return;
    
    pthread_mutex_lock(&timer->mutex);
    timer->is_running = true;
    timer->is_timeout = false;
    pthread_mutex_unlock(&timer->mutex);
    
    // 创建线程
    pthread_create(&timer->thread_id, NULL, timer_thread, timer);
}

// 停止计时器
void timer_stop(Timer *timer) {
    if (!timer->is_running) return;
    
    pthread_mutex_lock(&timer->mutex);
    timer->is_running = false;
    pthread_mutex_unlock(&timer->mutex);
    
    // 等待线程结束
    pthread_join(timer->thread_id, NULL);
}

// 重置计时器
void timer_reset(Timer *timer, int new_seconds) {
    pthread_mutex_lock(&timer->mutex);
    timer->remaining_seconds = new_seconds;
    timer->is_timeout = false;
    pthread_mutex_unlock(&timer->mutex);
}

// 销毁计时器
void timer_destroy(Timer *timer) {
    // 确保计时器已停止
    timer_stop(timer);
    
    // 销毁互斥锁
    pthread_mutex_destroy(&timer->mutex);
}

// 检查是否超时
bool timer_is_timeout(Timer *timer) {
    bool result;
    pthread_mutex_lock(&timer->mutex);
    result = timer->is_timeout;
    pthread_mutex_unlock(&timer->mutex);
    return result;
}

// 获取剩余秒数
int timer_get_remaining(Timer *timer) {
    int remaining;
    pthread_mutex_lock(&timer->mutex);
    remaining = timer->remaining_seconds;
    pthread_mutex_unlock(&timer->mutex);
    return remaining;
}
    

