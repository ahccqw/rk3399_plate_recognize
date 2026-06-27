#include "my_touch.h"

//目前所在的页面
int current_page = 0;

/*
*@func: my_touch_slide - 检测触摸屏滑动方向
*@part: null
*@return: 滑动方向状态值（位掩码），0表示无有效滑动或出错
*/
int my_touch_slide(void)
{
	/* ========== 打开触摸设备 ========== */
	int fd = open(TOUCHFILE, O_RDWR);
	if (-1 == fd)
	{ 
		perror("open error\r\n");
		return 0;
	}

	/* 当前触点的实时坐标和追踪ID */
	int x, y, id;
	/* 滑动起点(x0,y0)和终点(x1,y1)坐标 */
	int x0, y0, x1, y1;
	/* flag=1表示尚未记录起点，首次收到SYN_MT_REPORT时记录起点 */
	int flag = 1;
	/* back_flag=1表示手指抬起，用于终止读取循环（退出标志） */
	int back_flag = 0;
	/* 输入事件缓冲区，每次read读取一个完整的input_event */
	struct input_event buf = {0};

	/* ========== 持续读取触摸事件，直到手指抬起 ========== */
	while (1)
	{
		/* 阻塞读取一个输入事件，失败则返回0 */
		if (-1 == read(fd, &buf, sizeof(buf)))
		{
			perror("read error\r\n");
			return 0;
		}
		
		switch (buf.type)
		{
			/* 按键事件：检测触摸按下/抬起 */
			case EV_KEY:
			{
				/* value==0 表示按键抬起（手指离开屏幕） */
				if (buf.value == 0)
				{
					/* 设置退出标志，通知主循环本次滑动结束 */
					back_flag = 1;
				}
				break;
			}

			/* 绝对坐标事件：获取触点位置信息 */
			case EV_ABS:
			{
				switch (buf.code)
				{
					/* 【修复】原代码误写为ABS_MT_TRACKING_ID;（分号），且宏名错误 */
					/* 获取当前触点的追踪ID，用于区分多指 */
					case ABS_MT_TRACKING_ID: id = buf.value; break;
					/* 【修复】原代码误写为ABS_MT_TRACKING_Y，正确宏为ABS_MT_POSITION_Y */
					/* 获取当前触点的Y轴坐标 */
					case ABS_MT_POSITION_Y:  y = buf.value;  break;
					/* 【修复】原代码误写为ABS_MT_TRACKING_X，正确宏为ABS_MT_POSITION_X */
					/* 获取当前触点的X轴坐标 */
					case ABS_MT_POSITION_X:  x = buf.value;  break;
				}
				break;
			}

			/* 同步事件：标记一帧触摸数据的结束 */
			case EV_SYN:
				/* SYN_MT_REPORT表示一个触点的完整数据上报完毕 */
				if (buf.code == SYN_MT_REPORT)
				{
					/* 仅处理第一个触点(id==0)，忽略多指中的其他触点 */
					if (id == 0)
					{
						/* 记录当前坐标作为终点 */
						x1 = x;
						y1 = y;
						/* 首次收到同步事件时，将当前坐标记为滑动起点 */
						if (flag)
						{
							x0 = x1;
							y0 = y1;
							flag = 0; /* 标记起点已记录，后续不再更新起点 */
						}
					}
				}
				break;
		}

		/* 检测到手指抬起，跳出读取循环，进入方向计算 */
		if (back_flag)
		{
			break;
		}
	}

	/* ========== 关闭触摸设备 ========== */
	/* 【修复】原代码写为close，缺少括号和文件描述符参数，应为close(fd) */
	if (-1 == close(fd))
	{
		perror("close touch error\r\n");
		return 0;
	}

	/* ========== 根据起止点坐标差计算滑动方向 ========== */
	int ret = 0;
	/* X轴方向判断：阈值50像素，过滤抖动误触 */
	if (x0 - x1 > 50)
	{
		ret |= R_TO_L;      /* 起点X > 终点X，向右→左滑动 */
	}
	else if (x1 - x0 > 50)
	{
		ret |= L_TO_R;      /* 终点X > 起点X，向左→右滑动 */
	}

	/* Y轴方向判断：阈值50像素，过滤抖动误触 */
	if (y0 - y1 > 50)
	{
		ret |= D_TO_U;      /* 起点Y > 终点Y，向下->上滑动 */
	}
	else if (y1 - y0 > 50)
	{
		ret |= U_TO_D;      /* 终点Y > 起点Y，向上->下滑动 */
	}

	/* 返回组合方向值，若位移均<50像素则ret=0表示无有效滑动 */
	return ret;
}

