#include <stdio.h>
#include <time.h>
#include <string.h>
#include <pthread.h>

#include "screen.h"
#include "read_bmp.h"
#include "rgb_to_jpeg.h"
#include "camera.h"
#include "image_ocr.h"
#include "my_mysql.h"
#include "my_touch.h"
#include "my_plate_manger.h"

// 【全局变量】：摄像头状态机标志位
volatile int camera_flag = 1; 

// 【全局变量】：跨线程传递触摸按键返回值
volatile int touch_ret = 0; 

// 【全局变量】：屏幕映射地址
int *addr = NULL; 

// 【全局变量】：上次成功识别的时间戳(秒)，用于10秒自动清除
volatile time_t last_recognize_time = 0;

// 【全局变量】：图片浏览相关全局变量
PLATE *plate_head = NULL;       // 图片链表头节点
PLATE *current_pic_node = NULL; // 当前正在浏览的图片节点

// 0 = 车牌识别页面 ， 1 = 菜单页面 ， 2 = 视频预览页面， 3 = 抓拍浏览页面
const char *disp_pic[] = {"home.bmp","menu.bmp","video.bmp","photo.bmp"};

// 线程函数前置声明
void *camera_thread(void *arg);
void *touch_thread(void *arg); 

pthread_t tid_camera, tid_touch;

// 按键坐标配置
/*
*@ 键值1：页面0，车牌识别页面显示 功能：实现抓拍 
*@ 键值2：页面0，车牌识别页面显示 功能：跳转menu页面 

*@ 键值3：页面1，菜单页面显示 功能：跳转视频预览界面
*@ 键值4：页面1，菜单页面显示 功能：跳转车牌识别页面
*@ 键值5：页面1，菜单页面显示 功能：跳转抓拍图片预览页面 

*@ 键值6：页面2，视频预览页面显示 功能：播放 
*@ 键值7：页面2，视频预览页面显示 功能：暂停
*@ 键值8：页面2，视频预览页面显示 功能：返回菜单页面 

*@ 键值9：页面3，图片查看页面显示 功能：上一张
*@ 键值10：页面3，图片查看页面显示 功能：下一张
*@ 键值11：页面3，图片查看页面显示 功能：返回菜单页面 
*/
KEY kk[]={
    {NULL,1,150,970,500,110,0xff,NULL,0},
    {NULL,2,150,1100,500,110,0xffff,NULL,0},

    {NULL,3,108,378,584,144,0xff,NULL,1},
    {NULL,4,108,582,584,144,0xffff,NULL,1},
    {NULL,5,108,786,584,144,0xff,NULL,1},

    {NULL,6,50,352,95,160,0xff,NULL,2},
    {NULL,7,50,556,95,160,0xffff,NULL,2},
    {NULL,8,50,755,95,160,0xff,NULL,2},

    {NULL,9,200,1120,109,70,0xff,NULL,3},
    {NULL,10,345,1120,109,70,0xffff,NULL,3},
    {NULL,11,490,1120,109,70,0xff,NULL,3},
};

