#include "my_plate_manger.h" 

/*
*@funt:save plate info && save plate time
*@part:ptr headd,get info addr
*@return:null
*/
void query_plate(PLATE *head)
{
	//打开信息
	DIR *fp = opendir(PIC_FILE);
	if(NULL == fp)
	{
		perror("query_plate opendir err\r\n");
		return ;
	}

	//读取文件夹信息结构体
	struct dirent *ret;
	//时间结构体
	time_t current_time;
	char time_str[30];

	//读取信息
	while((ret = readdir(fp)) != NULL)
	{
		if(strcmp(ret->d_name, ".") == 0 || strcmp(ret->d_name,"..") == 0)
		{
			continue;
		}

		//获取当前系统时间并格式化
		time(&current_time);
		strftime(time_str, sizeof(time_str), "%Y-%m-%d %H:%M:%S", localtime(&current_time));
		printf("Found pit: %s | Time: %s \r\n", ret->d_name, time_str);

		//构造临时节点数据并插入链表
		PLATE tmp_node = {0};
		strncpy(tmp_node.pic_name, ret->d_name, sizeof(tmp_node.pic_name) - 1);
        strncpy(tmp_node.time, time_str, sizeof(tmp_node.time) - 1);

        plate_create_node(head, &tmp_node);


	}
	
	
	//关闭目录文件
	if(-1 == closedir(fp))
	{
		perror("close dir error\r\n");
		return ;
	}
}

/*
*@funt:create link_list head
*@param:null
*@return:struct
*/
PLATE *plate_create_head(void)
{
	PLATE *head = (PLATE *)malloc(sizeof(PLATE));
	if(NULL == head)
	{
		perror("plate_create_head malloc failed");
        return NULL;
	}

	memset(head,0,sizeof(PLATE));
	// 核心：头节点自环,方便后续查找
	head->next = head;
	head->prev = head;

	return head;
}

/*
*@funt:create link_list node
*@part:PLATE *head：link_list head
	   PLATE *plate_save：save info struct addr
*@return:null
*/
void plate_create_node(PLATE *head, PLATE *plate_save)
{
	PLATE *new_node = (PLATE *)malloc(sizeof(PLATE));
	if(NULL == new_node)
	{
		perror("plate_create_node malloc failed");
        return ;
	}

	//复制内容
    strncpy(new_node->pic_name, plate_save->pic_name, sizeof(new_node->pic_name) - 1);
    strncpy(new_node->time, plate_save->time, sizeof(new_node->time) - 1);

	//指向尾节点
	PLATE *tail = head->prev;
	//改变指向
	new_node->next = head;
	new_node->prev = tail;
	tail->next = new_node;
	head->prev = new_node;
}


/*
 * @brief: 清空链表中所有数据节点（保留头节点自环）
 * @param: head - 链表头指针
 */
void plate_clear_list(PLATE *head)
{
    if (head == NULL) return;

    PLATE *current = head->next;
    while (current != head)
    {
        PLATE *to_free = current;
        current = current->next;
        free(to_free);
    }

    // 恢复头节点自环
    head->next = head;
    head->prev = head;
}
