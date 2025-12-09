#include "DouDizhu.h"
#include <stdio.h>
#include <stdlib.h>
#include "lcd.h"
#include "bmp.h"
#include "touch.h"
#include"buffer.h"
#include <pthread.h>
#include <time.h>
#include <stdio.h>
#include <unistd.h>
#include <stdbool.h>
#include "timer.h"
static pthread_mutex_t ai_mutex = PTHREAD_MUTEX_INITIALIZER;
static bool flagAI =  false;// 用于标记是否允许AI出牌
static bool AI = false; // 用于标记是否允许AI出牌
static int ai_think_count = 0;     // AI思考计时（秒）
 int playerCount = 0;
 Game game;

 // 退出按钮坐标和尺寸
#define BUTTON_RETURN_X 974     // 退出按钮X坐标
#define BUTTON_RETURN_Y 0       // 退出按钮Y坐标
#define BUTTON_RETURN_WIDTH 50    // 按钮宽度
#define BUTTON_RETURN_HEIGHT 100   // 按钮高度
#define RETURN_BMP "./pic/return.bmp" // 退出按钮图片路径
// 在现有宏定义区域添加
#define LANDLORD_MARK_WIDTH 60
#define LANDLORD_MARK_HEIGHT 30

// 三个玩家的地主标识位置
#define LANDLORD_MARK_PLAYER0_X 500
#define LANDLORD_MARK_PLAYER0_Y 300

#define LANDLORD_MARK_PLAYER1_X OTHERPLAYER_LEFT_X + (CARD_BACK_WIDTH - LANDLORD_MARK_WIDTH)/2
#define LANDLORD_MARK_PLAYER1_Y OTHERPLAYER_LEFT_Y - 30  // 左侧玩家上方

#define LANDLORD_MARK_PLAYER2_X OTHERPLAYER_RIGHT_X + (CARD_BACK_WIDTH - LANDLORD_MARK_WIDTH)/2
#define LANDLORD_MARK_PLAYER2_Y OTHERPLAYER_RIGHT_Y - 30  // 右侧玩家上方


#define MAX_CARD_WIDTH 70 // 卡牌最大宽度
#define MIN_CARD_SPACING 10 // 卡牌最小间距

#define OTHERPLAYER_LEFT_X 40  //其他玩家中左边的牌数显示区域x
#define OTHERPLAYER_RIGHT_X 880 //其他玩家中右边的牌数显示区域x
#define OTHERPLAYER_LEFT_Y  100 //其他玩家中左边的牌数显示区域y
#define OTHERPLAYER_RIGHT_Y   100//其他玩家中左边的牌数显示区域y

// 按钮区域定义
#define BUTTON_PLAY_X 400// 出牌按键位置
#define BUTTON_PLAY_Y 300// 出牌按键位置
#define BUTTON_PASS_X 600// 不出按键位置
#define BUTTON_PASS_Y 300// 不出按键位置
#define BUTTON_WIDTH 70
#define BUTTON_HEIGHT 100

//再来一局按键位置
#define BUTTON_AGAIN_X  280
#define BUTTON_AGAIN_Y  382
#define BUTTON_AGAIN_WIDTH 140
#define BUTTON_AGAIN_HEIGHT 60
//退出按键
#define BUTTON_EXIT_X  603
#define BUTTON_EXIT_Y  382

// 上回合出牌显示位置
#define LAST_COMBO_Y 100
#define LAST_COMBO_LABEL_Y 70

// 区域定义
#define PLAYER_CARD_Y 450 // 玩家卡牌的Y位置
#define TOP_AREA_HEIGHT 300 // 顶部区域高度（用于显示上回合出牌）


//叫地主按键
#define BUTTON_LANDLORD_YES_X  400  //叫地主
#define BUTTON_LANDLORD_YES_Y   300
#define BUTTON_LANDLORD_NO_X     600      //不叫
#define BUTTON_LANDLORD_NO_Y     300
#define BUTTON_LANDLORD_WIDTH  150
#define BUTTON_LANDLORD_HEIGHT 80
#define BUTTON_OPENGAME_X  422
#define BUTTON_OPENGAME_Y  295
#define BUTTON_OPENGAME_WIDTH 187
#define BUTTON_OPENGAME_HEIGHT  66

#define BUTTON_LANDLORD_YES "./pic/button_landlord_yes.bmp"
#define BUTTON_LANDLORD_NO "./pic/botton_landlord_no.bmp"
#define OPEN_GAME "./pic/open_game.bmp"
#define LANDLORD_BMP "./pic/bidLandlord.bmp"
#define CARD_BACK_BMP "./pic/Background.bmp"   // 牌堆背面图片
#define CARD_BACK_WIDTH 60                   // 牌堆图片宽度
#define CARD_BACK_HEIGHT 90                  // 牌堆图片高度

// 添加清除区域的高度定义
#define NUM_AREA_HEIGHT 20
#define NUM_AREA_WIDTH 40


void Show_Gam_DouDizhu(Card player_card, int x, int y, bool selected)
{
    const char *suitsbmp[] = {"Club","Diamond","Heart","Spade","JOKER-B", "JOKER-A"};
    const char *ranksbmp[] = {"3", "4", "5", "6", "7", "8", "9", "10", "J", "Q", "K", "A", "2"};
    
    int y_offset = selected ? -20 : 0; // 选中时上移
    
    if (player_card.suit >= 4) {
        char bmp_name[100] = {0};
        sprintf(bmp_name, "%s%s%s", "./pic/", suitsbmp[player_card.suit], ".bmp");
        Show_Bmp(bmp_name, x, y + y_offset);
    } else {
        char bmp_name[100] = {0};
        sprintf(bmp_name, "%s%s%s%s", "./pic/", suitsbmp[player_card.suit], ranksbmp[player_card.rank-3], ".bmp");
        Show_Bmp(bmp_name, x, y + y_offset);
    }

}
// 显示一个数字（0-9）
void drawDigit(int digit, int x, int y, int color) {
    // 定义8x8点阵数字
    const char digits[10][8] = {
        {0x3C, 0x42, 0x42, 0x42, 0x42, 0x42, 0x42, 0x3C}, // 0
        {0x08, 0x18, 0x28, 0x08, 0x08, 0x08, 0x08, 0x3E}, // 1
        {0x3C, 0x42, 0x02, 0x04, 0x18, 0x20, 0x40, 0x7E}, // 2
        {0x3C, 0x42, 0x02, 0x1C, 0x02, 0x02, 0x42, 0x3C}, // 3
        {0x04, 0x0C, 0x14, 0x24, 0x44, 0x7E, 0x04, 0x04}, // 4
        {0x7E, 0x40, 0x40, 0x7C, 0x02, 0x02, 0x42, 0x3C}, // 5
        {0x1C, 0x22, 0x40, 0x7C, 0x42, 0x42, 0x42, 0x3C}, // 6
        {0x7E, 0x02, 0x04, 0x08, 0x10, 0x10, 0x10, 0x10}, // 7
        {0x3C, 0x42, 0x42, 0x3C, 0x42, 0x42, 0x42, 0x3C}, // 8
        {0x3C, 0x42, 0x42, 0x42, 0x3E, 0x02, 0x44, 0x38}  // 9
    };
    
    for (int row = 0; row < 8; row++) {
        for (int col = 0; col < 8; col++) {
            if (digits[digit][row] & (1 << (7 - col))) {
                Draw_Point(x + col, y + row, color);
            }
        }
    }
}

