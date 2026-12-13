#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>

#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define TESTDIR1 "_testdir1"
#define TESTDIR2 "_testdir2"
#define TESTDIR3 "_testdir3"
#define TESTDIR4 "_testdir4"
#define TESTDIR5 "_testdir5"

void make_dir(char *name)
{
  printf("\n\nMaking new directory %s ... \n",name);
  if (mkdir(name,0) < 0) {
  	fprintf(stderr, "failed call to mkdir: %s\n", name);
  	exit(1);
  }
}

int main(int argc, char *argv[]) {
  printf("\nThis tests the first heurstic of the Fast File System.\n");
  printf("As each directory is created, its inode is allocated in the least-utilized\n"\
	"block group. To prove this point, this test creates 3 directories, which should\n"\
	"be allocated into different block groups. As each directory is created, this\n"\
	"test outputs the amount of allocated data blocks in the block group that its\n"\
	"inode is in. Each directory is deleted at the end of this test so that it can\n"\
	"be called again. To test this script further, use command \"ffs\" to check\n"\
	"the block groups before the script.\n");

  // dir 1
  make_dir(TESTDIR1);

  // dir 2
  make_dir(TESTDIR2);

  // dir 3
  make_dir(TESTDIR3);

  // dir 4
  make_dir(TESTDIR4);

  printf("\ndir_test done\n");
  
  exit(0);
  
}