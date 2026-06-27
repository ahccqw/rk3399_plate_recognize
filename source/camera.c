#include <camera.h>
#include <string.h> // ✅ 必须包含，用于 memset

#define CAMERA "/dev/video10"

char *buffer[4];

int camera_init(void)
{
    int fd = open("/dev/video10", O_RDWR);
    if (-1 == fd) {
        perror("open error\r\n");
        return -1;
    }

    // ✅ 修改：去除指定初始化器，改用 memset + 赋值
    struct v4l2_capability cpb;
    memset(&cpb, 0, sizeof(cpb));
    if (-1 == ioctl(fd, VIDIOC_QUERYCAP, &cpb)) {
        perror("VIDIOC_QUERYCAP error\r\n");
        return -1;
    }

    // ✅ 修复Bug：原代码 !cpb.capabilities & XXX 优先级错误
    if (!(cpb.capabilities & V4L2_CAP_VIDEO_CAPTURE)) {
        perror("can't find device_class \r\n");
        return -1;
    }

    // ✅ 修改：去除指定初始化器
    struct v4l2_fmtdesc fmtd;
    memset(&fmtd, 0, sizeof(fmtd));
    fmtd.index = 0;
    fmtd.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    while (-1 != ioctl(fd, VIDIOC_ENUM_FMT, &fmtd)) {
        printf("this is %d format, format: %s ", fmtd.index, fmtd.description);
        fmtd.index++;
    }

    // ✅ 修改：去除嵌套指定初始化器
    struct v4l2_format fmt;
    memset(&fmt, 0, sizeof(fmt));
    fmt.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    fmt.fmt.pix.width = 640;
    fmt.fmt.pix.height = 480;
    fmt.fmt.pix.pixelformat = V4L2_PIX_FMT_YUYV;
    if (-1 == ioctl(fd, VIDIOC_S_FMT, &fmt)) {
        perror("VIDIOC_S_FMT error\r\n");
        return -1;
    }

    // ✅ 修改：去除指定初始化器
    struct v4l2_requestbuffers reb;
    memset(&reb, 0, sizeof(reb));
    reb.count = 4;
    reb.type = V4L2_BUF_TYPE_VIDEO_CAPTURE; // ✅ 修复：原代码误写为 V4L2_CAP_VIDEO_CAPTURE
    reb.memory = V4L2_MEMORY_MMAP;
    if (-1 == ioctl(fd, VIDIOC_REQBUFS, &reb)) {
        perror("VIDIOC_REQBUFS error\r\n");
        return -1;
    }

    return fd;
}

#define LIMIT(nr) (nr > 255 ? 255 : (nr < 0 ? 0 : nr))
void yuv422_to_rgb32(char *in_buf, char *out_buf, int wide, int high)
{
    int Y, Y1, U, V;
    for (int i = 0; i < wide * high / 2; i++) {
        Y  = (unsigned char)*in_buf++;
        U  = (unsigned char)*in_buf++;
        Y1 = (unsigned char)*in_buf++;
        V  = (unsigned char)*in_buf++;
        *out_buf++ = LIMIT(Y + 1.4075 * (V - 128));
        *out_buf++ = LIMIT(Y - 0.3455 * (U - 128) - 0.7169 * (V - 128));
        *out_buf++ = LIMIT(Y + 1.779 * (U - 128));
        *out_buf++ = LIMIT(Y1 + 1.4075 * (V - 128));
        *out_buf++ = LIMIT(Y1 - 0.3455 * (U - 128) - 0.7169 * (V - 128));
        *out_buf++ = LIMIT(Y1 + 1.779 * (U - 128));
    }
}

void camera_start(int fd)
{
    // ✅ 修改：去除指定初始化器
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    for (int i = 0; i < 4; i++) {
        buf.index = i;
        if (-1 == ioctl(fd, VIDIOC_QUERYBUF, &buf)) {
            perror("VIDIOC_QUERYBUF error\r\n");
            return;
        }
        buffer[i] = (char *)mmap(NULL, buf.length, PROT_READ | PROT_WRITE, MAP_SHARED, fd, buf.m.offset);
        if ((char *)-1 == buffer[i]) {
            printf("mmap error \r\n");
            return;
        }
        if (-1 == ioctl(fd, VIDIOC_QBUF, &buf)) {
            perror("VIDIOC_QBUF error\r\n");
            return;
        }
    }

    enum v4l2_buf_type temp = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (-1 == ioctl(fd, VIDIOC_STREAMON, &temp)) {
        perror("VIDIOC_STREAMON error\r\n");
        return;
    }
}

void camera_stop(int fd)
{
    // ✅ 修改：去除指定初始化器
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    for (int i = 0; i < 4; i++) {
        if (-1 == ioctl(fd, VIDIOC_DQBUF, &buf)) {
            perror("VIDIOC_DQBUF error\r\n");
            return;
        }
        if (-1 == munmap(buffer[buf.index], buf.length)) {
            perror("munmap error \r\n");
        }
    }

    enum v4l2_buf_type temp = V4L2_BUF_TYPE_VIDEO_CAPTURE;
    if (-1 == ioctl(fd, VIDIOC_STREAMOFF, &temp)) {
        perror("VIDIOC_STREAMOFF error\r\n");
        return;
    }
}


// 修改：参数从 int i 改为 const char *filename
void camera_photo(int fd, const char *filename)
{
    char photo[640 * 480 * 3];

    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if (-1 == ioctl(fd, VIDIOC_DQBUF, &buf)) {
        perror("VIDIOC_DQBUF error\r\n");
        return;
    }

    yuv422_to_rgb32(buffer[buf.index], photo, 640, 480);
    rgb_to_jpeg(640, 480, photo, (char *)filename);

    if (-1 == ioctl(fd, VIDIOC_QBUF, &buf)) {
        perror("VIDIOC_QBUF error\r\n");
    }
}


// ✅ 保留此处作为 pic 的唯一实际定义（头文件中已改为 extern）
char pic[640 * 480 * 3];

void camera_use(int fd, int x, int y, int *addr)
{
    // ✅ 修改：去除指定初始化器
    struct v4l2_buffer buf;
    memset(&buf, 0, sizeof(buf));
    buf.type = V4L2_BUF_TYPE_VIDEO_CAPTURE;

    if (-1 == ioctl(fd, VIDIOC_DQBUF, &buf)) {
        perror("VIDIOC_DQBUF error\r\n");
        return;
    }

    int offset = 800 * y + x;
    yuv422_to_rgb32(buffer[buf.index], pic, 640, 480);
    for (int i = 0; i < 480; i++) {
        for (int j = 0; j < 640; j++) {
            *(addr + offset + i * 800 + j) =
                pic[(i * 640 + j) * 3 + 0] << 16 |
                pic[(i * 640 + j) * 3 + 1] << 8 |
                pic[(i * 640 + j) * 3 + 2] << 0;
        }
    }

    if (-1 == ioctl(fd, VIDIOC_QBUF, &buf)) {
        perror("VIDIOC_QBUF error\r\n");
        return;
    }
}
