#ifndef _MY_TOUCH_
#define _MY_TOUCH_

#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <linux/input.h>
#include <stdlib.h>
#include "screen.h"


/* 触摸设备节点路径 */
#define TOUCHFILE "/dev/input/event1"

/* 滑动方向宏定义，使用位掩码支持组合方向 */
#define L_TO_R   1   /* 左→右 */
#define R_TO_L   2   /* 右→左 */
#define U_TO_D   4   /* 上→下 */
#define D_TO_U   8   /* 下→上 */
/* 以下为组合方向（对角线），由基本方向按位或得到 */
#define LU_TO_RL 5   /* 左上→右下 (L_TO_R | U_TO_D) */
#define LD_TO_RU 9   /* 左下→右上 (L_TO_R | D_TO_U) */
#define RU_TO_LD 6   /* 右上→左下 (R_TO_L | U_TO_D) */
#define RD_TO_LU 10  /* 右下→左上 (R_TO_L | D_TO_U) */

//按键链表结构体
typedef struct key_info{
	//指针域
	struct key_info *next;

	//数据域
	int value;//键值
	int x;//按键位置
	int y;
	int wide;//按键尺寸
	int heigh;
	int color;//按键颜色、图片二选一
	char *filename;//按键图片
	int key_page;//按键所在的页面
}KEY;

//目前所在的页面
extern int current_page;

int my_touch_slide(void);
KEY *key_create_head(void);
void key_create_node(KEY *head,KEY *key);
void display_key(KEY *head, int *addr);
int my_touch_click(KEY *head);

#endif