// 显示数字组合（最多两位数的牌数）
void showNumber(int number, int x, int y, int color) {
    if (number < 10) {
        // 单个数字
        drawDigit(number, x, y, color);
    } else {
        // 两位数
        drawDigit(number / 10, x, y, color);      // 十位数
        drawDigit(number % 10, x + 10, y, color); // 个位数
    }
}
void showCardCount(int cardCount, int x, int y) {
    // 计算牌数显示的位置（在牌堆背景正下方居中）
    int numX = x + (CARD_BACK_WIDTH - NUM_AREA_WIDTH) / 2;  // 水平居中
    int numY = y + CARD_BACK_HEIGHT + 5;  // 牌堆下方5像素处
    
    // 清除原有数字区域（用背景覆盖）
    Show_Partial_Bmp(BACKGROUND_BMP, numX, numY, 
                     60, 30,  // 覆盖数字可能占据的区域
                     numX, numY);
    
    // 绘制新的牌数
    showNumber(cardCount, numX, numY, 0x0000FF);  // 蓝色数字，与背景区分
    Swap_Buffers();
}


//显示背景牌
void showPlayerCardStack(int cardCount, int x, int y) {
    // 清除牌数区域（保留牌堆背景）
     Show_Bmp(CARD_BACK_BMP, x, y);

    
}




// 更新所有玩家牌数显示 - 
void updateAllPlayerCardCount(Game *game) {
    // 显示左侧玩家牌堆
    showPlayerCardStack(game->players[1].cardCount, 
                       OTHERPLAYER_LEFT_X, 
                       OTHERPLAYER_LEFT_Y);
    
    // 显示右侧玩家牌堆
    showPlayerCardStack(game->players[2].cardCount, 
                       OTHERPLAYER_RIGHT_X,
                       OTHERPLAYER_RIGHT_Y);
    
}
//绘制抢地主按键
void drawBidLandlordButtons() {
    // 绘制叫地主按钮
    Show_Bmp(BUTTON_LANDLORD_YES, BUTTON_LANDLORD_YES_X, BUTTON_LANDLORD_YES_Y);
    
    // 绘制不叫地主按钮
    Show_Bmp(BUTTON_LANDLORD_NO, BUTTON_LANDLORD_NO_X, BUTTON_LANDLORD_NO_Y);
    
    Swap_Buffers();
}


// 出牌绘制按钮
void drawButtons() {
    // 绘制出牌按钮背景
    Show_Partial_Bmp(BACKGROUND_BMP, BUTTON_LANDLORD_YES_X, BUTTON_LANDLORD_YES_Y, 
                     BUTTON_LANDLORD_WIDTH, BUTTON_LANDLORD_HEIGHT, BUTTON_LANDLORD_YES_X, BUTTON_LANDLORD_YES_Y);
    // 绘制出牌按钮
    Show_Bmp("./pic/chupai.bmp", BUTTON_PLAY_X, BUTTON_PLAY_Y);

    // 绘制不出按钮
    Show_Bmp("./pic/pass.bmp", BUTTON_PASS_X, BUTTON_PASS_Y);

    // 绘制退出按钮
    Show_Bmp(RETURN_BMP, BUTTON_RETURN_X, BUTTON_RETURN_Y);

    Swap_Buffers();
}

// 显示出牌倒计时（补充完整坐标和实现）
void show_timer_count(int seconds,int x, int y) {
   // 计算牌数显示的位置
    int numX = x + CARD_BACK_WIDTH + 10;  // 右侧留出10像素
    int numY = y ;  // 牌堆下方像素处
    // 清除原有数字区域（用背景覆盖）
    Show_Partial_Bmp(BACKGROUND_BMP, numX, numY, 
                     80, 30,  // 覆盖数字可能占据的区域
                     numX, numY);

    // 绘制新的倒计时数字
    showNumber(seconds, numX, numY, 0xFF0000);  // 红色数字
    Swap_Buffers();
}



/*
函数根据玩家的牌数计算每张牌在屏幕上的水平位置，并动态调整牌之间的间距以适应屏幕宽度。
函数处理了特殊情况：0张或1张牌，并确保间距在最小间距和理想间距之间，最终实现牌的居中排列。
*/
void calculateCardPositions(Player *player, int positions[], int *spacing) {
    int cardCount = player->cardCount;
    
    // 处理特殊情况：0张或1张牌
    if (cardCount == 0) return;
    if (cardCount == 1) {
        positions[0] = (SCREEN_WIDTH - MAX_CARD_WIDTH) / 2;
        *spacing = 0;
        return;
    }
    
    // 计算最大可用宽度（屏幕宽度减去边距）
    int availableWidth = SCREEN_WIDTH - 40;
    
    // 计算理想间距（不重叠）
    int idealSpacing = MAX_CARD_WIDTH;
    
    // 计算需要的最小间距（考虑最小间距限制）
    int minSpacing = MIN_CARD_SPACING;
    
    // 计算所需总宽度
    int requiredWidth = (cardCount - 1) * minSpacing + MAX_CARD_WIDTH;
    
    // 动态调整间距
    if (requiredWidth <= availableWidth) {
        // 如果空间足够，使用理想间距或按比例扩大间距
        *spacing = (availableWidth - MAX_CARD_WIDTH) / (cardCount - 1);
        
        // 但不能超过最大宽度（防止间距过大）
        if (*spacing > idealSpacing) {
            *spacing = idealSpacing;
        }
    } else {
        // 空间不足时使用最小间距
        *spacing = minSpacing;
    }
    
    // 计算居中起始位置
    int totalWidth = (cardCount - 1) * *spacing + MAX_CARD_WIDTH;
    int startX = (SCREEN_WIDTH - totalWidth) / 2;
    
    // 计算每张牌的位置
    for (int i = 0; i < cardCount; i++) {
        positions[i] = startX + i * *spacing;
    }
}


// 刷新玩家手牌显示
void refreshPlayerCards(Player *player) {
    // 清除手牌区域（增加高度以容纳选中的牌）
    Show_Partial_Bmp(BACKGROUND_BMP, 0, PLAYER_CARD_Y - 30, SCREEN_WIDTH, 250, 0, PLAYER_CARD_Y - 70);
    
    // 计算每张牌的位置
    int positions[player->cardCount];
    int spacing;
    calculateCardPositions(player, positions, &spacing);
    
    // 先绘制所有未选中的牌
    for (int i = 0; i < player->cardCount; i++) {
        if (!player->selected[i]) {
            Show_Gam_DouDizhu(player->cards[i], positions[i], PLAYER_CARD_Y, false);
        }
    }
    
    
    // 再绘制所有选中的牌（在最上层）
    for (int i = 0; i < player->cardCount; i++) {
        if (player->selected[i]) {
            // 选中牌上移20像素，确保完全可见
            Show_Gam_DouDizhu(player->cards[i], positions[i], PLAYER_CARD_Y - 20, true);
        }
        
        // 保存位置信息用于触摸检测
        player->cardPositions[i] = positions[i];
    }
    Swap_Buffers();
    // 重新绘制按键
   
}

// 显示上回合出牌
void displayLastCombo(Game *game) {
    // 使用背景图片覆盖上回合出牌区域
    Show_Partial_Bmp(BACKGROUND_BMP, 100, 0, SCREEN_WIDTH-280, TOP_AREA_HEIGHT, 100, 0);
    
    if (game->lastCombo.count == 0) {
        return; // 没有上回合出牌
    }
    
    // 显示标签
    char label[50];
    sprintf(label, "上回合出牌: 玩家%d", game->lastPlayer + 1);
    printf("%s\n", label); // 控制台输出
    
    // 计算上回合出牌的总宽度
    int totalWidth = game->lastCombo.count * MAX_CARD_WIDTH;
    if (game->lastCombo.count > 1) {
        totalWidth += (game->lastCombo.count - 1) * MIN_CARD_SPACING;
    }
    
    // 计算起始位置
    int startX = (SCREEN_WIDTH - totalWidth) / 2;
    
    // 显示每张牌
    for (int i = 0; i < game->lastCombo.count; i++) {
        Show_Gam_DouDizhu(game->lastCombo.cards[i], startX + i * (MAX_CARD_WIDTH + MIN_CARD_SPACING), 
                         LAST_COMBO_Y, false);
    }
    //updateAllPlayerCardCount(game);
    Swap_Buffers();
}

