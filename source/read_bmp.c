#include "read_bmp.h"

void read_bmp(int *w, int *h, char *pic, char *name)
{
	//1、打开文件
	int fd = open(name,O_RDWR);
	if(-1 == fd)
	{
		perror("open error\r\n");
		return ;
	}

	char base[54];
	//2、读取bmp数据
	if(-1 == read(fd,base,sizeof(base)))
	{
		perror("read error\r\n");
		return ;
	}

	int width = base[18] | base[19] << 8 | base[20] << 16 | base[21] << 24;
	int hight = *((int *)&base[22]);    //将上一步得到的 char * 指针，强行转换为 int * 指针。
	*w = width;
	*h = hight;
	printf("width = %d\r\n",width);
	printf("hight = %d\r\n",hight);

	//width 补为8的倍数
	int row_num = width * 3;    //一行的数据是占8的倍数    空白也占空间 所以空白也需要申请空间
	while(row_num%4)
	{
		row_num++;
	}

	//3、读取需要的颜色数据    申请堆区空间
	char *buf = (char *)malloc(row_num*hight);
	if(-1 == read(fd,buf,row_num*hight))
	{
		perror("read error\r\n");
		return ;
	}

	//4、显示到屏幕
	for(int i=0;i<hight;i++)
	{
		for(int j=0;j<width;j++)
		{
			pic[(i*width+j)*3 + 0] = buf[(hight - 1 - i) * row_num + j * 3 + 2];
			pic[(i*width+j)*3 + 1] = buf[(hight - 1 - i) * row_num + j * 3 + 1];
			pic[(i*width+j)*3 + 2] = buf[(hight - 1 - i) * row_num + j * 3 + 0];
		}
	}

	//释放堆区空间
	free(buf);
	
	//5、关闭bmp文件
	if(-1 == close(fd))
	{
		perror("closer error\r\n");
		return ; 
	}
}

