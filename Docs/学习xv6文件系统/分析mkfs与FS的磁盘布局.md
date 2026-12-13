# 分析mkfs与文件系统的磁盘布局

### 1、了解文件系统布局

通过调试时载入的super block直观了解xv6文件系统在磁盘上的布局：

![image-20230808151934910](../figs/xv6-study-5.png)

这说明，文件系统在磁盘上的布局是这样的：

![image-20230808154854474](../figs/xv6-study-6.png)

整个文件系统大致由元数据与数据块两大部分构成。

### 2、mkfs是什么

让我们观察Makefile，看看mkfs在文件系统镜像的生成中扮演了什么样的角色：

```makefile
fs.img: mkfs/mkfs README $(UPROGS)
	mkfs/mkfs fs.img README $(UPROGS)
```

其中UPROGS是一系列用户程序的可执行文件。

最前面的`fs.img:`是一个目标规则，表示要生成的目标是 "fs.img" 文件。

紧随其后的`mkfs/mkfs README $(UPROGS)`是生成目标 "fs.img" 的**依赖项列表**。它告诉Make工具，要生成 "fs.img"，需要依赖上述那些文件。

> 其中，mkfs/mkfs是一个执行文件，位于 "mkfs" 目录下。它是用于创建文件系统的工具。`$(UPROGS)`是Makefile中的一个变量，代表其他一系列文件（就像C语言的宏）。在这里它们是一些用户程序的可执行文件，如ls，wc等。

下一行，`mkfs/mkfs fs.img README $(UPROGS)`是**生成目标 "fs.img" 的命令行规则**。它告诉Make工具，要生成 "fs.img"，需要执行的命令是运行 "mkfs/mkfs" 可执行文件，并且传递 "fs.img"、"README" 以及 $(UPROGS) 这些参数。

所以，在执行mkfs程序时通过命令行传入了2+n个参数，其中argv[1]时字符串“fs.img”

> argc 是 argument count的缩写，表示传入main函数的参数个数；
>
> argv 是 argument vector的缩写，表示传入main函数的参数序列或指针，并且**第一个参数argv[0]一定是程序的名称**，并且包含了程序所在的完整路径，所以确切的说需要我们输入的main函数的参数个数应该是argc-1个；

### 3、mkfs在生成fs.img中所做的工作

接下来看看mkfs都做了什么:

```c
fsfd = open(argv[1], O_RDWR|O_CREAT|O_TRUNC, 0666);
```

（1）以可读可写模式打开（创建）了一个名为"fs.img"的文件，并返回文件描述符。

> 这是Makefile中与编译mkfs有关的部分
>
> ```makefile
> mkfs/mkfs: mkfs/mkfs.c $K/fs.h $K/param.h
> gcc -Werror -Wall -I. -o mkfs/mkfs mkfs/mkfs.c
> ```
>
> 下面是mkfs.c开头的头文件声明部分，这些说明mkfs是一个外部的帮忙构建文件系统的**工具程序**，跟kernel没有关系。
>
> ```c
> #include <stdio.h>
> #include <unistd.h>
> #include <stdlib.h>
> ......
> ```

（2）将关于整个文件系统的一些信息放置到superblock中。其中xint函数调整字节顺序为小端法存储。

```c
// 1 fs block = 1 disk sector
  nmeta = 2 + nlog + ninodeblocks + nbitmap;
  nblocks = FSSIZE - nmeta;

  sb.magic = FSMAGIC;
  sb.size = xint(FSSIZE);
  sb.nblocks = xint(nblocks);
  sb.ninodes = xint(NINODES);
  sb.nlog = xint(nlog);
  sb.logstart = xint(2);
  sb.inodestart = xint(2+nlog);
  sb.bmapstart = xint(2+nlog+ninodeblocks);
```

（3）调用wsect(write sector)向文件系统所在的块写入全0

```c
for (i = 0; i < FSSIZE; i++)
    wsect(i, zeroes);
```

下面是wsect的实现。它调用了Linux的系统调用lseek与write，确定写入的偏移量(0+sec * BSIZE)，并将buf中的内容写入指定扇区。

```c
void wsect(uint sec, void *buf)
{
  if (lseek(fsfd, sec * BSIZE, 0) != sec * BSIZE)
    die("lseek");
  if (write(fsfd, buf, BSIZE) != BSIZE)
    die("write");
}
```

（4）将刚刚设置好的**superblock**的内容写入磁盘的第1块

```c
memset(buf, 0, sizeof(buf));
memmove(buf, &sb, sizeof(sb));
wsect(1, buf);
```

（5）创建这个空文件系统的第一个文件（根文件），可以看到，它是一个目录文件（`T_DIR`）。

```c
rootino = ialloc(T_DIR);
assert(rootino == ROOTINO);
```

注意这里的ialloc跟fs.c中实现的ialloc没有关系，但功能是相同的。这是应用层的函数，调用了Linux的系统调用接口。该函数创建了第一个inode，并调用winode将其写入磁盘的相应位置。

```c
uint ialloc(ushort type)
{
  uint inum = freeinode++; //freeinode=1，即第一个空闲inode的编号
  struct dinode din;

  bzero(&din, sizeof(din));
  din.type = xshort(type);
  din.nlink = xshort(1);
  din.size = xint(0);
  winode(inum, &din);
  return inum;
}
```