// 检查触摸点是否在牌区域内
bool isCardTouched(int touch_x, int touch_y, int card_x, int card_index, int card_count) {
    int card_width = MAX_CARD_WIDTH;
    int card_height = 130; // 卡牌高度
    
    // 考虑选中的偏移
    int y_start = PLAYER_CARD_Y - 20; // 选中的牌会显示在CARD_Y-20的位置，未选中的在CARD_Y
    int y_end = y_start + card_height;
    
    if (touch_x >= card_x && 
        touch_x <= card_x + card_width &&
        touch_y >= y_start && 
        touch_y <= y_end) {
        return true;
    }
    return false;
}

// 检查触摸点是否在按钮区域内
int isButtonTouched(int touch_x, int touch_y) {
    // 检查出牌按钮
    if (touch_x >= BUTTON_PLAY_X && 
        touch_x <= BUTTON_PLAY_X + BUTTON_WIDTH &&
        touch_y >= BUTTON_PLAY_Y && 
        touch_y <= BUTTON_PLAY_Y + BUTTON_HEIGHT) {
        return 1; // 出牌按钮
    }
    
    // 检查不出按钮
    if (touch_x >= BUTTON_PASS_X && 
        touch_x <= BUTTON_PASS_X + BUTTON_WIDTH &&
        touch_y >= BUTTON_PASS_Y && 
        touch_y <= BUTTON_PASS_Y + BUTTON_HEIGHT) {
        return 2; // 不出按钮
    }
      if (touch_x >= BUTTON_RETURN_X && 
        touch_x <= BUTTON_RETURN_X + BUTTON_RETURN_WIDTH &&
        touch_y >= BUTTON_RETURN_Y && 
        touch_y <= BUTTON_RETURN_Y + BUTTON_RETURN_HEIGHT) {
        return 3; // 返回按钮
    }

   
    
    return 0; // 没有按按钮
}




// 初始化牌组
void initDeck(Card deck[]) {
    int id = 0;
    // 普通牌
    for (int suit = 0; suit < 4; suit++) {
        for (int rank = 3; rank <= 15; rank++) {
            deck[id].suit = suit;
            deck[id].rank = rank;
            deck[id].id = id;
            id++;
            if (id >= 52) break;
        }
    }
    // 大小王
    deck[52].suit = 4; deck[52].rank = 16; deck[52].id = 52; // 小王
    deck[53].suit = 5; deck[53].rank = 17; deck[53].id = 53; // 大王
}

// 洗牌
void shuffleDeck(Card deck[]) {
    srand(time(NULL));
    for (int i = 0; i < CARD_NUM; i++) {
        int j = rand() % CARD_NUM;
        Card temp = deck[i];
        deck[i] = deck[j];
        deck[j] = temp;
    }
}

// 比较函数，用于排序
int compareCards(const void *a, const void *b) {
    Card *cardA = (Card *)a;
    Card *cardB = (Card *)b;
    if (cardA->rank == cardB->rank) {
        return cardA->suit - cardB->suit;
    }
    return cardB->rank - cardA->rank;
}

// 发牌
void dealCards(Game *game) {
    int cardIndex = 0;
    for (int i = 0; i < PLAYER_CARDS; i++) {
        for (int j = 0; j < PLAYER_NUM; j++) {
            game->players[j].cards[i] = game->deck[cardIndex++];
            game->players[j].cardCount++;
        }
    }
    
    // 排序玩家手牌
    for (int i = 0; i < PLAYER_NUM; i++) {
        qsort(game->players[i].cards, game->players[i].cardCount, sizeof(Card), compareCards);
    }
}

// 电脑玩家叫地主决策
bool computerBidDecision(Player *player) {
    // 简单策略：如果有2或王，就叫地主
    for (int i = 0; i < player->cardCount; i++) {
        if (player->cards[i].rank >= 15 || player->cards[i].suit >= 4) {
            return true;
        }
    }
    return false;
}

// 检查触摸点是否在结束域内，决定是否叫地址
int islandlordTouched(int touch_x, int touch_y) {
    
    if (touch_x >= BUTTON_LANDLORD_YES_X && 
        touch_x <= BUTTON_LANDLORD_YES_X  + BUTTON_LANDLORD_WIDTH &&
        touch_y >= BUTTON_LANDLORD_YES_Y && 
        touch_y <= BUTTON_LANDLORD_YES_Y+BUTTON_LANDLORD_HEIGHT) {
        return 1;//叫地主按键
    }
    
    if (touch_x >= BUTTON_LANDLORD_NO_X && 
        touch_x <= BUTTON_LANDLORD_NO_X  + BUTTON_LANDLORD_WIDTH &&
        touch_y >= BUTTON_LANDLORD_NO_Y && 
        touch_y <= BUTTON_LANDLORD_NO_Y+BUTTON_LANDLORD_HEIGHT) {
        return 0; // 不叫按键
    }
    
    return -1; // 没有按按钮
}


// 2. 实现绘制地主标识的函数
void drawLandlordMark(int playerIndex) {
    // 先清除所有位置的地主标识
    Show_Partial_Bmp(BACKGROUND_BMP,
                    LANDLORD_MARK_PLAYER0_X, LANDLORD_MARK_PLAYER0_Y,
                    LANDLORD_MARK_WIDTH, LANDLORD_MARK_HEIGHT,
                    LANDLORD_MARK_PLAYER0_X, LANDLORD_MARK_PLAYER0_Y);
                    
    Show_Partial_Bmp(BACKGROUND_BMP,
                    LANDLORD_MARK_PLAYER1_X, LANDLORD_MARK_PLAYER1_Y,
                    LANDLORD_MARK_WIDTH, LANDLORD_MARK_HEIGHT,
                    LANDLORD_MARK_PLAYER1_X, LANDLORD_MARK_PLAYER1_Y);
                    
    Show_Partial_Bmp(BACKGROUND_BMP,
                    LANDLORD_MARK_PLAYER2_X, LANDLORD_MARK_PLAYER2_Y,
                    LANDLORD_MARK_WIDTH, LANDLORD_MARK_HEIGHT,
                    LANDLORD_MARK_PLAYER2_X, LANDLORD_MARK_PLAYER2_Y);
    
    // 根据地主索引绘制对应的标识
    int x, y;
    switch(playerIndex) {
        case 0:
            x = LANDLORD_MARK_PLAYER0_X;
            y = LANDLORD_MARK_PLAYER0_Y;
            break;
        case 1:
            x = LANDLORD_MARK_PLAYER1_X;
            y = LANDLORD_MARK_PLAYER1_Y;
            break;
        case 2:
            x = LANDLORD_MARK_PLAYER2_X;
            y = LANDLORD_MARK_PLAYER2_Y;
            break;
        default:
            return; // 无效索引
    }
    
    // 绘制"地主"文字（假设使用红色突出显示）
    Show_Bmp("./pic/landlord_mark.bmp", x, y);
    // 或者绘制地主图标（如果有对应的图片）
    // Show_Bmp("./pic/landlord_mark.bmp", x, y);
    
    Swap_Buffers();
}

