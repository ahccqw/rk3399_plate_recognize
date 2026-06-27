#include "screen.h"

const char *chn_str = "京津沪渝冀晋蒙辽吉黑苏浙皖闽赣鲁豫鄂湘粤桂琼川贵云藏陕甘青宁新警学使领港澳挂试超临电出入场时间";

int lcd_screen_map(int *video_mem)
{
    int fd = open(screenfile, O_RDWR);
    if (-1 == fd) {
        perror("open_error\r\n");
        return -1;
    }

    // ✅ 检查主函数传入的映射地址是否有效
    if (video_mem == NULL) {
        printf("video_mem is NULL, please mmap first!\n");
        close(fd);
        return -1;
    }

    unsigned int color[4] = {0xff, 0xff00, 0xff0000, 0xf0f0f0};
    for (int j = 0; j < 1280; j++) {
        for (int i = 0; i < 800; i++) {
            // ✅ 修复Bug：原代码 color[4] 越界，改为循环取色
            video_mem[j * 800 + i] = color[j % 4];
        }
    }

    if (-1 == close(fd)) {
        return -1;
    }
    return 0;
}

void disp_pixel(int *video_mem, int x, int y, unsigned int color)
{
    if (x < 0 || x >= screen_width || y < 0 || y >= screen_height || video_mem == NULL) {
        return;
    }
    video_mem[y * screen_width + x] = color;
}

// ✅ 修改：参数统一为 int *video_mem
void jpeg_decode(int *video_mem, int x, int y, char *filename)
{
    struct jpeg_decompress_struct cinfo;
    struct jpeg_error_mgr jerr;
    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_decompress(&cinfo);

    FILE *infile;
    if ((infile = fopen(filename, "rb")) == NULL) {
        fprintf(stderr, "can't open %s\n", filename);
        exit(1);
    }
    jpeg_stdio_src(&cinfo, infile);

    jpeg_read_header(&cinfo, TRUE);
    printf("原图片宽 = %d\r\n", cinfo.image_width);
    printf("原图片高 = %d\r\n", cinfo.image_height);

    cinfo.scale_num = 1;
    cinfo.scale_denom = 1;

    jpeg_start_decompress(&cinfo);
    printf("输出图片宽 = %d\r\n", cinfo.output_width);
    printf("输出图片高 = %d\r\n", cinfo.output_height);

    int offset = y * 800 + x;
    unsigned char *buf = (unsigned char *)malloc(cinfo.output_width * 3);
    while (cinfo.output_scanline < cinfo.output_height) {
        jpeg_read_scanlines(&cinfo, &buf, 1);
        for (int i = 0; i < cinfo.output_width; i++) {
            *(video_mem + offset + cinfo.output_scanline * 800 + i) =
                buf[3 * i + 0] << 16 | buf[3 * i + 1] << 8 | buf[3 * i + 2];
        }
    }

    jpeg_finish_decompress(&cinfo);
    fclose(infile);
    free(buf);
    jpeg_destroy_decompress(&cinfo);
}


