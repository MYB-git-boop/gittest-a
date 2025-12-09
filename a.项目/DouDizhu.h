#ifndef __DOUDIZHU_H__
#define __DOUDIZHU_H__

#include <stdio.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <stdbool.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <stdio.h>
#include "bmp.h"
#include "lcd.h"

#define PLAYER_NUM 3
#define CARD_NUM 54
#define PLAYER_CARDS 17
#define MAX_CARDS 20
#define CARD_Y 450 //牌的y位置

// 屏幕尺寸
#define SCREEN_WIDTH 1024
#define SCREEN_HEIGHT 600

// 背景图片路径
#define BACKGROUND_BMP "./pic/Doudizhu.bmp"

// 扑克牌结构
typedef struct {
    int suit;   // 花色 0-3: ♠♥♦♣, 4:小王, 5:大王
    int rank;   // 点数 3-15 (3-K,A,2)
    int id;     // 唯一ID
} Card;
//玩家结构
typedef struct {
    Card cards[MAX_CARDS]; // 手牌
    int cardCount;         // 手牌数
    bool isLandlord;       // 是否是地主
    //int score;             // 得分
    bool passed;           // 是否跳过
    bool isHuman;          // 是否是真人玩家
    bool selected[MAX_CARDS]; // 牌是否被选中
    int cardPositions[MAX_CARDS]; // 每张牌的x位置
} Player;

// 牌型定义
typedef enum {
    SINGLE,         // 单张
    PAIR,           // 对子
    THREE,          // 三张
    THREE_WITH_ONE, // 三带一
    THREE_WITH_TWO, // 三带二
    STRAIGHT,       // 顺子
    CONSECUTIVE_PAIRS, // 连对
    AIRPLANE,       // 飞机(无翼)
    AIRPLANE_WITH_SINGLES, // 飞机带单
    AIRPLANE_WITH_PAIRS,   // 飞机带对
    BOMB,           // 炸弹
    FOUR_WITH_TWO,  // 四带二
    FOUR_WITH_TWO_PAIRS,//四带两队
    ROCKET,         // 火箭(王炸)
     PASS,           // 跳过
    INVALID         // 无效牌型
} CardType;

// 出牌组合结构
typedef struct {
    Card cards[MAX_CARDS]; // 组合中的牌
    int count;             // 组合中牌的数量
    CardType type;         // 牌型
    int value;             // 牌型值（用于比较大小）
} CardCombo;


// 游戏状态结构
typedef struct {
    Player players[PLAYER_NUM];  // 三个玩家
    Card deck[CARD_NUM];         // 牌堆
    int landlordIndex;           // 地主索引（0-2）
    int currentPlayer;           // 当前出牌玩家索引
    bool gameOver;               // 游戏是否结束
    bool gameOverpro;             //非正常退出
    CardCombo lastCombo;         // 上一个出牌组合
    int lastPlayer;              // 上一个出牌的玩家索引
    int passCount;               // 连续跳过次数
   
} Game;

// 初始化牌组
void initDeck(Card deck[]);

// 洗牌
void shuffleDeck(Card deck[]);

// 比较函数，用于排序
int compareCards(const void *a, const void *b);

// 发牌
void dealCards(Game *game);

// 电脑玩家叫地主决策
bool computerBidDecision(Player *player);

// 叫地主过程
void bidLandlord(Game *game);

// 打印牌
void printCard(Card card);

// 打印玩家手牌
void printPlayerCards(Player *player);

// 判断牌型
CardType determineCardType(Card cards[], int count);

// 计算牌型的值
int calculateComboValue(CardCombo *combo);

// 玩家出牌
bool playerPlayCards(Player *player, CardCombo *combo,CardCombo *last,Game *game) ;

// 电脑玩家出牌AI
void computerPlayCards(Player *player, CardCombo *last, CardCombo *current);

// 检查游戏是否结束
bool checkGameOver(Game *game);

// 游戏主循环
void gameLoop(Game *game);

// 初始化游戏
void initGame(Game *game) ;

/*
显示Lcd上
*/
void Show_Gam_DouDizhu(Card player_card, int x, int y, bool selected);

// 显示上回合出牌
void displayLastCombo(Game *game);

// 刷新玩家手牌显示
void refreshPlayerCards(Player *player);

// 绘制按钮
void drawButtons();

//游戏进行
void gamepalying();



//正式开始游戏
void game_over_set();

/*比较函数*/
int compareInt(const void *a, const void *b);
bool isValidStraight(Player *player, int start, int len);
void fillCombo(Player *player, CardCombo *combo, int start, int len, CardType type);
bool cardsEqual(Card a, Card b);


#endif