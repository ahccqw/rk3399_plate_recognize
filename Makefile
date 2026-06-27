#获取依赖文件
SRC =$(wildcard source/*.c)
SRC +=main.c

#指定编译器
CCC =g++ -std=c++11 
#CCC =gcc
#CCC =aarch64-linux-gnu-gcc

#指定生存文件夹名
OBJ =-o m

#指定头文件路径
INC = -I include/ \
	  -I include/jpeg \
	  -I include/aip
	  
#指定库路径
LIB_P = -L lib/

#指定库名
LIB = -ljpeg \
	  -lpthread \
	  -lcurl \
	  -lcrypto \
	  -ljsoncpp \
      -lmysqlclient \
	  -lfreetype

all:${SRC}
	${CCC} $^ ${OBJ} ${INC} ${LIB_P} ${LIB}



