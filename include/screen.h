#ifndef _SCREEN_H
#define _SCREEN_H

#include "my_font.h"
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include "jpeglib.h"
#include "jerror.h"
#include <string.h>
#include <time.h>

/* ========== 颜色定义 (RGB888 格式，无透明度) ========== */
#define COLOR_RED       0xFF0000
#define COLOR_GREEN     0x00FF00
#define COLOR_BLUE      0x0000FF
#define COLOR_WHITE     0xFFFFFF
#define COLOR_BLACK     0x000000
#define COLOR_CORAL     0xFF7F50
#define COLOR_SKYBLUE   0x87CEEB
#define COLOR_LAVENDER  0xE6E6FA
#define COLOR_MINTGREEN 0x98FB98

#define screenfile "/dev/fb0"
#define screen_width  800
#define screen_height 1280
#define screen_pix    4

/* ========== 函数声明 ========== */
// ✅ 统一使用 int * 接收主函数映射好的显存地址
int  lcd_screen_map(int *video_mem);
void disp_pixel(int *video_mem, int x, int y, unsigned int color);
void screen_char(int *video_mem, int x, int y, char *ch_ptr, int color, int bg_color, int size);
void lcd_screen(void); // ✅ 此函数内部自行打开/关闭设备，无需传参
// 将 char *eng 改为 const char *eng
void screen_string(int *video_mem, int x, int y, const char *eng, int color, int bg_color, int size);
void screen_bmp_pic(int *video_mem, int x, int y, const char *name);
void screen_bmp_pic_custom(int *video_mem, int x, int y, char *name);
void jpeg_decode(int *video_mem, int x, int y, char *filename);
void screen_fill_rect(int *video_mem, int x, int y, int width, int height, unsigned int color);
void screen_fill_rect(int *video_mem, int x, int y, int width, int height, unsigned int color);
void show_date_on_page0(int *addr);
#endif