// ✅ 注意：第三个参数是指针 const char *ch_ptr
void screen_char(int *video_mem, int x, int y, const char *ch_ptr, int color, int bg_color, int size)
{
    if (video_mem == NULL || ch_ptr == NULL) return;

    int row, col;
    int bytes_pix_row;
    int font_width, font_height;
    char *ptr = NULL;
    
    // ✅ 修复点：从指针中取出首字节，赋值给局部变量 ch
    unsigned char ch = (unsigned char)*ch_ptr; 

    // 判断是否为中文字符 (UTF-8 编码下，中文字符首字节大于 0x80)
    if (ch > 0x80) { 
        // ====== 中文字符处理 ======
        if (size == 48) {
            font_width = 48;
            font_height = 48;
            bytes_pix_row = font_width / 8; // 48位宽刚好 6 个字节
            
            // 在字符串中查找当前汉字的索引
            const char *p = chn_str;
            int index = -1;
            int count = 0;
            while (*p != '\0') {
                // ✅ 修复段错误：先检查当前字符串剩余长度是否 >= 3，再执行 memcmp
                // 防止在字符串末尾读取越界
                if (strlen(ch_ptr) >= 3 && memcmp(p, ch_ptr, 3) == 0) { 
                    index = count;
                    break;
                }
                p += 3; // UTF-8 汉字占3个字节，指针跳过
                count++;
            }
            
            // 如果找到了该汉字，则获取字模指针
            if (index != -1) {
                ptr = (char *)&chn_48[index * font_height * bytes_pix_row];
            } else {
                return; // 没找到该汉字，直接返回
            }
        } else {
            return; // 暂不支持其他尺寸的中文
        }
    } 
    // ====== 英文字符处理 ======
    else { 
        int n = ch - ' ';
        if (size == 24) {
            font_width = 12;
            font_height = 24;
            bytes_pix_row = (font_width + 7) / 8;
            ptr = (char *)&eng_24[n * font_height * bytes_pix_row];
        } else if (size == 32) {
            font_width = 16;
            font_height = 32;
            bytes_pix_row = (font_width + 7) / 8;
            ptr = (char *)&eng_32[n * font_height * bytes_pix_row];
        } else if (size == 48) {
            font_width = 24;
            font_height = 48;
            bytes_pix_row = (font_width + 7) / 8;
            ptr = (char *)&eng_48[n * font_height * bytes_pix_row];
        } else {
            return;
        }
    }

    // 统一的像素绘制逻辑
    for (row = 0; row < font_height; row++) {
        for (int i = 0; i < bytes_pix_row; i++) {
            unsigned char byte_data = ptr[row * bytes_pix_row + i];
            int bit_pix = 8;
            if (i == bytes_pix_row - 1) {
                bit_pix = font_width - i * 8;
            }
            for (col = 0; col < bit_pix; col++) {
                if (byte_data & (0x80 >> col)) {
                    disp_pixel(video_mem, x + i * 8 + col, y + row, color);
                }
            }
        }
    }
}




void screen_string(int *video_mem, int x, int y, const char *eng, int color, int bg_color, int size)
{
    while (*eng != '\0') {
        unsigned char ch = (unsigned char)*eng;
        
        // 判断 UTF-8 字符长度
        int char_len = 1;
        if (ch >= 0xC0 && ch < 0xE0) {
            char_len = 2; 
        } else if (ch >= 0xE0 && ch < 0xF0) {
            char_len = 3; // 三字节字符 (常见中文)
        } else if (ch >= 0xF0) {
            char_len = 4; 
        }

        // ✅ 修改点：直接传递当前的字符串指针 eng，而不是 *eng
        screen_char(video_mem, x, y, eng, color, bg_color, size);

        // 根据字符长度和字体大小，计算下一个字符的 X 轴坐标
        if (char_len == 1) {
            // 英文字符：宽度通常是 size 的一半
            x += size / 2; 
        } else {
            // 中文字符：宽度通常等于 size
            x += size; 
        }

        // 指针向后移动对应的字节数
        eng += char_len; 
    }
}

/*
void screen_char(int *video_mem, int x, int y, char ch, int color, int bg_color, int size)
{
    if (video_mem == NULL) return;

    int row, col;
    int bytes_pix_row;
    int font_width, font_height;
    char *ptr = NULL;
    int n = ch - ' ';

    if (size == 24) {
        font_width = 12;
        font_height = 24;
        bytes_pix_row = (font_width + 7) / 8;
        // ✅ 修改：g++ 不允许 unsigned char* 隐式转为 char*
        ptr = (char *)&eng_24[n * font_height * bytes_pix_row];
    } else if (size == 32) {
        font_width = 16;
        font_height = 32;
        bytes_pix_row = (font_width + 7) / 8;
        // ✅ 修改：同上
        ptr = (char *)&eng_32[n * font_height * bytes_pix_row];
    } else if (size == 48) {
        font_width = 24;      // 48号字体宽度通常为24
        font_height = 48;     // 高度为48
        bytes_pix_row = (font_width + 7) / 8; // 24位宽需要 3 个字节
        ptr = (char *)&eng_48[n * font_height * bytes_pix_row];
    }else 
	{
        return;
    }

    for (row = 0; row < font_height; row++) {
        for (int i = 0; i < bytes_pix_row; i++) {
            unsigned char byte_data = ptr[row * bytes_pix_row + i];
            int bit_pix = 8;
            if (i == bytes_pix_row - 1) {
                bit_pix = font_width - i * 8;
            }
            for (col = 0; col < bit_pix; col++) {
                if (byte_data & (0x80 >> col)) {
                    disp_pixel(video_mem, x + i * 8 + col, y + row, color);
                }
            }
        }
    }
}

void screen_string(int *video_mem, int x, int y, char *eng, int color, int bg_color, int size)
{
    while (*eng != '\0') {
        screen_char(video_mem, x, y, *eng, color, bg_color, size);
        x += size / 2;
        eng++;
    }
}
*/