/*
*@func:create linke_list head
*@part:null
*@return:struct
*/
KEY *key_create_head(void)
{
	KEY *p = (KEY *)malloc(sizeof(KEY));
	if(p)
	{
			memset(p,0,sizeof(KEY));
	}
	return p;
}

/*
*@func:create linke_list node
*@part:
		KEY *head:linke_list head
		KEY *key:save struct addr
*@return:null
*/
void key_create_node(KEY *head,KEY *key)
{
	//创建新节点
	KEY *p = (KEY *)malloc(sizeof(KEY));
	if(p)
	{
		memset(p,0,sizeof(KEY));
	}
	
	//创建链表尾
	KEY *ptr = head;
	while(ptr->next)
	{
		ptr = ptr->next;
	}

	//把新节点添加到尾节点
	ptr->next = p;

	//存储内容
	p->value = key->value;
	p->x = key->x;
	p->y = key->y;
	p->wide = key->wide;
	p->heigh = key->heigh;
	p->color = key->color;
	p->filename = key->filename;
	p->key_page = key->key_page;
}

/*
*@func:display key
*@part:
		KEY *head:linke_list head
		int *addr:screen mapping addr
*@return:null
*/
void display_key(KEY *head, int *addr)
{
	KEY *ptr = head;
	int off=0;

	while(ptr)
	{
		if(current_page == ptr->key_page)
		{
			
			if(ptr->filename)
			{
				//按键区域显示图片
				jpeg_decode(addr, ptr->x, ptr->y, ptr->filename);
			}else
			{
				off = ptr->y * 800 + ptr->x;
				//按键显示颜色
				for(int i=0;i<ptr->heigh;i++)
				{
					for(int j=0;j<ptr->wide;j++)
					{
					 	*(addr + off + i*800 +j) = ptr->color;
					}
				}
			}
		}
		ptr = ptr->next;
	}
}

/*
*@func:click_control
*@part:
		KEY *head:linke_list head
*@return:err_num
*/
int my_touch_click(KEY *head)
{
	int fd = open(TOUCHFILE, O_RDWR);
	if (-1 == fd)
	{ 
		perror("open error\r\n");
		return 0;
	}

	int x, y, id;	
	int x0, y0, x1, y1;
	int flag = 1;
	int back_flag = 0;
	struct input_event buf = {0};

	while (1)
	{
		if (-1 == read(fd, &buf, sizeof(buf)))
		{
			perror("read error\r\n");
			return 0;
		}
		
		switch (buf.type)
		{
			case EV_KEY:
			{
				if (buf.value == 0)
				{
					back_flag = 1;
				}
				break;
			}

			case EV_ABS:
			{
				switch (buf.code)
				{
					case ABS_MT_TRACKING_ID: id = buf.value; break;
					case ABS_MT_POSITION_Y:  y = buf.value;  break;
					case ABS_MT_POSITION_X:  x = buf.value;  break;
				}
				break;
			}

			case EV_SYN:
				if (buf.code == SYN_MT_REPORT)
				{
					if (id == 0)
					{
						x1 = x;
						y1 = y;
						if (flag)
						{
							x0 = x1;
							y0 = y1;
							flag = 0; 
						}
					}
				}
				break;
		}

		if (back_flag)
		{
			break;
		}
	}

	if (-1 == close(fd))
	{
		perror("close touch error\r\n");
		return 0;
	}

	//根据按下的位置返回按键的键值
	KEY *ptr = head->next;
	while(ptr)
	{
		if(current_page == ptr->key_page)
		{
			if(x0 >= ptr->x && x0 < ptr->x + ptr->wide)
			{
				if(y0 >= ptr->y && y0 < ptr->y + ptr->heigh)
				{
					return ptr->value;
				}
			}
		}
		ptr = ptr->next;
	}
	
	return 0;
}

