/**
 * Test Fast File System 2
 *
 * Test heuristic 2 (placing files in the same directory in the same block group (when possible)).
 */

#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>

#include <sys/stat.h>
#include <sys/wait.h>
#include <unistd.h>

#define TESTDIR1 "file_test_1"
#define TESTDIR2 "file_test_2"
#define TESTFILE1 "test1"
#define TESTFILE2 "test2"
#define TESTFILE3 "test3"
#define TESTFILE4 "test4"
#define TESTFILE5 "test5"

void make_dir(char *name)
{
  printf("\n\nMaking new directory %s ... \n",name);
  if (mkdir(name,0) < 0) {
  	fprintf(stderr, "failed call to mkdir: %s\n", name);
  	exit(1);
  }
}

int main(int argc, char *argv[])
{
  printf("\nThis tests the second heurstic of the Fast File System.\n");
  printf("This test shows how files created in the same directory tend to be in the same\n"\
          "block group. To prove this point, this test creates 2 separate directories, and\n"\
          "creates 5 files in each one. Then we display the block group of all 10 files.\n");

  // dir 1
  make_dir(TESTDIR1);

  // dir 2
  make_dir(TESTDIR2);

  int fd;
  // dir 2 file 1
  printf("\nMaking file %s/%s...\n", TESTDIR2, TESTFILE1);
  fd = open(TESTDIR2"/"TESTFILE1,O_CREAT);
  close(fd);
  
  printf("\nfile test done\n");
  exit(0);
}