// 叫地主过程
void bidLandlord(Game *game) {
    refreshPlayerCards(&game->players[0]);
   
    printf("\n叫地主阶段开始:\n");
    
    // 设置玩家类型：玩家1为真人，其他为电脑
    game->players[0].isHuman = true;
    game->players[1].isHuman = false;
    game->players[2].isHuman = false;
    for (int i = 0; i < PLAYER_NUM; i++) {
        if (game->players[i].isHuman) {
          drawBidLandlordButtons();
            Point touch =  Get_xy();
            while(islandlordTouched(touch.x,touch.y)==-1)
            {
                touch = Get_xy();
            }
            printf("玩家%d(真人)是否叫地主? (1:是 0:否): ", i+1);
            int choice;
           choice = islandlordTouched(touch.x,touch.y);
            if (choice == 1) {
                game->landlordIndex = i;
                game->players[i].isLandlord = true;
                printf("玩家%d成为地主!\n", i+1);
                break;
            }
        } else {
            if (computerBidDecision(&game->players[i])) {
                game->landlordIndex = i;
                game->players[i].isLandlord = true;
                printf("玩家%d(电脑)叫地主!\n", i+1);
                break;
            } else {
                printf("玩家%d(电脑)不叫地主\n", i+1);
            }
        }
    }
    
    // 如果没有玩家叫地主，默认第一个玩家为地主
    if (game->landlordIndex == -1) {
        game->landlordIndex = 0;
        game->players[0].isLandlord = true;
        printf("没有玩家叫地主，默认玩家1为地主!\n");
    }
    
    // 地主获得底牌
    for (int i = CARD_NUM - 3; i < CARD_NUM; i++) {
        int index = game->players[game->landlordIndex].cardCount;
        game->players[game->landlordIndex].cards[index] = game->deck[i];
        game->players[game->landlordIndex].cardCount++;
    }
    
    // 重新排序地主手牌
    qsort(game->players[game->landlordIndex].cards, 
          game->players[game->landlordIndex].cardCount, 
          sizeof(Card), compareCards);
    // 显示地主标识
    showCardCount(game->players[1].cardCount, OTHERPLAYER_LEFT_X , OTHERPLAYER_LEFT_Y);
    showCardCount(game->players[2].cardCount, OTHERPLAYER_RIGHT_X , OTHERPLAYER_RIGHT_Y);
    drawLandlordMark(game->landlordIndex);
    return ;

}




// 判断牌型 
CardType determineCardType(Card cards[], int count) {
    
    if (count <= 0) return INVALID;
    // 单牌
    if (count == 1) return SINGLE;
    // 对子
    if (count == 2) {
        if (cards[0].rank == cards[1].rank) return PAIR;
        // 王炸
        if ((cards[0].rank == 16 && cards[1].rank == 17) || (cards[0].rank == 17 && cards[1].rank == 16))
            return ROCKET;
        return INVALID;
    }
    // 三张
    if (count == 3) {
        if (cards[0].rank == cards[1].rank && cards[1].rank == cards[2].rank) return THREE;
        return INVALID;
    }
    // 四张
    if (count == 4) {
        // 炸弹
        if (cards[0].rank == cards[1].rank && cards[1].rank == cards[2].rank && cards[2].rank == cards[3].rank)
            return BOMB;
        // 三带一
        if ((cards[0].rank == cards[1].rank && cards[1].rank == cards[2].rank) ||
            (cards[1].rank == cards[2].rank && cards[2].rank == cards[3].rank))
            return THREE_WITH_ONE;
        return INVALID;
    }
    // 五张
    if (count == 5) {
        // 三带二
        if ((cards[0].rank == cards[1].rank && cards[1].rank == cards[2].rank && cards[3].rank == cards[4].rank) ||
            (cards[2].rank == cards[3].rank && cards[3].rank == cards[4].rank && cards[0].rank == cards[1].rank))
            return THREE_WITH_TWO;
        // 顺子
        bool isStraight = true;
        for (int i = 0; i < count - 1; i++) {
            if (cards[i].rank > 14 || cards[i+1].rank > 14 || cards[i].rank != cards[i+1].rank + 1) {
                isStraight = false;
                break;
            }
        }
        if (isStraight) return STRAIGHT;
        return INVALID;
    }
    // 顺子（5张及以上，不能有2和王）
    if (count >= 5) {
        bool isStraight = true;
        for (int i = 0; i < count - 1; i++) {
            if (cards[i].rank > 14 || cards[i+1].rank > 14 || cards[i].rank != cards[i+1].rank + 1) {
                isStraight = false;
                break;
            }
        }
        if (isStraight) return STRAIGHT;
    }
    // 连对（3对及以上，且连续）
    if (count >= 6 && count % 2 == 0) {
        bool isPairs = true;
        for (int i = 0; i < count; i += 2) {
            if (cards[i].rank != cards[i+1].rank) {
                isPairs = false;
                break;
            }
            if (i < count - 2 && cards[i].rank != cards[i+2].rank + 1) {
                isPairs = false;
                break;
            }
            if (cards[i].rank > 14) { // 不能有2和王
                isPairs = false;
                break;
            }
        }
        if (isPairs) return CONSECUTIVE_PAIRS;
    }
    // 飞机（连续两组及以上三张）
    if (count >= 6 && count % 3 == 0) {
        int group = count / 3;
        bool isAirplane = true;
        for (int i = 0; i < count; i += 3) {
            if (!(cards[i].rank == cards[i+1].rank && cards[i+1].rank == cards[i+2].rank)) {
                isAirplane = false;
                break;
            }
            if (i < count - 3 && cards[i].rank != cards[i+3].rank + 1) {
                isAirplane = false;
                break;
            }
            if (cards[i].rank > 14) {
                isAirplane = false;
                break;
            }
        }
        if (isAirplane) return AIRPLANE;
    }
    // 四带二（四张+两张单牌或一对）
    if (count == 6) {
        // 四带两单
        if ((cards[0].rank == cards[1].rank && cards[1].rank == cards[2].rank && cards[2].rank == cards[3].rank) ||
            (cards[1].rank == cards[2].rank && cards[2].rank == cards[3].rank && cards[3].rank == cards[4].rank) ||
            (cards[2].rank == cards[3].rank && cards[3].rank == cards[4].rank && cards[4].rank == cards[5].rank))
            return FOUR_WITH_TWO;
        // 四带两对
        if ((cards[0].rank == cards[1].rank && cards[2].rank == cards[3].rank && cards[4].rank == cards[5].rank) &&
            (cards[0].rank != cards[2].rank && cards[0].rank != cards[4].rank && cards[2].rank != cards[4].rank))
            return FOUR_WITH_TWO_PAIRS;
    }
    // 飞机带单（如33344456）
    if (count >= 8 && count % 4 == 0) {
        int tripleCount = count / 4 * 3;
        bool isAirplane = true;
        for (int i = 0; i < tripleCount; i += 3) {
            if (!(cards[i].rank == cards[i+1].rank && cards[i+1].rank == cards[i+2].rank)) {
                isAirplane = false;
                break;
            }
            if (i < tripleCount - 3 && cards[i].rank != cards[i+3].rank + 1) {
                isAirplane = false;
                break;
            }
            if (cards[i].rank > 14) {
                isAirplane = false;
                break;
            }
        }
        if (isAirplane) return AIRPLANE_WITH_SINGLES;
    }
    // 飞机带对（如3334445566）
    if (count >= 10 && count % 5 == 0) {
        int tripleCount = count / 5 * 3;
        bool isAirplane = true;
        for (int i = 0; i < tripleCount; i += 3) {
            if (!(cards[i].rank == cards[i+1].rank && cards[i+1].rank == cards[i+2].rank)) {
                isAirplane = false;
                break;
            }
            if (i < tripleCount - 3 && cards[i].rank != cards[i+3].rank + 1) {
                isAirplane = false;
                break;
            }
            if (cards[i].rank > 14) {
                isAirplane = false;
                break;
            }
        }
        // 检查后面是否都是对子
        bool allPairs = true;
        for (int i = tripleCount; i < count; i += 2) {  
            if (cards[i].rank != cards[i+1].rank) {
                allPairs = false;
                break;
            }
        }
        if (isAirplane && allPairs) return AIRPLANE_WITH_PAIRS;
    }

    return INVALID;
}

// 计算牌型的值
int calculateComboValue(CardCombo *combo) {
    if (combo->count == 0) return 0;
    return combo->cards[0].rank * 100 + combo->type;// 假设牌型值由牌的最大值和类型决定
}

// 检查是否可以出牌
bool canPlayCards(CardCombo *last, CardCombo *current) {
    if (current->type == PASS) {
        return (last->count > 0); // 首出不能跳过
    }
    if (last->count == 0) return true; // 第一手牌
    
    if (current->type == ROCKET) return true;
    if (current->type == BOMB && last->type != BOMB) return true;
    
    if (current->type != last->type || current->count != last->count) {
        return false;
    }
    
    return current->value > last->value;
}

