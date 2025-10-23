#include <stdio.h>  
#include <stdlib.h>  
#include <string.h>  
#include <errno.h>  

// 跨平台兼容头文件处理
#ifdef _WIN32
#include <io.h>
#include <fcntl.h>
#else
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#endif

#define BUFSIZE     1024*4  

static unsigned int crc_table[256];
const static char* program_name = "crc32";

static void usage(void);
static void init_crc_table(void);
static unsigned int crc32(unsigned int crc, unsigned char* buffer, unsigned int size);
static int calc_img_crc(const char* in_file, unsigned int* img_crc);

static void usage(void)
{
    fprintf(stderr, "Usage: %s input_file\n", program_name);
}

static void init_crc_table(void)
{
    unsigned int c;
    unsigned int i, j;

    for (i = 0; i < 256; i++) {
        c = (unsigned int)i;
        for (j = 0; j < 8; j++) {
            if (c & 1)
                c = 0xedb88320L ^ (c >> 1);
            else
                c = c >> 1;
        }
        crc_table[i] = c;
    }
}

static unsigned int crc32(unsigned int crc, unsigned char* buffer, unsigned int size)
{
    unsigned int i;
    for (i = 0; i < size; i++) {
        crc = crc_table[(crc ^ buffer[i]) & 0xff] ^ (crc >> 8);
    }
    return crc;
}

static int calc_img_crc(const char* in_file, unsigned int* img_crc)
{
    int fd;
    ssize_t nread;  // 适配read返回值类型
    unsigned char buf[BUFSIZE];
    unsigned int crc = 0xffffffff;

#ifdef _WIN32
    fd = _open(in_file, _O_RDONLY | _O_BINARY);  // Windows下二进制读取
#else
    fd = open(in_file, O_RDONLY);
#endif
    if (fd < 0) {
        fprintf(stderr, "%d: open %s failed: %s\n", __LINE__, in_file, strerror(errno));
        return -1;
    }

    while ((nread = read(fd, buf, BUFSIZE)) > 0) {
        crc = crc32(crc, buf, (unsigned int)nread);
    }
    *img_crc = crc ^ 0xffffffff;  // 标准CRC32最终异或操作

#ifdef _WIN32
    _close(fd);
#else
    close(fd);
#endif

    if (nread < 0) {
        fprintf(stderr, "%d: read %s failed: %s\n", __LINE__, in_file, strerror(errno));
        return -1;
    }

    return 0;
}

int main(int argc, char** argv)
{
    int ret;
    unsigned int img_crc;
    const char* in_file;

    if (argc != 2) {
        usage();
        exit(EXIT_FAILURE);
    }
    in_file = argv[1];

    init_crc_table();

    ret = calc_img_crc(in_file, &img_crc);
    if (ret < 0) {
        exit(EXIT_FAILURE);
    }

    printf("The CRC32 of %s is: 0x%08X\n", in_file, img_crc);

    return EXIT_SUCCESS;
}