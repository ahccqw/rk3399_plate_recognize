#ifndef _READ_BMP_H
#define _READ_BMP_H

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>


void read_bmp(int *w, int *h, char *pic, char *name);



#endif
