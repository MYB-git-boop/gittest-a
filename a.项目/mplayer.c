#include <unistd.h>
#include <stdio.h>
#include <sys/types.h>
#include <string.h>
#include <sys/wait.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <errno.h>
#include <stdbool.h>
#include <signal.h>
#include <stdlib.h>
#include"touch.h"
#include"mplayer.h"
#include "lcd.h"
#include "bmp.h"
#include"buffer.h"
#include<stdbool.h>

#define VIDEO_BOFANG "./pic/video_playing.bmp"
#define VIDEO_BACK_GROUND "./pic/mplayer_background.bmp"
#define VIDEO_PAUSE "./pic/video_paues.bmp"
#define VIDEO_EXIT "./pic/return.bmp"
static const char* shipping_area[] = {"./mplayer/ji.mp4","./mplayer/307.mp4", "./mplayer/305.mp4",
         "./mplayer/306.mp4"};

static bool flag = 0;    // 用于标记视频播放状态，0表示播放，1表示暂停




// 检测触摸坐标对应的操作
ButtonOperation check_button_operation(Point p,int dir) {
    if (p.x == -1 || p.y == -1||dir == LEFT||dir == RIGHT) {
        return OP_NONE;
    }
    
    // 后退按钮
    if(p.x>=362 && p.x<=462 && p.y>500 && p.y<=600&&dir == AT) {
        return OP_SEEK_BACK;
    }
    // 暂停按钮
    else if(p.x>=462 && p.x<=562 && p.y>500 && p.y<=600&&dir == AT) {
        return OP_PAUSE;
    }
    // 快进按钮
    else if(p.x>=562 && p.x<=662 && p.y>500 && p.y<=600&&dir ==AT) {
        return OP_SEEK_FORWARD;
    }
    // 切换视频按钮
    else if(dir == UP) {
        return OP_UP_SWITCH;
    }
    else if(dir == DOWN) {
        return OP_DOWN_SWITCH;
    }
    // 退出按钮
    else if(p.x>=970 && p.x<=1024 && p.y>500 && p.y<=600&&dir == AT) {
        return OP_EXIT;
    }
    
    return OP_NONE;
}

// 处理按钮操作
int handle_button_operation(ButtonOperation op, int fd_mplayer, pid_t pid, int* video_num) {
    switch (op) {
        case OP_SEEK_BACK: {
            const char* cmd = "seek -10\n";
            if (write(fd_mplayer, cmd, strlen(cmd)) == -1) {
                perror("write seek back error");
            }
            return 0;
        }
        
        case OP_PAUSE: {
            const char* cmd = "pause\n";
            if (write(fd_mplayer, cmd, strlen(cmd)) == -1) {
                perror("write pause error");
            }
            flag =  !flag;  // 切换播放状态
             // 显示当前视频状态
            if (flag == 0) {
            //Show_Bmp(VIDEO_BACK_GROUND, 0, 0);      // 先画背景
            Show_Bmp(VIDEO_BOFANG, 362, 500);   
                    // 最后刷新  
               Swap_Buffers();
             } else {
               // Show_Bmp(VIDEO_BACK_GROUND, 0, 0);      // 先画背景
               Show_Bmp(VIDEO_PAUSE, 362, 500);
               Swap_Buffers();
             }
            
            return 0;
        }

        case OP_SEEK_FORWARD: {
            const char* cmd = "seek +10\n";
            if (write(fd_mplayer, cmd, strlen(cmd)) == -1) {
                perror("write seek forward error");
            }
            return 0;
        }
        
        case OP_DOWN_SWITCH: {
            // 发送信号终止子进程
            if (kill(pid, SIGTERM) == -1) {
                perror("kill error for switch");
            }
            // 等待子进程终止
            int status;
            waitpid(pid, &status, 0);
            
            // 修复计算：确保在1-4范围内循环
            *video_num = (*video_num % MAX_VIDEO_NUM) + 1;
            return 1;  // 需要切换视频
        }
        
        case OP_UP_SWITCH: {
            // 发送信号终止子进程
            if (kill(pid, SIGTERM) == -1) {
                perror("kill error for switch");
            }
            // 等待子进程终止
            int status;
            waitpid(pid, &status, 0);
            
            // 修复计算：确保在1-4范围内循环
            if (*video_num == 1) {
                *video_num = MAX_VIDEO_NUM;
            } else {
                *video_num = *video_num - 1;
            }
            return 1;  // 需要切换视频
        }
        
        case OP_EXIT: {
            // 发送信号终止子进程
            if (kill(pid, SIGTERM) == -1) {
                perror("kill error for exit");
            }
            // 等待子进程终止
            int status;
            waitpid(pid, &status, 0);
            
            return -1;  // 需要退出程序
        }
        
        default:
            return 0;
    }
}