（6）在目录文件中加入两个目录项.和..

在文件系统中，`.`和`..`是两个特殊的目录项，用于表示当前目录和父目录。它们通常用于文件系统的导航和路径解析。让我解释一下它们的含义：

1. `.`（点）：这表示当前目录，即包含该目录项的目录本身。例如，如果你在一个名为`/home/user/documents`的目录中，`.`表示的就是`/home/user/documents`这个目录。
2. `..`（点点）：这表示父目录，即包含当前目录的上一级目录。例如，在`/home/user/documents`目录中，`..`表示的是`/home/user`这个目录。

```c
bzero(&de, sizeof(de));
de.inum = xshort(rootino);
strcpy(de.name, ".");
iappend(rootino, &de, sizeof(de));

bzero(&de, sizeof(de));
de.inum = xshort(rootino);
strcpy(de.name, "..");
iappend(rootino, &de, sizeof(de));
```

由于目前这个文件是整个文件系统中的第一个文件，所以它既是当前目录，又是父目录（它没有上一层的父目录了）。

目前inum=1的这个目录文件的内容如下：

![image-20230808171116675](../figs/xv6-study-7.png)

（7）接着遍历每一个用户程序，对传入的参数(argv[i],就是准备写入fs.img的用户程序的路径)进行一定的处理，为它们创建目录项，加入之前的那个目录文件中。现在这个目录文件的内容变成了这样：

![image-20230808172404366](../figs/xv6-study-8.png)

调用read通过文件描述符一块一块地读取用户程序的内容，再调用iappend将用户程序写入fs.img的指定位置。

```c
while ((cc = read(fd, buf, sizeof(buf))) > 0)
      iappend(inum, buf, cc);
```

最后一步：调用balloc写**全局**的bitmap

```c
void balloc(int used)
{
  uchar buf[BSIZE];
  int i;
  int groupused;
  int gno = 0;
  
  used -= sb.data_off + sb.groupstart;
  while(used > 0) {
    groupused = used > sb.ndata ? sb.ndata:used;
    printf("balloc: first %d datablocks in group %d have been allocated\n", groupused, gno);
    assert(groupused <= sb.ndata);
    bzero(buf, BSIZE);
    for(i = 0; i < used; i++){
      buf[i/8] = buf[i/8] | (0x1 << (i%8));
    }
    printf("balloc: write bitmap block at sector %d\n", sb.groupstart + sb.bmap_off + gno*BGSIZE);
    wsect(sb.groupstart + sb.bmap_off + gno*BGSIZE, buf);

    gno ++;
    used -= groupused;
  }
}
```

核心在这里,将所有制作fs.img时分配的块全都标记为占用，包括前面的元数据块（而不只是数据块）

```c
for(i = 0; i < used; i++){
      buf[i/8] = buf[i/8] | (0x1 << (i%8));
    }
```

现在整个文件系统变成了这样：

![image-20230808173238035](../figs/xv6-study-9.png)

**完成啦！**

现在我们已经拥有一个大小为FSSIZE * BSIZE Byte的文件，它叫fs.img，它的内容如上图。

4、在qemu中运行

```makefile
qemu-gdb: $K/kernel .gdbinit fs.img
	@echo "*** Now run 'gdb' in another window." 1>&2
	$(QEMU) $(QEMUOPTS) -S $(QEMUGDB)
```

Makefile末尾的内容如上，意思是要生成目标规则qemu-gdb依赖于上述三个文件：`$K/kernel`,`.gdbinit`和`fs.img`。

> 其中$K/kernel是生成的内核可执行文件，.gdbinit是调试脚本，fs.img是文件系统镜像

接着执行下面的两条指令，echo打印一行字，然后执行qemu命令。命令的完整形式是：

```shell
qemu-system-riscv64 -machine virt -bios none -kernel kernel/kernel -m 128M -smp 2 -nographic -global virtio-mmio.force-legacy=false -drive file=fs.img,if=none,format=raw,id=x0 -device virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0 -S -gdb tcp::26000
```

运行时输出的内容：

```shell
正在执行任务: make qemu-gdb 

gcc -Werror -Wall -I. -o mkfs/mkfs mkfs/mkfs.c
mkfs/mkfs fs.img README user/_cat user/_echo user/_forktest user/_grep user/_init user/_kill user/_ln user/_ls user/_mkdir user/_rm user/_sh user/_stressfs user/_usertests user/_grind user/_wc user/_zombie 
nmeta 46 (boot, super, log blocks 30 inode blocks 13, bitmap blocks 1) blocks 1954 total 2000
balloc: first 743 blocks have been allocated
balloc: write bitmap block at sector 45
*** Now run 'gdb' in another window.
qemu-system-riscv64 -machine virt -bios none -kernel kernel/kernel -m 128M -smp 2 -nographic -global virtio-mmio.force-legacy=false -drive file=fs.img,if=none,format=raw,id=x0 -device virtio-blk-device,drive=x0,bus=virtio-mmio-bus.0 -S -gdb tcp::26000
qemu-system-riscv64: QEMU: Terminated via GDBstub
```