// 辅助函数：查找最小的合法出牌（比last大），找到则填充到combo并返回true，否则返回false
// 辅助函数：判断牌是否为普通牌（非2和王）
bool isNormalCard(Card card) {
    return card.rank >= 3 && card.rank <= 14; // 假设3-14为普通牌(A=14)，2=15，小王=16，大王=17
}
// 玩家出牌（触摸屏版本）
bool playerPlayCards(Player *player, CardCombo *combo, CardCombo *last,Game *game) {
    
    // 初始化选择状态
    for (int i = 0; i < player->cardCount; i++) {
        player->selected[i] = false;
    }
    
    // 刷新显示
    refreshPlayerCards(player);
    
    while (1) {
        Point touch = Get_xy();
        //如果触摸点有效
        if (touch.x != -1 && touch.y != -1) {
            // 检查是否点击了牌
            for (int i = 0; i < player->cardCount; i++) {
                if (isCardTouched(touch.x, touch.y, player->cardPositions[i], i, player->cardCount)) {
                    player->selected[i] = !player->selected[i]; // 切换选择状态
                    
                    // 直接刷新整个牌组（更可靠）
                    refreshPlayerCards(player);
                    break;
                }
            }
            
            // 检查是否点击了按钮
            int button = isButtonTouched(touch.x, touch.y);

            if (button == 1) { // 出牌按钮
                // 收集选中的牌
                combo->count = 0;
                for (int i = 0; i < player->cardCount; i++) {
                    if (player->selected[i]) {
                        combo->cards[combo->count++] = player->cards[i];
                    }
                }
                
                if (combo->count == 0) {
                    printf("请选择要出的牌!\n");
                    continue;
                }
                
                // 确定牌型
                qsort(combo->cards, combo->count, sizeof(Card), compareCards);//给选中的牌排序
                combo->type = determineCardType(combo->cards, combo->count);
                if (combo->type == INVALID) {
                    printf("无效的牌型! 请重新选择.\n");
                    continue;
                }
                
                // 计算牌型值
                combo->value = calculateComboValue(combo);
                
                // 从玩家手牌中移除已出的牌
                int new_index = 0;
                for (int i = 0; i < player->cardCount; i++) {
                    if (!player->selected[i]) {
                        player->cards[new_index++] = player->cards[i];
                    }
                }
                player->cardCount = new_index;
                
                // +++ 新增：成功出牌后清除所有选择状态 +++
                for (int i = 0; i < MAX_CARDS; i++) {
                    player->selected[i] = false;
                }
                
                return true;
            }
            else if (button == 2) { // 不出按钮
                // 检查是否可以跳过（首出不能跳过）
                if (last->count == 0) {
                    printf("首出不能跳过！\n");
                    continue;
                }
                
                // +++ 新增：选择跳过时清除所有选择状态 +++
                for (int i = 0; i < MAX_CARDS; i++) {
                    printf("error\n");
                    player->selected[i] = false;
                }
                
                combo->count = 0;
                combo->type = PASS; // 设置为跳过类型
                player->passed = true;
                return true;
            }
            else if(button ==3){
                game->gameOver = true;
                game->gameOverpro = true;
                return true;
            }
          

        }
        usleep(100000); // 睡眠100ms，避免过于频繁检测
    }
}
// 检查两张牌是否相等
bool cardsEqual(Card a, Card b) {
    return a.rank == b.rank && a.suit == b.suit;
}

// 安全移除牌函数
void removeCardsSafely(Player *player, CardCombo *combo) {
    // 确保combo不超过玩家手牌数量  
    if (combo->count > player->cardCount) {
        printf("错误：尝试移除超过手牌数量的牌！\n");
        return;
    }
    int newIndex = 0;
    bool used[MAX_CARDS] = {false}; // 使用静态数组替代动态分配

    // 标记已使用的牌
    for (int i = 0; i < combo->count; i++) {
        for (int j = 0; j < player->cardCount; j++) {
            if (!used[j] && cardsEqual(combo->cards[i], player->cards[j])) {
                used[j] = true;
                break;
            }
        }
    }

    // 重建牌组
    for (int i = 0; i < player->cardCount; i++) {
        if (!used[i]) {
            player->cards[newIndex++] = player->cards[i];
        }
    }
    player->cardCount = newIndex;
}

// 辅助函数：检查是否是有效顺子
bool isValidStraight(Player *player, int start, int len) {
    for (int i = 0; i < len - 1; i++) {
        // 确保不是2或王，且连续
        if (player->cards[start+i].rank <= 14 && 
            player->cards[start+i+1].rank <= 14 &&
            player->cards[start+i].rank != player->cards[start+i+1].rank + 1) {
            return false;
        }
    }
    return true;
}


