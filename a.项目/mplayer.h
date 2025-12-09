#ifndef MPLAYER_H
#define MPLAYER_H

// 按钮操作类型枚举
typedef enum {
    OP_NONE,        // 无操作
    OP_SEEK_BACK,   // 后退
    OP_PAUSE,       // 暂停
    OP_SEEK_FORWARD,// 快进
    OP_UP_SWITCH,      // 切换上视频
    OP_DOWN_SWITCH,//切换下个视频   
    OP_EXIT         // 退出
} ButtonOperation;

#define FIFO_NAME "/mv.fifo"
#define MAX_VIDEO_NUM 4 // 假设最大视频数量

ButtonOperation check_button_operation(Point p,int dir);

// 处理按钮操作
int handle_button_operation(ButtonOperation op, int fd_mplayer, pid_t pid, int*video_num);
// 返回值含义：0-正常结束，1-需要切换视频，-1-退出程序，-2-错误
int play_idiom_video(int*video_num);

void mplayer_playing();

#endif // VIDEO_PLAYER_H
    