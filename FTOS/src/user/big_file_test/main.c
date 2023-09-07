#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

//#include<time.h>

int main(int argc, char *argv[]) {
    printf("\nThis tests the third heurstic of the Fast File System.\n");
    printf("To test this heuristic, this test creates a file and writes a lot of repetitive\n"\
    "text to it. We can then call fbgstat() to see which block groups each of its\n"\
    "data blocks are in. This test should show chunking of size NDIRECT, when possible,"\
    "which is 12.\n\n");
    
    if (argc > 1) {
        fprintf(stderr, "Usage: open_test\n");
        exit(1);
    }

    const char *filename = "testbigfile.txt";
    int dirfd = -100; // 设置dirfd为-100

    int flags = O_CREAT | O_WRONLY; // 打开文件时使用O_CREAT标志来创建文件
    mode_t mode = 0644; // 权限模式，rw-r--r--

    // 使用openat来在指定目录下创建或打开文件
    int fd = openat(dirfd, filename, flags, mode);
    if (fd < 0) {
        perror("Failed to open or create file");
        exit(EXIT_FAILURE);
    }

    printf("Opened or created file: %s\n", filename);

    int length = 15000; // 字符串的长度
    char message[length + 1]; // 为字符串分配内存，加1是为了存储字符串结束符 '\0'

    // 使用 memset 函数将字符串初始化为 'i' 字符
    memset(message, 'i', length);
    message[length] = '\0'; // 手动添加字符串结束符

    //const char *message = "Hello World!\n";
    size_t message_len = strlen(message);

    //int start_time = time(NULL);

    // 使用write函数向文件中写入数据
    ssize_t bytes_written = write(fd, message, message_len);
    
    //int end_time = time(NULL);

    if (bytes_written < 0) {
        perror("Failed to write to file");
        close(fd);
        exit(EXIT_FAILURE);
    } else {
        printf("Wrote %zd bytes to the file.\n", bytes_written);
    }
    //printf("total time used = %d\n",end_time - start_time);

    close(fd); // 关闭文件描述符

    exit(0);
}