int main(int argc,char *argv[])
{

	/*	PLATE *head2 = plate_create_head();
		query_plate(head2);


		return 0;
	*/

	/*
	mysql_init();
	
	   if(argc == 1)
	   {
	   mysql_search(NULL);
	   }
	   else if(argc == 2)
	   {
	   mysql_del(atoi(argv[1]));
	   }
	   else if(argc == 4)
	   {
	   mysql_add(atoi(argv[1]),argv[2],argv[3]);
	   }
	 */

	// 设置北京时间
	setenv("TZ","Asia/Shanghai",1);
	tzset();


	// 1、打开屏幕设备
    int fd = open(screenfile,O_RDWR);
    if(-1 == fd) {
        perror("open screen error\r\n");
        return 0;
    }

    // 2、映射屏幕空间
    addr = (int *)mmap(NULL, 1280*800*4, PROT_WRITE, MAP_SHARED,fd, 0);
    if(addr == (int *)-1) {
        perror("mmap error\r\n");
        return 0;
    }

    // 3、显示首页 + 顶部时间
    screen_bmp_pic(addr, 0, 0, disp_pic[0]);
    show_date_on_page0(addr);

    // 4、初始化摄像头
    int camera_fd = camera_init();

    // 5、创建摄像头状态机线程
    pthread_create(&tid_camera, NULL, camera_thread, (void *)(long)camera_fd);

    // 6、创建触摸检测线程
    KEY *head = key_create_head();
    int kk_count = sizeof(kk) / sizeof(KEY);
    for (int i = 0; i < kk_count; i++) {
        key_create_node(head, &kk[i]);
    }
    pthread_create(&tid_touch, NULL, touch_thread, (void *)head);

	// 7、数据库初始化
    my_mysql_init();

    // 8、 初始化图片链表
    plate_head = plate_create_head();
    if (plate_head != NULL) {
        query_plate(plate_head); // 首次加载 pic 目录下的图片
    }
	
	// 9、主循环：仅负责 UI 交互和触发标志位
    while(1)
    {
        int current_touch = touch_ret;

        if (current_touch != 0) 
        {
            touch_ret = 0; // 消费事件

            // 页面0逻辑
            if (current_page == 0) 
            {
                // 按键2：进入菜单模式
                if (current_touch == 2) 
                {
                    camera_flag = 2; // 关闭摄像头
                    usleep(100000);
                    current_page = 1;       
                    screen_bmp_pic(addr, 0, 0, disp_pic[1]);
                }
                // 按键1：触发抓拍
                else if (current_touch == 1)
                {
                    if (camera_flag == 3) 
                        camera_flag = 4; 
                }
            }
            // 页面1逻辑：菜单页面
            else if (current_page == 1) 
            {
                switch(current_touch)
                {
                    case 3: // 跳转视频预览页面
                        current_page = 2;
                        screen_bmp_pic(addr, 0, 0, disp_pic[2]);
                        break;

                    case 4: // 跳转车牌识别页面
                        current_page = 0;
                        screen_bmp_pic(addr, 0, 0, disp_pic[0]); // 重绘背景
                        show_date_on_page0(addr);                      // 重新显示年月日
                        camera_flag = 1; // 自动开启摄像头
                        break;

                    case 5: // 跳转抓拍浏览页面
                        current_page = 3;
                        screen_bmp_pic(addr, 0, 0, disp_pic[3]);

                        if (plate_head->next == plate_head) {
                            query_plate(plate_head);
                        }
                        
                        current_pic_node = plate_head->next; // 指向第一个节点
                        
                         // 【核心修正】：每次进入都重新扫描，确保包含最新抓拍的照片
                        plate_clear_list(plate_head);   // 1. 先清空旧数据
                        query_plate(plate_head);        // 2. 重新 opendir + readdir 加载最新文件

                        // 指向第一个节点并显示
                        current_pic_node = plate_head->next;

                        if (current_pic_node != plate_head) {
                            char filepath[128] = {0};
                            snprintf(filepath, sizeof(filepath), "%s%s", PIC_FILE, current_pic_node->pic_name);
                            jpeg_decode(addr, 80, 340, filepath);
                        } else {
                            printf("pic文件夹为空，无图片可显示\r\n");
                        }
                        break;

                    default:
                        break;
                }
            }
            // 页面2逻辑：视频预览页面
            else if (current_page == 2) 
            {
                switch(current_touch)
                {
                    // 键值6：播放功能（仅保留框架，不实现）
                    case 6:
                        screen_bmp_pic(addr, 0, 0, disp_pic[2]);
                    // 1. 先确保后台没有残留的 mplayer 进程
                        system("killall mplayer 2>/dev/null"); 
            
                    // 2. 在后台启动 mplayer (& 符号使其不阻塞当前程序)
                    // 注意：请将视频路径替换为实际路径
                        system("mplayer -vo fbdev2 -quiet ../video/plate.mp4 &"); 
                        break;
                        
                    // 键值7：暂停功能（仅保留框架，不实现）
                    case 7:
                        // 向 mplayer 发送 SIGSTOP 信号使其暂停
                        // 如果已经暂停，可以改为 system("killall -SIGCONT mplayer"); 来恢复
                        system("killall -SIGSTOP mplayer 2>/dev/null"); 
                        break;
                        
                    // 键值8：返回菜单页面（核心实现）
                    case 8:
                        // 强制结束所有 mplayer 进程，释放系统资源
                        system("killall mplayer 2>/dev/null"); 

                        current_page = 1;
                        screen_bmp_pic(addr, 0, 0, disp_pic[1]);
                        break;
                        
                    default:
                        break;
                }
            }
            // 页面3逻辑：抓拍浏览页面
                        // 页面3逻辑：抓拍浏览页面
            else if (current_page == 3) 
            {             
                
                /* ========== 原有按键+滑动统一处理逻辑 ========== */
                switch(current_touch)
                {
                    // 键值9 / 右滑：上一张
                    case 9:
                    {
                        if (plate_head->next == plate_head) break;
                        
                        current_pic_node = current_pic_node->prev;
                        if (current_pic_node == plate_head) {
                            current_pic_node = plate_head->prev;
                        }
                        
                        char filepath[128] = {0};
                        snprintf(filepath, sizeof(filepath), "%s%s", PIC_FILE, current_pic_node->pic_name);
                        jpeg_decode(addr, 80, 340, filepath);
                        break;
                    }
                    // 键值10 / 左滑：下一张
                    case 10:
                    {
                        if (plate_head->next == plate_head) break;
                        
                        current_pic_node = current_pic_node->next;
                        if (current_pic_node == plate_head) {
                            current_pic_node = plate_head->next;
                        }
                        
                        char filepath[128] = {0};
                        snprintf(filepath, sizeof(filepath), "%s%s", PIC_FILE, current_pic_node->pic_name);
                        jpeg_decode(addr, 80, 340, filepath);                       
                        break;
                    }  
                    // 键值11：返回菜单页面
                    case 11:
                        current_page = 1;
                        screen_bmp_pic(addr, 0, 0, disp_pic[1]);
                        break;
                        
                    default:
                        break;
                }
            }
        }


        // 【核心】页面0识别结果10秒自动清除逻辑
        if (current_page == 0 && last_recognize_time > 0) 
        {
            time_t now;
            time(&now);
            if ((now - last_recognize_time) >= 5) 
            {
                last_recognize_time = 0; // 重置计时器
                
                
                screen_bmp_pic(addr, 0, 0, disp_pic[0]);
                show_date_on_page0(addr);
            }
        }


        // 自动开启摄像头逻辑
        if (current_page == 0 && camera_flag == 0) 
        {
            camera_flag = 1;
        }


    }
    return 0;
}

