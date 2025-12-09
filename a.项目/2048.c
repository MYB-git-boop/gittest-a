#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <stdbool.h>
#include "2048.h"
#include "lcd.h"
#include "touch.h" 
#include "bmp.h"
#include "buffer.h"
#include <pthread.h>
#include <string.h>
#include <unistd.h>
// 退出按钮坐标和尺寸
#define BUTTON_RETURN_X 974     // 退出按钮X坐标
#define BUTTON_RETURN_Y 0       // 退出按钮Y坐标
#define BUTTON_RETURN_WIDTH 50    // 按钮宽度
#define BUTTON_RETURN_HEIGHT 100   // 按钮高度
#define RETURN_BMP "./pic/return.bmp" // 退出按钮图片路径

//定义游戏2048的图片位置
#define EMPTY "./pic/empty.bmp"
#define K2 "./pic/2.bmp"
#define K4 "./pic/4.bmp"
#define K8 "./pic/8.bmp"
#define K16 "./pic/16.bmp"
#define K32 "./pic/32.bmp"
#define K64 "./pic/64.bmp"
#define K128 "./pic/128.bmp"
#define K256 "./pic/256.bmp"
#define K512 "./pic/512.bmp"
#define K1024 "./pic/1024.bmp"
#define K2048 "./pic/2048.bmp"
#define background "./pic/2048_background.bmp"
#define WIN "./pic/2048win.bmp"
#define FAILURE "./pic/2048failure.bmp"


//定义2048游戏相关常量
#define BOARD_SIZE_WEIGHT 4
#define BOARD_SIZE_HEIGHT 4
#define BUTTON_AGIN_X 306
#define BUTTON_AGIN_Y 350
#define RETURN_X 306
#define RETURN_Y 432
#define BUTTON_WEIGHT 410
#define BUTTON_HEIGHT 50


#define WIN_VALUE 2048  // 2048游戏胜利条件

static int board[BOARD_SIZE_HEIGHT][BOARD_SIZE_WEIGHT];// 游戏板
pthread_mutex_t game_mutex = PTHREAD_MUTEX_INITIALIZER;
static bool game_running = true;
static int aginflag = 1;
// 修复坐标计算问题
static int boardposition_x[BOARD_SIZE_WEIGHT] = {0, 150, 300, 450};  // 列坐标
static int boardposition_y[BOARD_SIZE_HEIGHT] = {0, 150, 300, 450}; // 行坐标
//static char  display[12][50] ={EMPTY,K2,K4,K8,K16,K32,K64,K128,K256,K512,K1024,K2048};//转换成路径

static int score = 0; // 游戏得分
static int two_or_four[4] = {2,2,2,4};       //2和4的概率
//static bool gameover = false;
 // 游戏流程:
// 1. 初始化游戏板和分数
 void  init_2048game()
{

    memset(board, 0, sizeof(board));//清空游戏板块
    Show_Bmp(background,0,0);
    // 在随机位置生成两个初始数字(2或4)
    srand(time(NULL));
    for(int i=0;i<2;i++)
    {
        
        int x,y;
        x= rand()%BOARD_SIZE_HEIGHT;
        y= rand()%BOARD_SIZE_WEIGHT;
        if(board[x][y]==0)
        {
            board[x][y]=(rand()%2+1)*2; // 生成2或4
        }
        else
        {
            i--; // 如果位置已被占用，重新生成
        }
   }

   for(int i=0;i<BOARD_SIZE_HEIGHT;i++)
   {
    for(int j=0;j<BOARD_SIZE_WEIGHT;j++)
    {
        if(board[i][j] != 0)
        {

            char bmp_name[100] = {0};
            
            sprintf(bmp_name, "%s%d%s", "./pic/",board[i][j], ".bmp");
  
            Show_Bmp(bmp_name,boardposition_x[j],boardposition_y[i]);//显示初始的位置2和4
            Swap_Buffers();
            
        }
        else
        {
            Show_Bmp(EMPTY,boardposition_x[j],boardposition_y[i]);//显示其他位置
            Swap_Buffers();
        }
     
    }
   }

    // 绘制退出按钮
    Show_Bmp(RETURN_BMP, BUTTON_RETURN_X, BUTTON_RETURN_Y);
   Swap_Buffers();
   score=0; // 初始化分数
   
}





