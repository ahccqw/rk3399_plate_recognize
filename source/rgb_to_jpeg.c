#include "rgb_to_jpeg.h"

void rgb_to_jpeg(int width, int hight, char *buf, char *filename)
{
    struct jpeg_compress_struct cinfo;
    struct jpeg_error_mgr jerr;
    cinfo.err = jpeg_std_error(&jerr);
    jpeg_create_compress(&cinfo);

    FILE *outfile;
    if ((outfile = fopen(filename, "wb")) == NULL) {
        fprintf(stderr, "can't open %s\n", filename);
        exit(1);
    }
    jpeg_stdio_dest(&cinfo, outfile);

    cinfo.image_width = width;
    cinfo.image_height = hight;
    cinfo.input_components = 3;
    cinfo.in_color_space = JCS_RGB;

    jpeg_set_defaults(&cinfo);
    cinfo.scale_num = 1;
    cinfo.scale_denom = 1;

    jpeg_start_compress(&cinfo, TRUE);
    printf("输出图片宽 = %d\r\n", cinfo.jpeg_width);
    printf("输出图片高 = %d\r\n", cinfo.jpeg_height);

    JSAMPROW row_pointer[1];
    int row_stride = width * 3;

    while (cinfo.next_scanline < cinfo.image_height) {
        // ✅ 修改：g++ 不允许 char* 隐式转为 unsigned char*(JSAMPROW)
        row_pointer[0] = (JSAMPROW)&buf[cinfo.next_scanline * row_stride];
        jpeg_write_scanlines(&cinfo, row_pointer, 1);
    }

    jpeg_finish_compress(&cinfo);
    fclose(outfile);
    jpeg_destroy_compress(&cinfo);
}