void *touch_thread(void *arg)
{
    KEY *head = (KEY *)arg;

    while (1)
    {
        // 1. 原有的按键检测保持不变
        int click_ret = my_touch_click(head);
        if (click_ret != 0) 
        {
            touch_ret = click_ret;
        }

        usleep(20000); // 20ms检测一次
    }
    return NULL;
}

// 【摄像头状态机线程】
void *camera_thread(void *arg)
{
    int camera_fd = (int)(long)arg;
    int i = 0; 

    while(1)
    {
        switch(camera_flag)
        {
            case 1: // 开启摄像头
                camera_start(camera_fd);
                camera_flag = 3; 
                break;
                
            case 2: // 关闭摄像头
                camera_stop(camera_fd);
                camera_flag = 0; 
                break;
                
            case 3: // 实时预览刷新
                // 【核心修改】：双重保险，如果不在页面0，立刻停止预览
                if (current_page != 0) 
                {
                    camera_stop(camera_fd);
                    camera_flag = 0;
                    break; // 跳出 switch，等待下一次循环
                }
                
                // 只有在页面0才刷新画面
                camera_use(camera_fd, 81, 230, addr); 
                break;
                
            case 4: // 执行抓拍及识别
            {
                // 同样，抓拍前也确认一下是否在页面0
                if (current_page != 0) 
                {
                    camera_flag = 0;
                    break;
                }

                //防抖冷却机制，5秒内不重复触发识别，避免同一辆车被连续记录
                time_t current_time;
                time(&current_time);
                if (last_recognize_time > 0 && (current_time - last_recognize_time) < 5) 
                {
                    camera_flag = 3; // 冷却期内直接跳过，恢复预览
                    break;
                }

                //先用临时文件名抓拍
                char temp_file[64] = "pic/temp_capture.jpeg";
                camera_photo(camera_fd, temp_file); 
                
                char plate_num[20] = {0};
                char plate_color[10] = {0};
                int rec_ret = recognize_plate(temp_file, plate_num, plate_color);
                
                if (0 == rec_ret)
                {
                    // 获取时间
                    time_t rawtime;
                    struct tm *timeinfo;
                    char time_tag[32];      // 用于文件名: 20260612_172800
                    char time_display[32];  // 用于屏幕显示: 17:28:00
                    time(&rawtime);
                    timeinfo = localtime(&rawtime);
                    strftime(time_tag, sizeof(time_tag), "%Y%m%d_%H%M%S", timeinfo);
                    strftime(time_display, sizeof(time_display), "%H:%M:%S", timeinfo);
                    
                    // 【新增】统计该车牌在pic目录下的已有记录数
                    int plate_count = 0;
                    DIR *dir_fp = opendir("pic/");
                    if (dir_fp != NULL) {
                        struct dirent *entry;
                        while ((entry = readdir(dir_fp)) != NULL) {
                            // 跳过 . 和 ..
                            if (strcmp(entry->d_name, ".") == 0 || strcmp(entry->d_name, "..") == 0)
                                continue;
                            
                            // 检查文件名是否以 "车牌号_" 开头
                            // 例如: 京A99999_20260612_120237_进场.jpeg
                            char prefix[32] = {0};
                            snprintf(prefix, sizeof(prefix), "%s_", plate_num);
                            
                            if (strncmp(entry->d_name, prefix, strlen(prefix)) == 0) {
                                plate_count++;
                            }
                        }
                        closedir(dir_fp);
                    } else {
                        perror("opendir pic/ failed");
                    }
                    
                    // 【新增】根据奇偶决定入场/出场
                    const char *action_str = (plate_count % 2 == 0) ? "入场" : "出场";
                    
                    // 构造最终文件名
                    char final_filename[128];
                    snprintf(final_filename, sizeof(final_filename), 
                             "pic/%s_%s_%s.jpeg", plate_num, time_tag, action_str);
                    
                    // 重命名临时文件为最终文件名
                    if (rename(temp_file, final_filename) != 0) {
                        perror("rename failed");
                    }
                    
                    // 存入数据库（如需区分进出场，可将action_str也传入）
                    mysql_add_plate(plate_color, plate_num);
                    printf("数据存入数据库, 文件: %s (第%d次)\r\n", final_filename, plate_count + 1);
                    
                    // 在页面0上显示识别结果
                    if (current_page == 0) 
                    {                      
                        screen_string(addr, 280, 780, plate_num, 0x000000, 0, 48);
                       
                        char entry_str[64] = {0};
                        snprintf(entry_str, sizeof(entry_str), "%s时间:%s", action_str, time_display);
                        screen_string(addr, 200, 840, entry_str, 0x000000, 0, 48);

                        time((time_t *)&last_recognize_time);
                    }
                }
                else
                {
                    printf("识别失败\r\n");
                    // 识别失败，删除临时文件
                    remove(temp_file);
                }
                camera_flag = 3; 
                break;
            }
                
            default:
                break;
        }
        usleep(10000); // 10ms状态机休眠10ms
    }
    return NULL;
}