void* my_thread_touch() {
    pthread_detach(pthread_self());
    Point touch;
    
    while(game_running) {
        touch = Get_xy();
        int flag = Get_Dir();
        
        pthread_mutex_lock(&game_mutex);
        
        bool moved = false;
        if(flag == UP) {
            moved = moveup();
        } else if(flag == DOWN) {
            moved = movedown();
        } else if(flag == LEFT) {
            moved = moveleft();
        } else if(flag == RIGHT) {
            moved = moveright();
        }
        else if( game_running == false&&flag == AT&&touch.x>=BUTTON_AGIN_X&&touch.
        x<=BUTTON_AGIN_X+BUTTON_WEIGHT&&touch.y>=BUTTON_AGIN_Y&&touch.y<=BUTTON_AGIN_Y+BUTTON_HEIGHT)
        {
            aginflag = 1;//重来标准
           // game_running = true;
        }
        else if( game_running == false&&flag == AT&&touch.x>=RETURN_X&&touch.x
        <=RETURN_X+BUTTON_WEIGHT&&touch.y>=RETURN_Y&&touch.y<=RETURN_Y+BUTTON_HEIGHT)
        {
                aginflag = 0;//重来标准
               // game_running = true;
                
        }
        else if( game_running == true&&flag == AT&&touch.x >= BUTTON_RETURN_X && 
        touch.x <= BUTTON_RETURN_X + BUTTON_RETURN_WIDTH &&
        touch.y >= BUTTON_RETURN_Y && 
        touch.y <= BUTTON_RETURN_Y + BUTTON_RETURN_HEIGHT)
        {
                aginflag = 0;
        }
        if(moved) {
            generateNewNumber();
        }
        
        pthread_mutex_unlock(&game_mutex);
        usleep(10000); // 添加延迟避免过度占用CPU
    }
    return NULL;
}
// 4. 等待用户输入方向键
//t通过线程控制滑动来判断
void thread_touch_play()
{
    pthread_t  thread_touch;//有来控制返回
    int ret =  pthread_create(&thread_touch, NULL,&my_thread_touch, NULL);
    if(ret == -1)
    {
        perror("pthread create error");
        return  ;
    }

}

// 移动函数 
//上移
bool moveup() {
    bool moved = false;
    const int rows = BOARD_SIZE_HEIGHT;
    const int cols = BOARD_SIZE_WEIGHT;

    for (int j = 0; j < cols; j++) {
        // 1. 紧凑当前列（移除0）
        int temp_col[rows];
        memset(temp_col, 0, sizeof(temp_col));
        int idx = 0;
        
        // 从上到下处理列（向上移动）
        for (int i = 0; i < rows; i++) {
            if (board[i][j] != 0) {
                temp_col[idx++] = board[i][j];
            }
        }

        // 2. 合并相邻相同元素（从顶部开始）
        for (int i = 0; i < idx - 1; i++) {
            if (temp_col[i] == temp_col[i + 1]) {
                temp_col[i] *= 2;
                score += temp_col[i];
                
                // 移除合并的元素并前移
                for (int k = i + 1; k < idx - 1; k++) {
                    temp_col[k] = temp_col[k + 1];
                }
                temp_col[idx - 1] = 0;
                idx--;
    
                // 合并后跳过下一个元素（避免重复合并）
                i++;
            }
        }

        // 3. 更新棋盘（从顶部开始）
        for (int i = 0; i < rows; i++) {
            int new_value = (i < idx) ? temp_col[i] : 0;
            if (board[i][j] != new_value) {
                board[i][j] = new_value;
                moved = true;
           
            }
        }
    }

    // 4. 只重绘发生变化的区域
    if (moved) {
        for (int i = 0; i < rows; i++) {
            for (int j = 0; j < cols; j++) {
                char bmp_name[100];
                if (board[i][j] == 0) {
                    sprintf(bmp_name, "%s", EMPTY);
                } else {
                    sprintf(bmp_name, "./pic/%d.bmp", board[i][j]);
                }
                // 修正坐标：使用列索引j作为x坐标，行索引i作为y坐标
                Show_Bmp(bmp_name, boardposition_x[j], boardposition_y[i]);
            }
        }
        Swap_Buffers();
    }

    return moved;
}
// 修复后的 movedown 函数
bool movedown() {
    bool moved = false;
    const int rows = BOARD_SIZE_HEIGHT;
    const int cols = BOARD_SIZE_WEIGHT;

    for (int j = 0; j < cols; j++) {
        // 1. 从下向上紧凑非零元素
        int temp[rows];
        int idx = rows - 1; // 从底部开始
        memset(temp, 0, sizeof(temp));
        
        // 先将所有非零元素移到临时数组的底部
        for (int i = rows - 1; i >= 0; i--) {
            if (board[i][j] != 0) {
                temp[idx--] = board[i][j];
            }
        }
        idx = rows - 1; // 重置索引

        // 2. 从底部向上合并相同元素
        for (int i = rows - 1; i > 0; i--) {
            if (temp[i] != 0 && temp[i] == temp[i - 1]) {
                temp[i] *= 2;
                score += temp[i];
                moved = true;
                
                // 移除合并的元素
                for (int k = i - 1; k > 0; k--) {
                    temp[k] = temp[k - 1];
                }
                temp[0] = 0;
                i--; // 跳过已处理的元素
            }
        }

        // 3. 再次紧凑合并后的元素
        int new_col[rows];
        memset(new_col, 0, sizeof(new_col));
        int new_idx = rows - 1;
        for (int i = rows - 1; i >= 0; i--) {
            if (temp[i] != 0) {
                new_col[new_idx--] = temp[i];
            }
        }

        // 4. 更新游戏板
        for (int i = 0; i < rows; i++) {
            if (board[i][j] != new_col[i]) {
                board[i][j] = new_col[i];
                moved = true;
            }
        }
    }

    // 5. 重绘整个棋盘
    if (moved) {
        for (int i = 0; i < BOARD_SIZE_HEIGHT; i++) {
            for (int j = 0; j < BOARD_SIZE_WEIGHT; j++) {
                char bmp_name[100];
                if (board[i][j] == 0) {
                    sprintf(bmp_name, "%s", EMPTY);
                } else {
                    sprintf(bmp_name, "./pic/%d.bmp", board[i][j]);
                }
                Show_Bmp(bmp_name, boardposition_x[j], boardposition_y[i]);
            }
        }
        Swap_Buffers();
    }
    return moved;
}