// 辅助函数：查找最小的合法出牌（比last大），找到则填充到combo并返回true，否则返回false
bool findMinValidCombo(Player *player, CardCombo *last, CardCombo *combo) {
    // 先处理普通牌型（从小到大），再处理炸弹，最后处理王炸
    // 这样确保优先出最小的合法牌，而非直接出炸弹
    
    // 1. 单牌
    if (last->type == SINGLE) {
        for (int i = 0; i < player->cardCount; i++) { // 从小说到大，找到第一个比last大的
            if (isNormalCard(player->cards[i]) && player->cards[i].rank > last->cards[0].rank) {
                combo->count = 1;
                combo->cards[0] = player->cards[i];
                combo->type = SINGLE;
                combo->value = calculateComboValue(combo);
                return true;
            }
        }
    }
    
    // 2. 对子
    if (last->type == PAIR) {
        for (int i = 0; i <= player->cardCount - 2; i++) {
            if (isNormalCard(player->cards[i]) && 
                player->cards[i].rank == player->cards[i+1].rank &&
                player->cards[i].rank > last->cards[0].rank) {
                combo->count = 2;
                combo->cards[0] = player->cards[i];
                combo->cards[1] = player->cards[i+1];
                combo->type = PAIR;
                combo->value = calculateComboValue(combo);
                return true;
            }
        }
    }
    
    // 3. 三张
    if (last->type == THREE) {
        for (int i = 0; i <= player->cardCount - 3; i++) {
            if (isNormalCard(player->cards[i]) && 
                player->cards[i].rank == player->cards[i+1].rank &&
                player->cards[i].rank == player->cards[i+2].rank &&
                player->cards[i].rank > last->cards[0].rank) {
                combo->count = 3;
                for (int j = 0; j < 3; j++) combo->cards[j] = player->cards[i+j];
                combo->type = THREE;
                combo->value = calculateComboValue(combo);
                return true;
            }
        }
    }
    
    // 4. 顺子（5张及以上连续单牌，不包含2和王）
    if (last->type == STRAIGHT) {
        int requiredLen = last->count;
        if (requiredLen < 5 || player->cardCount < requiredLen) return false;
        
        int lastMaxRank = last->cards[last->count - 1].rank;
        
        for (int i = 0; i <= player->cardCount - requiredLen; i++) {
            bool isStraight = true;
            int currentMaxRank = player->cards[i + requiredLen - 1].rank;
            
            // 顺子不能包含2和王，且最大牌需大于上家
            if (!isNormalCard(player->cards[i + requiredLen - 1]) || currentMaxRank <= lastMaxRank) {
                continue;
            }
            
            // 检查连续性
            for (int j = i; j < i + requiredLen - 1; j++) {
                if (player->cards[j].rank + 1 != player->cards[j + 1].rank || 
                    !isNormalCard(player->cards[j])) {
                    isStraight = false;
                    break;
                }
            }
            
            if (isStraight) {
                combo->count = requiredLen;
                combo->type = STRAIGHT;
                for (int j = 0; j < requiredLen; j++) {
                    combo->cards[j] = player->cards[i + j];
                }
                combo->value = calculateComboValue(combo);
                return true;
            }
        }
    }
    
    // 5. 连对（3对及以上连续对子，不包含2和王）
    if (last->type == CONSECUTIVE_PAIRS) {
        int pairCount = last->count / 2; // 每对2张
        if (pairCount < 3 || player->cardCount < pairCount * 2) return false;
        
        int lastMaxRank = last->cards[last->count - 1].rank;
        
        for (int i = 0; i <= player->cardCount - pairCount * 2; i++) {
            bool isSeqPair = true;
            int currentMaxRank = -1;
            
            for (int j = 0; j < pairCount; j++) {
                int pos = i + j * 2;
                // 检查是否为对子且是普通牌
                if (pos + 1 >= player->cardCount || 
                    player->cards[pos].rank != player->cards[pos + 1].rank ||
                    !isNormalCard(player->cards[pos])) {
                    isSeqPair = false;
                    break;
                }
                // 检查连续性
                if (j > 0 && player->cards[pos].rank != player->cards[pos - 2].rank + 1) {
                    isSeqPair = false;
                    break;
                }
                currentMaxRank = player->cards[pos].rank;
            }
            
            if (isSeqPair && currentMaxRank > lastMaxRank) {
                combo->count = pairCount * 2;
                combo->type =  CONSECUTIVE_PAIRS;
                for (int j = 0; j < combo->count; j++) {
                    combo->cards[j] = player->cards[i + j];
                }
                combo->value = calculateComboValue(combo);
                return true;
            }
        }
    }
    
    // 6. 三带一（三张 + 一张单牌）
    if (last->type == THREE_WITH_ONE) {
        int lastThreeRank = last->cards[0].rank; // 上家三张的点数
        
        for (int i = 0; i <= player->cardCount - 3; i++) {
            // 找到三张相同的牌
            if (player->cards[i].rank == player->cards[i+1].rank &&
                player->cards[i].rank == player->cards[i+2].rank &&
                player->cards[i].rank > lastThreeRank) {
                
                int threeRank = player->cards[i].rank;
                // 寻找一张不相关的单牌
                for (int j = 0; j < player->cardCount; j++) {
                    // 跳过三张中的牌，且单牌不能与三张同点
                    if ((j >= i && j <= i + 2) || player->cards[j].rank == threeRank) {
                        continue;
                    }
                    // 找到最小的有效单牌
                    combo->count = 4;
                    combo->cards[0] = player->cards[i];
                    combo->cards[1] = player->cards[i+1];
                    combo->cards[2] = player->cards[i+2];
                    combo->cards[3] = player->cards[j];
                    combo->type = THREE_WITH_ONE;
                    combo->value = calculateComboValue(combo);
                    return true;
                }
            }
        }
    }
    
    // 7. 三带二（三张 + 一对）
    if (last->type == THREE_WITH_TWO) {
        int lastThreeRank = last->cards[0].rank;
        
        for (int i = 0; i <= player->cardCount - 3; i++) {
            if (player->cards[i].rank == player->cards[i+1].rank &&
                player->cards[i].rank == player->cards[i+2].rank &&
                player->cards[i].rank > lastThreeRank) {
                
                int threeRank = player->cards[i].rank;
                // 寻找一对不相关的牌
                for (int j = 0; j <= player->cardCount - 2; j++) {
                    // 跳过三张中的位置，且对子不能与三张同点
                    if ((j >= i && j <= i + 2) || (j + 1 >= i && j + 1 <= i + 2) ||
                        player->cards[j].rank == threeRank) {
                        continue;
                    }
                    if (player->cards[j].rank == player->cards[j+1].rank) {
                        combo->count = 5;
                        combo->cards[0] = player->cards[i];
                        combo->cards[1] = player->cards[i+1];
                        combo->cards[2] = player->cards[i+2];
                        combo->cards[3] = player->cards[j];
                        combo->cards[4] = player->cards[j+1];
                        combo->type = THREE_WITH_TWO;
                        combo->value = calculateComboValue(combo);
                        return true;
                    }
                }
            }
        }
    }
    
    // 8. 飞机（至少2组连续三张，带单牌）
    if (last->type == AIRPLANE) {
        int groupCount = last->count / 4; // 每组3张+1张单牌
        if (groupCount < 2 || player->cardCount < groupCount * 4) return false;
        
        int lastMaxRank = last->cards[groupCount * 3 - 1].rank;
        
        for (int i = 0; i <= player->cardCount - groupCount * 3; i++) {
            bool isAirplane = true;
            int currentMaxRank = -1;
            
            // 检查连续的groupCount组三张
            for (int j = 0; j < groupCount; j++) {
                int pos = i + j * 3;
                if (pos + 2 >= player->cardCount ||
                    player->cards[pos].rank != player->cards[pos+1].rank ||
                    player->cards[pos].rank != player->cards[pos+2].rank) {
                    isAirplane = false;
                    break;
                }
                // 检查与前一组的连续性
                if (j > 0 && player->cards[pos].rank != player->cards[pos - 3].rank + 1) {
                    isAirplane = false;
                    break;
                }
                currentMaxRank = player->cards[pos].rank;
            }
            
            if (isAirplane && currentMaxRank > lastMaxRank) {
                // 收集三张部分
                int cardIdx = 0;
                for (int j = 0; j < groupCount; j++) {
                    int pos = i + j * 3;
                    combo->cards[cardIdx++] = player->cards[pos];
                    combo->cards[cardIdx++] = player->cards[pos+1];
                    combo->cards[cardIdx++] = player->cards[pos+2];
                }
                
                // 收集单牌部分
                int singlesFound = 0;
                for (int j = 0; j < player->cardCount && singlesFound < groupCount; j++) {
                    bool inThree = false;
                    for (int k = 0; k < groupCount; k++) {
                        int threePos = i + k * 3;
                        if (j >= threePos && j <= threePos + 2) {
                            inThree = true;
                            break;
                        }
                    }
                    if (!inThree && player->cards[j].rank != player->cards[i + singlesFound * 3].rank) {
                        combo->cards[cardIdx++] = player->cards[j];
                        singlesFound++;
                    }
                }
                
                if (singlesFound == groupCount) {
                    combo->count = groupCount * 4;
                    combo->type = AIRPLANE;
                    combo->value = calculateComboValue(combo);
                    return true;
                }
            }
        }
    }
    
    // 9. 炸弹（4张相同）
    for (int i = 0; i <= player->cardCount - 4; i++) {
        if (player->cards[i].rank == player->cards[i+1].rank &&
            player->cards[i].rank == player->cards[i+2].rank &&
            player->cards[i].rank == player->cards[i+3].rank) {
            // 炸弹可以打任何非炸弹牌型，或比它小的炸弹
            if (last->type != BOMB || last->type != ROCKET) {
                combo->count = 4;
                for (int j = 0; j < 4; j++) combo->cards[j] = player->cards[i+j];
                combo->type = BOMB;
                combo->value = calculateComboValue(combo);
                // 只有当没有更小的牌型时才出炸弹
                if (last->type == BOMB) {
                    if (combo->value > last->value) return true;
                } else {
                    return true;
                }
            }
        }
    }
    
    // 10. 王炸（最大牌型）
    for (int i = 0; i < player->cardCount - 1; i++) {
        if ((player->cards[i].rank == 16 && player->cards[i+1].rank == 17) ||
            (player->cards[i].rank == 17 && player->cards[i+1].rank == 16)) {
            // 王炸可以打任何牌型（除了其他王炸，但一副牌只有一个王炸）
            combo->count = 2;
            combo->cards[0] = player->cards[i];
            combo->cards[1] = player->cards[i+1];
            combo->type = ROCKET;
            combo->value = calculateComboValue(combo);
            return true;
        }
    }
    
    // 没有找到合法牌型
    return false;
}

