#ifndef _RGB_TO_JPEG_H
#define _RGB_TO_JPEG_H

#include <stdio.h>
#include <stdlib.h>
#include "jpeglib.h"
#include "jerror.h"

void rgb_to_jpeg(int width, int hight, char *buf, char *filename);

#endif
