#ifndef _MY_MYSQL_H
#define _MY_MYSQL_H

#include <stdio.h>
#include <string.h>
#include <mysql/mysql.h>


#define host  "192.168.10.91"
#define user  "ahccqw"
#define pwd   "123"
#define db    "wzq"
#define port   3306
#define table "plate_num"

void my_mysql_init(void);
void mysql_add(int num, char *name, char *sex);
void mysql_del(int num);
void mysql_search(char *name);
void mysql_add_plate(const char* color, const char* plate_num);

#endif
