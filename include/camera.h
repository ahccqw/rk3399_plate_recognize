#ifndef _CAMERA_H_
#define _CAMERA_H_

#include <sys/mman.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <linux/videodev2.h>
#include <stdio.h>
#include "rgb_to_jpeg.h"

int camera_init(void);
void camera_use(int fd, int x, int y, int *addr);
void camera_start(int fd);
void camera_stop(int fd);
extern char pic[640*480*3]; 
void camera_photo(int fd, const char *filename);

#endif
