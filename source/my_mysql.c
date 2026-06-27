#include "my_mysql.h"



MYSQL *sql;
/*
函数功能：初始化连接数据库
函数参数：None
返回值：None
*/
void my_mysql_init(void)
{
	sql = mysql_init(sql);
	if(NULL == sql)
	{
		printf("mysql_init error");
		return ;
	}
	
	if(NULL == mysql_real_connect(sql, host, user, pwd, db, port, NULL, 0))
	{
		printf("connect error %s \r\n",mysql_error(sql));
		return ;
	}

	if(mysql_set_character_set(sql, "utf8"))
	{
		printf("set_character error %s \r\n",mysql_error(sql));
		return ;
	}
}

/*
函数功能：数据库增加数据
函数参数：编号，名字，性别
返回值：None
*/
void mysql_add(int num, char *name, char *sex)
{
	char temp[200];
	sprintf(temp,"insert into %s values(%d,\"%s\",\"%s\")",table,num,name,sex);

	if(mysql_query(sql,temp))
	{
		printf("add error %s \r\n",mysql_error(sql));
		return ;
	}
}

/*
函数功能：数据库增加数据
函数参数：车牌
返回值：None
*/
void mysql_add_plate(const char* color, const char* plate_num) {
    char temp[256];
    // 拼接 SQL 插入语句
    sprintf(temp, "INSERT INTO plate_num (color, plate_num) VALUES ('%s', '%s')", color, plate_num);
    
    // 执行 SQL 语句
    if (mysql_query(sql, temp)) {
        printf("数据插入失败: %s\n", mysql_error(sql));
        return ;
    } else {
        printf("数据插入成功！\n");
        return ;
    }
}

/*
函数功能：数据库删除数据
函数参数：根据编号删除对应的数据
返回值：None
*/
void mysql_del(int num)
{
	char temp[200];
	sprintf(temp,"delete from %s where num=%d",table,num);

	if(mysql_query(sql,temp))
	{
		printf("delete error %s \r\n",mysql_error(sql));
		return ;
	}	
}


/*
函数功能：数据库查询数据
函数参数：根据名字查询对应的数据
返回值：None
*/
void mysql_search(char *name)
{
	char temp[200];

	if(name)
	{
		sprintf(temp,"select *from %s where name = \"%s\"",table,name);
	}
	else
	{
		sprintf(temp,"select *from %s",table);
	}

	if(mysql_query(sql,temp))
	{
		printf("select error %s \r\n",mysql_error(sql));
		return ;
	}

    MYSQL_RES *res;
	res = mysql_store_result(sql);
	if(NULL == res)
	{
		printf("mysql_result error %s \r\n",mysql_error(sql));
		return ;	
	}

	MYSQL_ROW ptr;
	long number = mysql_num_rows(res);
	for(int i=0;i < number;i++)
	{
		ptr = mysql_fetch_row(res);
		printf("%s\t%s\t%s\r\n",ptr[0],ptr[1],ptr[2]);
	}
}