// 辅助函数：首出时查找最优牌型（优先多牌型减少手牌）
bool findBestFirstCombo(Player *player, CardCombo *combo) {
    // 优先级：顺子 > 连对 > 三带 > 三张 > 对子 > 单牌
    // 1. 尝试顺子（优先5张短顺子，容易脱手）
    for (int len = 5; len <= 12; len++) {  // 顺子长度5-12
        if (player->cardCount < len) break;
        
        for (int i = 0; i <= player->cardCount - len; i++) {
            bool isStraight = true;
            for (int j = i; j < i + len - 1; j++) {
                if (player->cards[j].rank + 1 != player->cards[j+1].rank ||
                    player->cards[j].rank >= 15) {  // 不包含2和王
                    isStraight = false;
                    break;
                }
            }
            if (isStraight) {
                combo->count = len;
                combo->type = STRAIGHT;
                for (int j = 0; j < len; j++) {
                    combo->cards[j] = player->cards[i + j];
                }
                combo->value = calculateComboValue(combo);
                return true;
            }
        }
    }
    
    // 2. 尝试连对（3对及以上）
    for (int pairCount = 3; pairCount <= 10; pairCount++) {  // 3-10对
        int totalCards = pairCount * 2;
        if (player->cardCount < totalCards) break;
        
        for (int i = 0; i <= player->cardCount - totalCards; i++) {
            bool isSeqPair = true;
            for (int j = 0; j < pairCount; j++) {
                int pos = i + j * 2;
                if (pos + 1 >= player->cardCount ||
                    player->cards[pos].rank != player->cards[pos+1].rank ||
                    player->cards[pos].rank >= 15 ||  // 不包含2和王
                    (j > 0 && player->cards[pos].rank != player->cards[pos-2].rank + 1)) {
                    isSeqPair = false;
                    break;
                }
            }
            if (isSeqPair) {
                combo->count = totalCards;
                combo->type = CONSECUTIVE_PAIRS;
                for (int j = 0; j < totalCards; j++) {
                    combo->cards[j] = player->cards[i + j];
                }
                combo->value = calculateComboValue(combo);
                return true;
            }
        }
    }
    
    // 3. 尝试三带一（优先带单牌消耗散牌）
    for (int i = 0; i <= player->cardCount - 3; i++) {
        if (player->cards[i].rank == player->cards[i+1].rank &&
            player->cards[i].rank == player->cards[i+2].rank) {
            
            // 找一张最小的单牌作为带牌
            for (int j = 0; j < player->cardCount; j++) {
                if (j < i || j > i + 2) {  // 不是三张中的牌
                    combo->count = 4;
                    combo->type = THREE_WITH_ONE;
                    combo->cards[0] = player->cards[i];
                    combo->cards[1] = player->cards[i+1];
                    combo->cards[2] = player->cards[i+2];
                    combo->cards[3] = player->cards[j];
                    combo->value = calculateComboValue(combo);
                    return true;
                }
            }
        }
    }
    
    // 4. 三张
    for (int i = 0; i <= player->cardCount - 3; i++) {
        if (player->cards[i].rank == player->cards[i+1].rank &&
            player->cards[i].rank == player->cards[i+2].rank) {
            combo->count = 3;
            combo->type = THREE;
            for (int j = 0; j < 3; j++) combo->cards[j] = player->cards[i+j];
            combo->value = calculateComboValue(combo);
            return true;
        }
    }
    
    // 5. 对子
    for (int i = 0; i <= player->cardCount - 2; i++) {
        if (player->cards[i].rank == player->cards[i+1].rank) {
            combo->count = 2;
            combo->type = PAIR;
            combo->cards[0] = player->cards[i];
            combo->cards[1] = player->cards[i+1];
            combo->value = calculateComboValue(combo);
            return true;
        }
    }
    
    // 6. 单牌（最后选择，出最小的单牌）
    if (player->cardCount >= 1) {
        combo->count = 1;
        combo->type = SINGLE;
        combo->cards[0] = player->cards[0];  // 假设手牌已排序，0是最小
        combo->value = calculateComboValue(combo);
        return true;
    }
    
    return false;
}

// AI出牌逻辑
void computerPlayCards(Player *player, CardCombo *last, CardCombo *current) {
    current->count = 0;
    current->type = PASS;
    player->passed = true;
    
    // 检查手牌是否为空
    if (player->cardCount == 0) return;
    
    // 首出策略：优先出多牌型减少手牌数量
    if (last->count == 0) {
        if (findBestFirstCombo(player, current)) {
            removeCardsSafely(player, current);
            player->passed = false;
        }
        return;
    }
    
    // 非首出：判断是否要压牌（增加策略性判断）
    bool shouldPlay = true;
    
    // 策略1：如果只剩少量牌（<=3张），尽量压牌争取胜利
    // 策略2：如果手牌多且当前牌型是大牌（炸弹），考虑保留
    if (player->cardCount > 10 && (current->type == BOMB || current->type == ROCKET)) {
        shouldPlay = false;  // 手牌多的时候保留炸弹
    }
    
    // 查找可压牌型
    if (shouldPlay && findMinValidCombo(player, last, current)) {
        removeCardsSafely(player, current);
        player->passed = false;
        return;
    }
    
    // 没有合适牌型或策略上选择不出牌
    current->count = 0;
    current->type = PASS;
    player->passed = true;
}


// 检查游戏是否结束
bool checkGameOver(Game *game) {
    for (int i = 0; i < PLAYER_NUM; i++) {
        printf("玩家%d 剩余牌数: %d, isLandlord=%d\n", i+1, game->players[i].cardCount, game->players[i].isLandlord);
        if (game->players[i].cardCount == 0) {
            game->gameOver = true;
            printf("\n游戏结束! 玩家%d获胜!\n", i+1);
            if (game->players[i].isLandlord) {
                printf("地主阵营获胜!\n");
                Show_Bmp("./pic/dizhu_win.bmp",0,0);
                Swap_Buffers();
            } else {
                printf("农民阵营获胜!\n");
                Show_Bmp("./pic/nongming_win.bmp",0,0);
                Swap_Buffers();
            }
            return true;
        }
    }
    return false;
}

// 修改on_timer_tick，仅更新计数，不直接绘图
void on_timer_tick(int remaining) {
    pthread_mutex_lock(&ai_mutex);
    if (AI) {
        ai_think_count++;
        printf("AI思考中... 剩余%d秒\n", 3 - ai_think_count);
        if (ai_think_count >= 3) {
            flagAI = false;
            AI = false;
            ai_think_count = 0;
        }
    }
    pthread_mutex_unlock(&ai_mutex);
}

// 超时回调函数（未使用，保留备用）
void on_timer_timeout() {
    printf("计时超时！\n");
}

// 在ai_think_delay中由主线程刷新倒计时
void ai_think_delay() {
    pthread_mutex_lock(&ai_mutex);
    ai_think_count = 0;
    AI = true;
    flagAI = true;
    pthread_mutex_unlock(&ai_mutex);

    while (1) {
        pthread_mutex_lock(&ai_mutex);
        bool wait_over = !flagAI;
        int current_count = ai_think_count;  // 主线程获取计数
        pthread_mutex_unlock(&ai_mutex);

        // 主线程刷新倒计时（安全操作）
        if (playerCount == 1) {
            show_timer_count(3 - current_count, OTHERPLAYER_LEFT_X, OTHERPLAYER_LEFT_Y);
        } else if (playerCount == 2) {
            show_timer_count(3 - current_count, OTHERPLAYER_RIGHT_X, OTHERPLAYER_RIGHT_Y);
        }

        if (wait_over) break;
        usleep(100000);  // 100ms检查一次
    }
}


