#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>

#include <sys/stat.h>
#include <unistd.h>

char buf[512];

void
cat(int fd)
{
  int n;
  //printf("enter cat,fd=%d\n",fd);
  while((n = read(fd, buf, sizeof(buf))) > 0) {
    //printf("in while,read %d byte from file and is %s",n,buf);
    if (write(1, buf, n) != n) {
      fprintf(stderr, "cat: write error\n");
      exit(1);
    }
  }
  //printf("not in while,n=%d\n",n);
  if(n < 0){
    fprintf(stderr, "cat: read error\n");
    exit(1);
  }
}

int
main(int argc, char *argv[])
{
  int fd, i;
  if(argc <= 1){
    cat(0);
    exit(0);
  }
  for(i = 1; i < argc; i++){
    if((fd = open(argv[i], O_RDONLY)) < 0){
      fprintf(stderr, "cat: cannot open %s\n", argv[i]);
      exit(1);
    }
    //printf("open done,fd=%d\n",fd); 
    cat(fd);
    close(fd);
  }
  exit(0);
}

