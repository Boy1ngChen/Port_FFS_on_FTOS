#include <fcntl.h>
#include <aarch64/mmu.h>
#include <common/defines.h>
#include <common/spinlock.h>
#include <core/console.h>
#include <core/proc.h>
#include <core/sched.h>
#include <core/sleeplock.h>
#include <fs/file.h>
#include <fs/fs.h>
#include <fs/inode.h>
#include <stdlib.h>
#include <string.h>

//extern int get_st_type();

char*
fmtname(char *path)
{
  static char buf[FILE_NAME_MAX_LENGTH+1];
  char *p;

  // Find first character after last slash.
  for(p=path+strlen(path); p >= path && *p != '/'; p--)
    ;
  p++;

  // Return blank-padded name.
  if(strlen(p) >= FILE_NAME_MAX_LENGTH)
    return p;
  memmove(buf, p, strlen(p));
  memset(buf+strlen(p), ' ', FILE_NAME_MAX_LENGTH-strlen(p));
  return buf;
}

void
ls(char *path)
{
  char buf[512], *p;
  int fd;
  struct dirent de;
  struct stat st;

  if((fd = open(path, 0)) < 0){
    fprintf(2, "ls: cannot open %s\n", path);
    return;
  }

  if(fstat(fd, &st) < 0){
    fprintf(2, "ls: cannot stat %s\n", path);
    close(fd);
    return;
  }
  switch(st.st_type){
  case INODE_DEVICE:
  case INODE_REGULAR:
    printf("%s %d %d %l\n", fmtname(path), st.st_type, st.st_ino, st.st_size);
    break;

  case INODE_DIRECTORY:
    if(strlen(path) + 1 + FILE_NAME_MAX_LENGTH + 1 > sizeof buf){
      printf("ls: path too long\n");
      break;
    }
    strcpy(buf, path);
    p = buf+strlen(buf);
    *p++ = '/';
    while(read(fd, &de, sizeof(de)) == sizeof(de)){
      if(de.inode_no == 0)
        continue;
      memmove(p, de.name, FILE_NAME_MAX_LENGTH);
      p[FILE_NAME_MAX_LENGTH] = 0;
      if(stat(buf, &st) < 0){//问题出在这里，它调用了sys_fstat，sys_fstat里面的inodes.lock(ip)里的inode_sync将inode->entry.type变成了INVALID,所以无法通过assert
        printf("ls: cannot stat %s\n", buf);
        continue;
      }
      printf("%s %d %d %d\n", fmtname(buf), st.st_type, st.st_ino, st.st_size);
    }
    break;
  }
  close(fd);
}

int
main(int argc, char *argv[])
{
  int i;
  if(argc < 2){
    ls(".");
    exit(0);
  }
  for(i=1; i<argc; i++)
    ls(argv[i]);
  exit(0);
}