// 修复moveright函数
bool moveright() {
    bool moved = false;
    const int rows = BOARD_SIZE_HEIGHT;
    const int cols = BOARD_SIZE_WEIGHT;

    for(int i = 0; i < rows; i++) {
        // 1. 从右向左紧凑非零元素
        int temp[cols];
        int idx = cols - 1;
        for(int j = cols - 1; j >= 0; j--) {
            if(board[i][j] != 0) {
                temp[idx--] = board[i][j];
            }
        }
        // 填充左侧空位
        while(idx >= 0) {
            temp[idx--] = 0;
        }

        // 2. 从右向左合并相同元素
        for(int j = cols - 1; j > 0; j--) {
            if(temp[j] != 0 && temp[j] == temp[j-1]) {
                temp[j] *= 2;
                score += temp[j];
                temp[j-1] = 0;
                moved = true;
                // 合并后向左移动
                for(int k = j-1; k > 0; k--) {
                    temp[k] = temp[k-1];
                }
                temp[0] = 0;
                j--; // 跳过已合并的块
            }
        }

        // 3. 紧凑合并后的元素
        idx = cols - 1;
        for(int j = cols - 1; j >= 0; j--) {
            if(temp[j] != 0) {
                board[i][idx] = temp[j];
                idx--;
            }
        }
        // 填充左侧空位
        while(idx >= 0) {
            board[i][idx] = 0;
            idx--;
             moved = true;
        }
    }

    // 4. 重绘整个棋盘
    if(moved) {
        for(int i = 0; i < BOARD_SIZE_HEIGHT; i++) {
        for(int j = 0; j < BOARD_SIZE_WEIGHT; j++) {
            char bmp_name[100];
            if(board[i][j] == 0) {
                sprintf(bmp_name, "%s", EMPTY);
            } else {
                sprintf(bmp_name, "./pic/%d.bmp", board[i][j]);
            }
            // 注意：i是行索引，j是列索引
            Show_Bmp(bmp_name, boardposition_x[j], boardposition_y[i]);
        }
    }
    Swap_Buffers();
    }
    return moved;
}



//左滑
bool moveleft() {
    bool moved = false;
    const int rows = BOARD_SIZE_HEIGHT;
    const int cols = BOARD_SIZE_WEIGHT;

    for(int row = 0; row < rows; row++) {
        int temp[cols];  // 临时存储处理后的行
        memset(temp, 0, sizeof(temp));  // 初始化为0
        int idx = 0;     // 从左开始填充
        int prev = -1;   // 上一个非零值
        
        // 从左向右遍历
        for(int col = 0; col < cols; col++) {
            if(board[row][col] != 0) {
                if(board[row][col] == prev) {
                    // 合并相同元素
                    temp[idx-1] *= 2;  // 合并到前一个位置
                    score += temp[idx-1];  // 更新分数
                    prev = -1;  // 重置prev防止重复合并
                    moved = true;
                } else {
                    // 不能合并，添加到新位置
                    temp[idx] = board[row][col];
                    prev = board[row][col];  // 更新prev
                    idx++;  // 移动到下一个位置
                }
            }
        }
        
        // 更新游戏板
        for(int col = 0; col < cols; col++) {
            if(board[row][col] != temp[col]) {
                board[row][col] = temp[col];
                moved = true;
            }
        }
    }
    
    // 重绘游戏板
    if(moved) {
        for(int row = 0; row < rows; row++) {
            for(int col = 0; col < cols; col++) {
                char bmp_name[100];
                if(board[row][col] == 0) {
                    sprintf(bmp_name, "%s", EMPTY);
                } else {
                    sprintf(bmp_name, "./pic/%d.bmp", board[row][col]);
                }
                Show_Bmp(bmp_name, boardposition_x[col], boardposition_y[row]);
            }
        }
        Swap_Buffers();
    }
    
    return moved;
}




