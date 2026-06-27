#ifndef _MY_PLATE_MANGER_H
#define _MY_PLATE_MANGER_H

#include <stdio.h>
#include <sys/types.h>
#include <dirent.h>
#include "my_plate_manger.h" 
#include <stdlib.h>  // malloc, free
#include <string.h>  // memset, strncpy, strcmp
#include <time.h>    // time_t, time, localtime, strftime


#define PIC_FILE "pic/"

typedef struct plate_pic_info {
    // 指针域
    struct plate_pic_info *next;
    struct plate_pic_info *prev;

    // 数据域
    char pic_name[64];
    char time[30];
} PLATE;

/* 
 * 【修改】函数声明必须与 .c 中的定义完全一致
 * 原声明: void query_plate(void); 
 * 现声明: void query_plate(PLATE *head, char *buf);
 */
void query_plate(PLATE *head);

// 【新增】补充缺失的链表操作函数声明，否则其他文件调用时会报隐式声明警告/错误
PLATE *plate_create_head(void);
void plate_create_node(PLATE *head, PLATE *plate_save);
void plate_clear_list(PLATE *head);


#endif