// 返回值含义：0-正常结束，1-需要切换视频，-1-退出程序，-2-错误
int play_idiom_video(int *video_num) {

    int fd_mplayer = -1;
    pid_t pid = fork();  // 创建子进程运行mplayer
    if (pid == -1) {
        perror("fork error");
        return -2;
    }
    
    if (pid > 0) {  // 父进程：发送控制命令和信号
        // 创建有名管道（已存在则忽略错误）
        if (mkfifo(FIFO_NAME, 0664) == -1 && errno != EEXIST) {
            perror("mkfifo error");
            return -2;
        }
        
        // 打开管道写端
        fd_mplayer = open(FIFO_NAME, O_WRONLY);  
        if (fd_mplayer == -1) { 
            perror("open fifo error");
            unlink(FIFO_NAME);
            return -2; 
        }

        int ret_status = 0;  // 默认正常结束
        // 循环检测触摸，直到子进程结束
        while (1) {
            // 检查子进程是否已退出
            int status;
            if (waitpid(pid, &status, WNOHANG) != 0) {
                break;  // 子进程已结束，退出循环
            }

            // 获取触摸坐标
            Point p = Get_xy();
            int dir = Get_Dir();
            // 添加有效触摸点检查
            if (p.x == -1 || p.y == -1 || dir == ERR) {
                usleep(100000);
                continue;
            }
            // 检测按钮操作
            ButtonOperation op = check_button_operation(p,dir);
            
            // 处理按钮操作
            int handle_result = handle_button_operation(op, fd_mplayer, pid, video_num);
            if (handle_result != 0) {
                ret_status = handle_result;
                break;
            }

            usleep(100000);  // 100ms延迟，降低CPU占用
        }

        // 关闭管道和删除文件
        close(fd_mplayer);
        unlink(FIFO_NAME);
        return ret_status;
    }
    else {  // 子进程：运行mplayer播放视频
        char video_path[256];
        // 构造视频文件路径，假设视频文件名为video_1.mp4, video_2.mp4...
        snprintf(video_path, sizeof(video_path), "%s", shipping_area[*video_num - 1]);
        
        // 通过管道接收命令来控制mplayer
        execlp("mplayer", "mplayer", 
               "-slave", "-quiet", 
               "-input", "file="FIFO_NAME, "-loop", "0", // 循环播放
               "-vo", "fbdev2",       // 视频输出（帧缓冲，适合开发板）
               "-ao", "alsa",         // 音频输出（ALSA，适配RK3568）
               "-geometry", "110:0", 
               "-zoom", "-x", "800", 
               "-y", "500",
               video_path, NULL);
        
        // 如果execlp失败才会执行到这里
        perror("execlp mplayer error");
        _exit(EXIT_FAILURE);
    }
}



void mplayer_playing() {

     int video_num = 1;  // 初始视频编号（1-4）
    Show_Bmp(VIDEO_BACK_GROUND,0,0);
    Show_Bmp(VIDEO_BOFANG, 362, 500);    
    Show_Bmp(VIDEO_EXIT, 970, 500);
    Swap_Buffers();
        while (1) {
        int result = play_idiom_video(&video_num);
        
        if (result == -1) {
            // 用户退出播放
            
           break;
        } else if (result == 1) {
            // 用户切换视频，继续播放
            continue;
        } else if (result == 0) {
            // 视频播放结束，自动播放下一个
            video_num = (video_num % MAX_VIDEO_NUM) + 1;
        }
        
        // 添加短暂延迟防止CPU过载
        usleep(100000);
    }

}