// 生成新数字 - 修复版
bool generateNewNumber() {
    // 查找空位
    int empty_positions[BOARD_SIZE_WEIGHT * BOARD_SIZE_HEIGHT][2];
    int empty_count = 0;
    
    for(int i = 0; i < BOARD_SIZE_HEIGHT; i++) {
        for(int j = 0; j < BOARD_SIZE_WEIGHT; j++) {
            
            if(board[i][j] == 0) {
                empty_positions[empty_count][0] = i;
                empty_positions[empty_count][1] = j;
                empty_count++;
            }

        }
    }
    
    if(empty_count == 0) return false;  // 无空位
    
    // 生成新数字
    int rand_index = rand() % empty_count;
    int x = empty_positions[rand_index][0];
    int y = empty_positions[rand_index][1];
    board[x][y] = two_or_four[rand() % 4];
    
    // 只重绘新生成的位置（修正坐标）
    char bmp_name[100];
    sprintf(bmp_name, "./pic/%d.bmp", board[x][y]);
    Show_Bmp(bmp_name, boardposition_x[y], boardposition_y[x]);
    Swap_Buffers();
    
    return true;
}


// 检查游戏是否结束
bool isGameOver() {
    // 1. 检查空位
    for (int i = 0; i < BOARD_SIZE_HEIGHT; i++) {
        for (int j = 0; j < BOARD_SIZE_WEIGHT; j++) {
            if (board[i][j] == 0) return false;
        }
    }

    // 2. 检查四个方向的相邻块
    for (int i = 0; i < BOARD_SIZE_HEIGHT; i++) {
        for (int j = 0; j < BOARD_SIZE_WEIGHT; j++) {
            int current = board[i][j];
            // 检查右侧
            if (j < BOARD_SIZE_WEIGHT - 1 && current == board[i][j + 1]) 
                return false;
            // 检查下方
            if (i < BOARD_SIZE_HEIGHT - 1 && current == board[i + 1][j]) 
                return false;
            // 检查左侧
            if (j > 0 && current == board[i][j - 1]) 
                return false;
            // 检查上方
            if (i > 0 && current == board[i - 1][j]) 
                return false;
        }
    }
    return true;
}




// 检查是否获胜（出现2048方块）
bool isWin() {
    for (int i = 0; i < BOARD_SIZE_HEIGHT; i++) {
        for (int j = 0; j < BOARD_SIZE_WEIGHT; j++) {
            if (board[i][j] == WIN_VALUE) {  // WIN_VALUE 定义为 2048
                return true;
            }
        }
    }
    return false;
}


void gameplaying2048() {
    pthread_t thread_touch;
    while(1) {
        init_2048game();
        game_running = true;
        aginflag = 1; // 重置重玩标志

        // 创建触摸线程
        pthread_create(&thread_touch, NULL, my_thread_touch, NULL);

        while(game_running) {
            usleep(100000);
            pthread_mutex_lock(&game_mutex);

            if(isWin()) {
                Show_Bmp(WIN, 0, 0);
                Swap_Buffers();
                game_running = false;
                // 等待用户点击
                Point touch;
                do {
                    touch = Get_xy();
                    usleep(10000);
                } while (touch.x == -1 && touch.y == -1);

                if(aginflag == 1) {
                    break; // 重玩
                } else {
                    // 退出游戏
                    pthread_mutex_unlock(&game_mutex);
                    goto exit;
                }
            } 
            else if(isGameOver()) {
                Show_Bmp(FAILURE, 0, 0);
                Swap_Buffers();
                game_running = false;
                // 等待用户点击
                Point touch;
                do {
                    touch = Get_xy();
                    usleep(10000);
                } while (touch.x == -1 && touch.y == -1);
                break;
            }
            else if(aginflag == 0) {
                // 退出游戏
                pthread_mutex_unlock(&game_mutex);
                goto exit;
            }

            pthread_mutex_unlock(&game_mutex);
        }

        // 等待线程退出
        game_running = false;
        pthread_join(thread_touch, NULL);
    }

exit:
    // 确保线程已终止
    game_running = false;
    pthread_join(thread_touch, NULL);
}