// 游戏主循环
void gameLoop(Game *game) {

    
    Timer my_timer; 
    timer_init(&my_timer, 1000, on_timer_tick, on_timer_timeout);  // 1秒触发1次
    
    timer_start(&my_timer);
    // 初始化游戏状态
    game->currentPlayer = game->landlordIndex;
    game->passCount = 0; // 初始化跳过计数
    
    // 初始显示背景
    Show_Bmp(BACKGROUND_BMP, 0, 0);
    updateAllPlayerCardCount(game);
    refreshPlayerCards(&game->players[0]);
    showCardCount(game->players[1].cardCount, OTHERPLAYER_LEFT_X , OTHERPLAYER_LEFT_Y);
    showCardCount(game->players[2].cardCount, OTHERPLAYER_RIGHT_X , OTHERPLAYER_RIGHT_Y);
    drawButtons();
    drawLandlordMark(game->landlordIndex);
    game->currentPlayer = game->landlordIndex;
    
    while (!game->gameOver) {
        
        Player *current = &game->players[game->currentPlayer];
        
        // 显示上回合出牌
        displayLastCombo(game);
        usleep(100000);
        

        CardCombo currentCombo = {0};
        bool validPlay = false;
        
        do {
            if (current->isHuman) {
                validPlay = playerPlayCards(current, &currentCombo, &game->lastCombo,game);
                usleep(100000);
            } else {
               
                // ai出牌并刷新每个玩家手牌显示
                //如果为左边玩家
                playerCount = 1;
                if (game->currentPlayer == 1) {
                    timer_start(&my_timer);  // 重置计时器
                     ai_think_delay();
                    timer_stop(&my_timer);
                    computerPlayCards(current, &game->lastCombo, &currentCombo);
                    showCardCount(current->cardCount, OTHERPLAYER_LEFT_X , OTHERPLAYER_LEFT_Y);
                   Show_Partial_Bmp(BACKGROUND_BMP, OTHERPLAYER_LEFT_X + CARD_BACK_WIDTH + 10, OTHERPLAYER_LEFT_Y,
                     80, 30,  // 覆盖数字可能占据的区域
                     OTHERPLAYER_LEFT_X + CARD_BACK_WIDTH + 10, OTHERPLAYER_LEFT_Y);
                }//如果为右边玩家
                else if (game->currentPlayer == 2) {
                    playerCount = 2;
                    // 右边玩家出牌
                    timer_start(&my_timer);  // 重置计时器
                    ai_think_delay();
                    timer_stop(&my_timer);
                    computerPlayCards(current, &game->lastCombo, &currentCombo);
                    showCardCount(current->cardCount, OTHERPLAYER_RIGHT_X , OTHERPLAYER_RIGHT_Y);
                    Show_Partial_Bmp(BACKGROUND_BMP, OTHERPLAYER_RIGHT_X + CARD_BACK_WIDTH + 10, OTHERPLAYER_RIGHT_Y,
                     80, 30,  // 覆盖数字可能占据的区域
                     OTHERPLAYER_RIGHT_X + CARD_BACK_WIDTH + 10, OTHERPLAYER_RIGHT_Y);
                }
                
                validPlay = true;
            }
            
            // 跳过处理
            if (currentCombo.type == PASS) {
                printf("玩家%d选择跳过\n", game->currentPlayer + 1);
                game->passCount++;
            
                break;
            }
            
            // 出牌验证
            if (validPlay) {
                if(game->gameOverpro)
                {
                    break; // 如果游戏结束，跳出循环
                }
                validPlay = canPlayCards(&game->lastCombo, &currentCombo);

                if (!validPlay && current->isHuman) {//如果出牌不合规
                   
                    
                    // 把牌加回玩家手牌
                    for (int i = 0; i < currentCombo.count; i++) {
                        current->cards[current->cardCount++] = currentCombo.cards[i];
                    }
                    qsort(current->cards, current->cardCount, sizeof(Card), compareCards);
                    refreshPlayerCards(current);
                    usleep(100000);
                }
             
            }
        } while (!validPlay);
        
        // 处理跳过
        if (currentCombo.type == PASS) {
            // 轮到下一个玩家
            game->currentPlayer = (game->currentPlayer + 1) % PLAYER_NUM;
            
            // 如果连续两个玩家跳过，清空上一手牌
            if (game->passCount >= 2) {
                memset(&game->lastCombo, 0, sizeof(CardCombo));
                game->passCount = 0;
                Show_Partial_Bmp(BACKGROUND_BMP,OTHERPLAYER_LEFT_X+ MAX_CARD_WIDTH,OTHERPLAYER_LEFT_Y,
                     SCREEN_WIDTH-OTHERPLAYER_LEFT_X-OTHERPLAYER_RIGHT_X, TOP_AREA_HEIGHT,OTHERPLAYER_LEFT_X+ MAX_CARD_WIDTH, OTHERPLAYER_LEFT_Y);
                     

            }
            continue;
        }
        
        // 处理出牌
        if (validPlay && currentCombo.count > 0) {
    game->lastCombo = currentCombo;
    game->lastPlayer = game->currentPlayer;
    game->passCount = 0; // 重置跳过计数

    // 更新显示
    displayLastCombo(game);

    if (current->isHuman) {
        refreshPlayerCards(current);
    }

    // 检查游戏是否结束
    if (checkGameOver(game)||game->gameOverpro==true) {
        return; // 立即退出主循环，防止多次触发
    }
}
        // 轮到下一个玩家
        game->currentPlayer = (game->currentPlayer + 1) % PLAYER_NUM;
        usleep(100000); // 100ms延迟
    }
    // 清理资源
    timer_stop(&my_timer);  // 停止计时器
    timer_destroy(&my_timer);
    pthread_mutex_destroy(&ai_mutex);  // 销毁互斥锁
    printf("程序结束3112\n");
    return ;
}
// 修改初始化函数
void initGame(Game *game) {
    Show_Bmp(BACKGROUND_BMP, 0, 0);
    memset(game, 0, sizeof(Game));
     game->gameOverpro = false;
    game->landlordIndex = -1;
    game->passCount = 0; // 初始化跳过计数
    initDeck(game->deck);
    shuffleDeck(game->deck);
    dealCards(game);
}



void gamepalying()
{
   
    initGame(&game);
    bidLandlord(&game);
    //updateAllPlayerCardCount(&game);
    gameLoop(&game);
}

// 检查触摸点是否在结束域内，决定是否重来
static int isoverTouched(int touch_x, int touch_y) {
    
    if (touch_x >= BUTTON_AGAIN_X && 
        touch_x <= BUTTON_AGAIN_X + BUTTON_AGAIN_WIDTH &&
        touch_y >= BUTTON_AGAIN_Y && 
        touch_y <= BUTTON_AGAIN_HEIGHT+BUTTON_AGAIN_Y) {
        return 1;//重来按键
    }
    
    if (touch_x >= BUTTON_EXIT_X && 
        touch_x <= BUTTON_EXIT_X + BUTTON_AGAIN_WIDTH &&
        touch_y >= BUTTON_EXIT_Y && 
        touch_y <= BUTTON_EXIT_Y + BUTTON_AGAIN_HEIGHT) {
        return 2; // 退出按键
    }
    
    return 0; // 没有按按钮
}

//判断是否点击了开始游戏
static bool istouchopen(int touch_x, int touch_y)
{
    if(touch_x>=BUTTON_OPENGAME_X&&touch_x<=
    BUTTON_OPENGAME_X+BUTTON_OPENGAME_WIDTH&&
    touch_y>=BUTTON_OPENGAME_Y&&
    touch_y<=BUTTON_OPENGAME_Y+BUTTON_OPENGAME_HEIGHT)
    {
    return true;
    }
    else
    {
        return false;
    }
}





void game_over_set()
{
    Point  p_open = {-1,-1};
     Show_Bmp(OPEN_GAME,0,0);

     Swap_Buffers();
    while(!istouchopen(p_open.x,p_open.y))
    {
         p_open = Get_xy();
    }
    gamepalying();
    //如果游戏结束，可已选择在来一把或者退出
    if(game.gameOverpro==false)
    {
    while(1)
    {
        // 显示游戏结束界面
        Swap_Buffers();  // 关键添加：确保界面显示
        Point touch = Get_xy();
        if( isoverTouched(touch.x,touch.y) == 1)
        {
            gamepalying();
        }
        else if(isoverTouched(touch.x,touch.y)== 2)
        {
            break;
        }
    }
    }

   
}

