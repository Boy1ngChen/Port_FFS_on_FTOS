#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <fs/defines.h>

static char *fmtname(char *path) {
    static char buf[FILE_NAME_MAX_LENGTH + 1];
    char *p;

    // Find first character after last slash.
    for (p = path + strlen(path); p >= path && *p != '/'; p--)
        ;
    p++;

    // Return blank-padded name.
    if (strlen(p) >= FILE_NAME_MAX_LENGTH)
        return p;
    memmove(buf, p, strlen(p));
    memset(buf + strlen(p), ' ', FILE_NAME_MAX_LENGTH - strlen(p));
    buf[FILE_NAME_MAX_LENGTH] = '\0';
    return buf;
}

static const char *fmttype(mode_t mode) {
    if (S_ISDIR(mode))
        return "DIR ";
    if (S_ISREG(mode))
        return "FILE";
    if (S_ISCHR(mode))
        return "DEV ";
    return "UNK ";
}

static void ls(char *path) {
    char buf[512], *p;
    int fd;
    struct dirent de;
    struct stat st;

    if ((fd = open(path, O_RDONLY)) < 0) {
        fprintf(stderr, "ls: cannot open %s\n", path);
        return;
    }

    if (fstat(fd, &st) < 0) {
        fprintf(stderr, "ls: cannot stat %s\n", path);
        close(fd);
        return;
    }

    if (!S_ISDIR(st.st_mode)) {
        printf("%s %s %4lu %ld\n", fmtname(path), fmttype(st.st_mode), (unsigned long)st.st_ino,
               (long)st.st_size);
        close(fd);
        return;
    }

    if (strlen(path) + 1 + FILE_NAME_MAX_LENGTH + 1 > sizeof(buf)) {
        fprintf(stderr, "ls: path too long\n");
        close(fd);
        return;
    }

    strcpy(buf, path);
    p = buf + strlen(buf);
    *p++ = '/';
    while (read(fd, &de, sizeof(de)) == sizeof(de)) {
        if (de.inode_no == 0)
            continue;
        memmove(p, de.name, FILE_NAME_MAX_LENGTH);
        p[FILE_NAME_MAX_LENGTH] = '\0';
        if (stat(buf, &st) < 0) {
            fprintf(stderr, "ls: cannot stat %s\n", buf);
            continue;
        }
        printf("%s %s %4lu %ld\n", fmtname(buf), fmttype(st.st_mode), (unsigned long)st.st_ino,
               (long)st.st_size);
    }
    close(fd);
}

int main(int argc, char *argv[]) {
    if (argc < 2) {
        ls(".");
        exit(0);
    }
    for (int i = 1; i < argc; i++)
        ls(argv[i]);
    exit(0);
}