void screen_bmp_pic(int *video_mem, int x, int y, const char *name)
{
    int fd = open(name, O_RDWR);
    if (-1 == fd) { perror("open error\r\n"); return; }

    char base[54];
    if (-1 == read(fd, base, sizeof(base))) { perror("read error\r\n"); return; }

    int width = base[18] | base[19] << 8 | base[20] << 16 | base[21] << 24;
    int hight = *((int *)&base[22]);
    printf("width = %d", width);
    printf("hight = %d", hight);

    int row_num = width * 3;
    while (row_num % 4) row_num++;

    char *buf = (char *)malloc(row_num * hight);
    if (-1 == read(fd, buf, row_num * hight)) { perror("read error\r\n"); return; }

    for (int i = 0; i < 1280; i++) {
        for (int j = 0; j < 800; j++) {
            if ((i >= y && i < y + hight) && (j >= x && j <= x + width)) {
                video_mem[i * 800 + j] =
                    buf[(hight - 1 - (i - y)) * row_num + (j - x) * 3 + 0] << 0 |
                    buf[(hight - 1 - (i - y)) * row_num + (j - x) * 3 + 1] << 8 |
                    buf[(hight - 1 - (i - y)) * row_num + (j - x) * 3 + 2] << 16;
            }
        }
    }
    free(buf);
    if (-1 == close(fd)) { perror("closer error\r\n"); return; }
}

void screen_bmp_pic_custom(int *video_mem, int x, int y, char *name)
{
    int fd = open(name, O_RDWR);
    if (-1 == fd) { perror("open error\r\n"); return; }

    char base[54];
    if (-1 == read(fd, base, sizeof(base))) { perror("read error\r\n"); return; }

    int width = base[18] | base[19] << 8 | base[20] << 16 | base[21] << 24;
    int hight = *((int *)&base[22]);
    printf("width = %d", width);
    printf("hight = %d", hight);

    int row_num = width * 3;
    while (row_num % 4) row_num++;

    char *buf = (char *)malloc(row_num * hight);
    if (-1 == read(fd, buf, row_num * hight)) { perror("read error\r\n"); return; }

    int offset = y * 800 + x;
    for (int i = 0; i < hight; i++) {
        for (int j = 0; j < width; j++) {
            video_mem[i * 800 + j + offset] =
                buf[(hight - 1 - i) * row_num + j * 3 + 0] << 0 |
                buf[(hight - 1 - i) * row_num + j * 3 + 1] << 8 |
                buf[(hight - 1 - i) * row_num + j * 3 + 2] << 16;
        }
    }
    free(buf);
    if (-1 == close(fd)) { perror("closer error\r\n"); return; }
}

void lcd_screen(void)
{
    int fd = open(screenfile, O_RDWR);
    if (-1 == fd) { perror("open_error\r\n"); return; }

    unsigned int color_coral      = 0xff7f50;
    unsigned int color_sky_blue   = 0x87ceeb;
    unsigned int color_lavender   = 0xe6e6fa;
    unsigned int color_mint_green = 0x98fb98;

    for (int j = 0; j < 1280; j++) {
        for (int i = 0; i < 200; i++) write(fd, &color_coral, 4);
        for (int k = 0; k < 200; k++) write(fd, &color_sky_blue, 4);
        for (int l = 0; l < 200; l++) write(fd, &color_lavender, 4);
        for (int m = 0; m < 200; m++) write(fd, &color_mint_green, 4);
    }
    if (-1 == close(fd)) return;
}

void screen_fill_rect(int *video_mem, int x, int y, int width, int height, unsigned int color)
{
    if (video_mem == NULL) return;

    // 遍历指定区域并填充颜色
    for (int j = y; j < y + height; j++) {
        for (int i = x; i < x + width; i++) {
            // 防止越界（假设屏幕宽800，高1280）
            if (i >= 0 && i < 800 && j >= 0 && j < 1280) {
                video_mem[j * 800 + i] = color;
            }
        }
    }
}

// ========== 辅助函数：在页面0顶部显示年月日 ==========
void show_date_on_page0(int *addr)
{
    time_t rawtime;
    struct tm *timeinfo;
    char date_str[32];
    time(&rawtime);
    timeinfo = localtime(&rawtime);
    strftime(date_str, sizeof(date_str), "%Y-%m-%d", timeinfo);
    // 顶部显示年月日（一次性，不刷新）
    screen_string(addr, 260, 100, date_str, 0x000000, 0, 48);
}
