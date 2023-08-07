# xv6文件系统架构

### 文件系统的磁盘布局

![img](./figures/2.awebp)

### FS实现的层次结构

<img src="./figures/1.png" alt="img" style="zoom: 50%;" />

（1）Disk层读取和写入virtio硬盘上的块。

（2）Buffer cache层将磁盘块缓存在内存中并同步对它们的访问，确保每次只有一个内核进程可以修改存储在任何特定块中的数据。

（3）logging层允许更高层把对于多个块的更新包装成一次事务（transaction），并确保在遇到崩溃时自动保持这些块的一致性（即，所有块都已更新或无更新）。

（4）Inode层提供单独的文件，每个文件表示为一个索引结点，其中包含唯一的索引号（i-number）和一些保存文件数据的块。

（5）Directorie层将每个目录实现为一种特殊的索引结点，其内容是一系列目录项，每个目录项包含一个文件名和inode num。

（6）Pathname层提供了分层路径名，如/usr/rtm/xv6/fs.c，并通过递归查找来解析它们。

（7）File descriptor层使用文件系统接口抽象了许多Unix资源（例如，管道、设备、文件等），简化了应用程序员的工作。

### 自底向上的代码分析

#### 1、disk层（virtio.h，virtio_disk.c)

> 需要补充、理解读写virtio的原理：[Linux虚拟化KVM-Qemu分析之Virtio设备-qemu kvm](https://www.51cto.com/article/645696.html)

**重要接口：**

```
void virtio_disk_init(void)
```

磁盘设备初始化，该函数在main.c中被调用。

```
void virtio_disk_rw(struct buf *b, int write)
```

从磁盘读一块数据到buf（write = 0）/将buf中的数据写入磁盘（write = 1）。该函数被buffer cache层的bread和bwrite调用

```
void virtio_disk_intr()
```

该函数被trap.c中的devintr()调用，devintr()是设备中断处理函数，可以处理通过PLIC来的外部中断(UART,磁盘IO)以及由于machine-mode的定时器中断触发的软件中断。该函数大致是遍历一个已完成的磁盘操作的队列，将对应的buf标记为“不属于”磁盘，然后唤醒提起读写请求的那个virtio_disk_rw,使得读写操作能够结束



#### 2、buffer cache层(buf.h，bio.c)

在文件系统中，Buffer Cache担任了一个磁盘与内存文件系统交互的中间层。由于对磁盘的读取是非常缓慢的，因此将最近经常访问的磁盘块缓存在内存里是很有益处的。buffer cache就是一个储存了磁盘上被缓存的副本的双向循环链表。

**数据结构：**

buf.h

```c
struct buf {
  int valid;   // has data been read from disk?
  int disk;    // does disk "own" buf?（该buf在不在磁盘上。读出来了吗？写上去了吗？）
  uint dev;
  uint blockno;
  struct sleeplock lock;
  uint refcnt;      //该buf最近被引用的次数，用于LRU算法
  struct buf *prev; // LRU cache list 双向循环链表的2个指针
  struct buf *next; 
  uchar data[BSIZE];//1024B
};
```

bio.c

```c
struct {
  struct spinlock lock;
  struct buf buf[NBUF]; 

  // Linked list of all buffers, through prev/next.
  // Sorted by how recently the buffer was used.
  // head.next is most recent, head.prev is least.
  struct buf head;
} bcache;
```

调用关系

```
bread
---bget
---virtio_disk_rw
bwrite
---virtio_disk_rw
```

**重要接口**

```c
void binit(void)
```

在main中被调用，初始化buffer cache，主要的工作是创建出一个拥有NBUF个元素的空双向循环链表bcache，并且初始化每一个buf的sleeplock。

```c
static struct buf* bget(uint dev, uint blockno)
```

这是一个静态的工具函数，只在bio.c中被使用。该函数被bread调用，搜索buffer cache链表，c看准备要读的那个buffer在不在缓存链表中。如果在，就返回那个目标buffe；如果不在，就返回一个新分配的buffer（即把valid位设置为0，说明这个buffer里的数据是垃圾数据），并根据LRU算法踢出cache中最近最少使用的buffer。

```c
struct buf* bread(uint dev, uint blockno)
```

该函数从磁盘dev上读出加锁的编号为blockno的目标块。首先调用bget搜索bcache链表，读出的块有效（该目标块在bcache中）就直接返回；否则调用virtio_disk_rw从磁盘上读取目标块。

```c
void bwrite(struct buf *b)c
```

在持有锁的情况下将b写入磁盘

```c
void brelse(struct buf *b)
```

每当使用完一个buffer的时候，调用brelse来释放它，释放后不能继续使用它。该buf的引用次数自减1（因为释放说明它不再被使用了，没有那些经常被使用的buf“受欢迎”），当引用次数变为0时，将其放到bcache链表c的头部。

> bpin和bunpin只在日志层使用，在后面介绍c

#### 3、日志层（fs.h，log.c）

在文件系统中添加Log层是为了能够使得文件系统能够处理诸如系统断电之类的异常情况，避免磁盘上的文件系统出现**Inconsistency**。Log层的实现思路是这样的，对于上层文件系统的全部磁盘操作，将其分割为一个个transaction，**每个transaction都会首先将数据和其对应磁盘号写入磁盘上的Log区域，并且只有在Log区域写入全部完成后，再将Log区域的数据写入真正存储的数据区域**。通过这种设计，如果在写入Log的时候断电，那么文件系统会当做这些写入不存在，如果在写入真正区域的时候断电，那么Log区域的数据可以用于恢复文件系统。如此，就可以避免文件系统中文件的损坏。

上层文件系统在使用log层时，必须首先调用`begin_op()`函数。`begin_op()`函数会记录一个新的transaction信息。在使用完log层后，上层系统必须调用`end_op()`函数。只有当没有transaction在执行时，log才会执行真正的磁盘写入。真正的磁盘写入操作在`commit()`函数中，可以看到`commit()`函数只有在`end_op()`结束，`log.outstanding==0`时才会被调用（以及开机的时刻）。`commit()`函数会先调用`write_log()`函数将缓存里的磁盘块写到磁盘上的Log区域里，并将Log Header写入到磁盘区域。只有当磁盘里存在Log Header的区域数据更新了，这一次Log更新才算完成。在Log区域更新后，`commit()`函数调用`install_trans()`完成真正的磁盘写入步骤，在这之后调用`write_head()`函数清空当前的Log数据。

**数据结构**

fs.h

```c
// super block describes the disk layout:
struct superblock {
  uint magic;        // Must be FSMAGIC
  uint size;         // Size of file system image (blocks)
  uint nblocks;      // Number of data blocks
  uint ninodes;      // Number of inodes.
  uint nlog;         // Number of log blocks
  uint logstart;     // Block number of first log block
  uint inodestart;   // Block number of first inode block
  uint bmapstart;    // Block number of first free map block
};
```

log.c

```c
// Contents of the header block, used for both the on-disk header block
// and to keep track in memory of logged block# before commit.
struct logheader {
  int n;
  int block[LOGSIZE];
};

struct log {
  struct spinlock lock;
  int start;
  int size;
  int outstanding; // how many FS sys calls are executing.
  int committing;  // in commit(), please wait.
  int dev;
  struct logheader lh;
};
struct log log;
```

**重要接口**

```c
void initlog(int dev, struct superblock *sb)
```

该函数初始化log结构体，将超级快中记录的有关日志块的信息搬过来，然后利用上述信息从log中恢复。

这个函数的应用场景是这样的：在main中调用userinit(),而userinit调用allocproc()搜c索进程队列，为第一个用户程序的进程（名字叫initcode，pid=1）分配一个unused的proc结构体(p)，并修改p的context，将它的返回地址（ra）设为forkret；接着allocproc返回，继续执行userinit，为p分配内存空间等，最后将它的状态设为RUNNABLE，然后userinit就结束了，返回main。最后进入main中的scheduler函数，第一个用户进程是进程队列里唯一一个runnable的，于是被调度执行，swtch()到用户态。

第一个用户程序的内容在initcode.S里。

```assembly
# Initial process that execs /init.
# This code runs in user space.

#include "syscall.h"

# exec(init, argv)
.globl start
start:
        la a0, init
        la a1, argv
        li a7, SYS_exec
        ecall

# for(;;) exit();
exit:
        li a7, SYS_exit
        ecall
        jal exit

# char init[] = "/init\0";
init:
  .string "/init\0"

# char *argv[] = { init, 0 };
.p2align 2
argv:
  .long init
  .long 0

```

该程序做的事情应该是创建了一个名为init的新进程？（还不太清楚，待补充）

并且在该用户程序返回的时候也不会回到scheduler，而是返回forkret，在那里调用**fsinit**，fsinit又调用**initlog**，于是整个文件系统从日志快恢复。这是每次开机时都会发生的事情。

![image-20230804141322375](./figures/3.png)

几个日志层**内部**的工具函数：

```c
static void read_head(void)  //从磁盘上的日志快起始处（第2块）读入log_header到内存中的log结构体
static void write_head(void) //将内存中的log_header写入磁盘
static void install_trans(int recovering) //把日志块中记录的，已经提交的块写回到磁盘上它本应该在的位置
static void recover_from_log(void) 
//调用了上述3个函数，先读出磁盘上的日志头，再根据其内容把日志块中记录的，已经提交的块写回到磁盘上它本应该在的位置，最后清空日志头
    
static void write_log(void) //把修改过的block从内存中写入磁盘上的日志快中，被commit()调用
static void commit() //相当于干了2件事，一是write_log,二是recover_from_log
```

日志层**向上层提供的**几个接口：

```c
void begin_op(void)
```

在每个文件系统的系统调用开始时，调用begin_op。假如有事务正在提交，或者文件系统中的日志日志块要满了，则sleep；否则把记录当前正在执行的文件操作的变量log.outstanding的值加1，返回。

```c
void log_write(struct buf *b) //千万别跟前面那个write_log搞混了
```

在文件系统的高层，log_write代替了bwrite。典型的使用是：

```
bp = bread(...)
modify bp->data[]
log_write(bp)
brelse(bp)
```

s需要注意的是，log_write只是将待写入的块的blockno记录到了log中的队列中，并没有真正执行写入。如果这次写入的块是一个新块（就是说，截至上一次commit到现在为止，还没有写过这个块）那么将它加入队列的尾部，并且因为引用了它一次，调用bpin使该buf的refcnt++

```c
void end_op(void)
```

在每次文件系统系统调用的末尾被调用，仅当事务中最后一个操作完成时可以提交。



#### 4、inode层（fs.h，fs.c，file.h）

> 在这一层，我们终于告别了block，迎来了文件😃！（好吧，文件的底层实现）

Xv6中的**文件**(包括目录)全部用inode数据结构加以表示，所有文件的inode都会被存储在磁盘上。系统和进程需要使用某个inode时，这个inode会被加载到inode缓存里。下面是磁盘上的inode数据结构。

fs.h

```c
#define NDIRECT 12
#define NINDIRECT (BSIZE / sizeof(uint))
#define MAXFILE (NDIRECT + NINDIRECT)

// On-disk inode structure
struct dinode {
  short type;           // File type（可以是普通文件，目录或特殊文件）
  short major;          // Major device number (T_DEVICE only)
  short minor;          // Minor device number (T_DEVICE only)
  short nlink;          // Number of links to inode in file system
  uint size;            // Size of file (bytes)
  uint addrs[NDIRECT+1];   // Data block addresses
};

// Inodes per block.
#define IPB           (BSIZE / sizeof(struct dinode))

// Block containing inode i
#define IBLOCK(i, sb)     ((i) / IPB + sb.inodestart)

// Bitmap bits per block
#define BPB           (BSIZE*8)

// Block of free map containing bit for block b
#define BBLOCK(b, sb) ((b)/BPB + sb.bmapstart)

// Directory is a file containing a sequence of dirent structures.
#define DIRSIZ 14

struct dirent {
  ushort inum;
  char name[DIRSIZ];
};
```

存储在内存里的inode会比存储在磁盘上的inode多一些运行时信息（ref和valid）。下面这个定义在file.h。

```c
// in-memory copy of an inode
struct inode {
  uint dev;           // Device number
  uint inum;          // Inode number
  int ref;            // Reference count
  struct sleeplock lock; // protects everything below here
  int valid;          // inode has been read from disk?

  short type;         // copy of disk inode
  short major;
  short minor;
  short nlink;
  uint size;
  uint addrs[NDIRECT+1];
};
```

一个Inode有12(`NDIRECT`)个直接映射的磁盘块，有128个间接映射的磁盘块（那个“+1”。1024/sizeof(addr)=128个），这些合计起来，Xv6系统支持的最大文件大小为（12+128）* 1024 = 140KB。

内核在内存中维护一张**正在被使用**的inode的表，用于同步多个进程对inode的访问

```c
struct {
  struct spinlock lock;
  struct inode inode[NINODE];
} itable;
```

对于Inode节点的基本操作概览：

| 函数名      | 功能                                         |
| :---------- | :------------------------------------------- |
| `iinit()`   | 读取Superblock，初始化inode相关的锁          |
| `ialloc()`  | 在磁盘上分配一个inode                        |
| `iupdate()` | 将内存里的一个inode写入磁盘                  |
| `iget()`    | 获取指定inode，更新缓存                      |
| `iput()`    | 对内存内一个Inode引用减1，引用为0则释放inode |
| `ilock()`   | 获取指定inode的锁                            |
| `iunlock()` | 释放指定inode的锁                            |
| `readi()`   | 往inode读数据                                |
| `writei()`  | 往inode写数据                                |
| `bmap()`    | 返回inode的第n个数据块的磁盘地址             |

在它可以被文件系统其他部分的代码使用之前，一个inode以及它在内存中的表示形式经历了如下这些状态：

1、分配：如果inode的类型（在磁盘上）非零，则分配一个inode。ialloc()函数用于分配，而iput()函数用于在引用计数和链接计数降至零时释放inode。

2、表中引用：如果inode表中的条目的ip->ref为零，则表示该条目是空闲的。否则，ip->ref跟踪指向该条目的内存指针数量（打开的文件和当前目录）。iget()函数用于查找或创建一个表条目并增加其引用；iput()函数用于减少引用。

3、使有效：inode表条目中的信息（类型、大小等）仅在ip->valid为1时才正确。ilock()函数从磁盘读取inode并设置ip->valid，而iput()函数在ip->ref降至零时清除ip->valid。

4、锁定：文件系统代码只有在先锁定inode时才能检查和修改inode及其内容中的信息。

因此，典型的顺序是：

```c
ip = iget(dev, inum) 
ilock(ip) 
/* ... 检查和修改ip->xxx ... */ 
iunlock(ip) 
iput(ip) 
```

**接口详细介绍**

```c
void iinit()
```

在main中被调用，主要初始化了与itable相关的锁。

```c
static struct inode* iget(uint dev, uint inum)
```

工具函数，在inode层主要是被ialloc调用。该函数首先获取itable上的自旋锁，然后遍历整个itable，寻找与传入的inum对应的inode。如果itable满了而且这个目标inode没找到，那显然get不了了，panic；如果在itable中找到了目标inode，直接返回；如果在itable里没找到目标inode且itable里有空表项，则**在内存中**分配一个inode并将其加入itable，返回（但是该inode是无效且未加锁的）

```c
struct inode* ialloc(uint dev, short type)
```

该函数在磁盘dev上分配一个类型为type的inode，调用iget，返回它在内存中的"副本"的地址或者null（itable满了）

该函数遍历磁盘上的所有inode（这个数目记录在超级块中），依次计算出它们所在的块位置，并调用bread把它们读出来。此后，检查读到的inode的类型，如果type=0说明该inode是free的，将其初始化，赋予type，写入日志，并返回它内存中副本的地址。

```c
 dip = (struct dinode*)bp->data + inum%IPB;
```

**特别解释**：bread读出的一整块inode存放在data数组中，共有1024Byte。实际上这些数据是dinode，所以将地址bp->data强制转换为      struct dinode类型，这样原本的长度为BSIZE的data数组就变成了长度为BSIZE/sizeof(dinode)的磁盘inode数组，bp->data也就成了该数组的首地址。(struct dinode*)bp->data + inum%IPB计算的是当前inode的地址 。

```c
void ilock(struct inode *ip)
```

该函数给传入的内存中的某个inode上锁，如果它本来就是有效的（即是从磁盘上读来的），就直接结束；如果它的valid位为0（例如，是ialloc刚刚分配的），就读出该inode在磁盘上的真实内容并且将valid为置为1.

```cc
void iunlock(struct inode *ip)
```

该函数解除保护内存中inode条目ip的睡眠锁

```c
void iput(struct inode *ip)
```

该函数将对某个内存中inode的引用数（ip->ref）减少1，如果此时引用数等于0，且没有链接(link)，就将其从itable中回收。具体过程是调用itrunc将inode结构体中的12个直接指针和1个间接指针指向的块全部free掉，并把type和valid改为0，接着调用iupdate，把更改写入磁盘。由于该操作涉及磁盘读写，必须要在事务中进行。

> // Common idiom: unlock, then put.由于此组合出现得很多，故将这两个函数进行打包封装成一个函数。
>
> void iunlockput(struct inode *ip)

**与inode内容修改相关的函数**

> //典型的顺序：
>
> ip = iget(dev, inum) 
> ilock(ip)
>
> ----------------------------------------------
>  /* ... 检查和修改ip->xxx ... */   =====>itrunc、iupdate对应这部分 （还有通过inode读取/写入文件的DATA，即iread/iwrite）
>
> ----------------------------------------------------
>
> iunlock(ip) 
> iput(ip) 

```c
void iupdate(struct inode *ip)
```

该函数将一个被修改过的内存inode复制到磁盘中。实际上是根据ip->inum读取到应该写入的目标buf位置，bread之后将ip中的内容复制给它，然后调用log_write。一定要注意在上层由于要保证崩溃一致性，所有对磁盘内容的修改都应该在某个事物中进行，在此情景下，log_write代替了底层的bwrite。

```c
void itrunc(struct inode *ip)
```

该函数将某个inode从内存中回收，就跟回收链表差不多。末尾调用了iupdate，将对内存中inode的更改写入磁盘。

```c
static uint bmap(struct inode *ip, uint bn)
```

这时一个静态的工具函数，被readi和writei调用。**注意，这个函数是bmap(block mapping)，跟bitmap没有关系！**，并不是查询磁盘上某个inode是否空闲，而是查询内存中某个inode(ip)的所指向的第bn个块在磁盘上的实际块号（即ip->addrs[bn]）。

> 一个Inode有12(`NDIRECT`)个直接映射的磁盘块，有128个间接映射的磁盘块（那个“+1”。1024/sizeof(addr)=128个），这些合计起来，Xv6系统支持的最大文件大小为（12+128）* 1024 = 140KB。**这说明 0 <= bn <= 12+128**

如果bn<NDIRECT,说明该块是被直接指针指向的，把ip->addrs[bn]取出赋给临时变量uint addr，如果addr不等于0说明该块之前就在磁盘上了分配过了，直接返回；否则调用balloc在磁盘上分配一个新块，将其更新到ip->addr数组中，并返回新块在磁盘上的块号。分配失败直接返回0。如果bn>NDIRECT说明它是被间接指针指向的，这时也存在多种情况。这时如果要新分配一个block，会涉及到写磁盘（因为要改间接指针所指向的块的data，这个data就是一个128个uint组成的地址数组），要使用log_write。

```c
int readi(struct inode *ip, int user_dst, uint64 dst, uint off, uint n)
//user_dst是一个状态位，为1时说明uint64 dst是一个虚拟地址，为0说明它是一个kernel地址
//off要读的内容距离文件开始的offset，以byte为单位。
//n是要读取的字节数
//dst是读取到的数据存放的目标地址，比如一个发送缓冲区等。
```

该函数应该是通过传入的inode* ip，uint off和uint n，将相应的n Byte文件数据读入到dst开头的地址位置。**并不是读取文件元数据**（即磁盘上inode的内容）而是**通过inode读取其所指向的文件的数据内容**。大致方法是先计算出要读取的字节数（超过文件大小的话会截断，即读到文件末尾）然后通过bmap找到每次要读的内容在磁盘上的块号，接着使用bread读到缓存bp中，最后使用either_copyout复制到内存的目标位置。这是一个循环读取的过程，m就是每次读取的字节数，要不就是一个块(BSIZE),要不就是剩的部分。

```c
int writei(struct inode *ip, int user_src, uint64 src, uint off, uint n)
```

向ip所指向的文件中写数据。如果user_src=1说明src是一个用户态虚拟地址，否则就是内核地址，返回成功写入的字节数。如果返回值小于要求写入的字节数n，说明出现了某种错误。写入的流程基本上和读取一样（**either_copyout换成了either_copyin**），只是增加了log_write和最后的iupdate。增加iupdate是因为写入额外的数据后文件可能需要额外的block，进而使inode->addrs数组发生变化。

> 在readi与writei这两个函数中，变量**off**的变化值得关注。它就像一个index或指针一样，一开始指向开始读取/写入的位置（离文件起始处的偏移），最后指向要读取/写入的数据的最后一个字节（离文件起始处的偏移）

```c
void stati(struct inode *ip, struct stat *st)
```

该函数只在file层被调用，这里暂时不表。



#### 5、目录层（fs.h，fs.c）

目录也是文件，只是它的数据有些特殊，其数据是一个个目录项，其主要属性有文件名，inode 编号（inumber，也就是一个文件下低级名称）。inode是一个文件的代言人，一个文件与一个 inode 对应，但是 inode 的属性里面并没有文件名。文件名这个属性在目录项这指出，**目录项的主要作用就是将inode和文件名联系起来**。

**数据结构**

```c
// Directory is a file containing a sequence of dirent structures.
#define DIRSIZ 14

struct dirent {
  ushort inum;
  char name[DIRSIZ];
};
```

**重要接口**

```c
int namecmp(const char *s, const char *t)
```

调用strncmp比较两个名字是否相同。

```c
struct inode* dirlookup(struct inode *dp, char *name, uint *poff)
```

该函数在目录中寻找名字为name的目录项，若找到，设置poff为该目录项距离文件起始处以字节为单位的偏移量。

具体来说，该函数调用readi一个一个entry地遍历目录文件，找到与传入的name名字相同的项就修改poff（这个poff在使用的时候常常作为一个输出参数），然后调用iget，根据取出的inum返回目标文件的inode。若没找到，返回0.

示意图

![4](./figures/4.png)

> 理解的时候就假设此时目录还没有形成层次结构，只有一个目录文件，就是根目录，这样比较简单。

```c
int dirlink(struct inode *dp, char *name, uint inum)
```

向目录文件dp写一个新的目录项(name,inum)，成功返回0，失败返回-1.

如果名字name已经在目录里了，写入失败，返回-1；如果没有，则调用iread一个一个遍历目录项，找出一个空闲项(即inum=0的项)，然后把传入的name和inum赋给它，最后调用iwrite写目录文件。



#### 6、pathname层

何为路径？比如常见的/a/b/c，仔细观察，会发现，**路径实则是一个个文件名组成的字符串，这个文件可能是目录文件，也可能是普通文件**。一般最后一项是普通文件名，中间的都是目录文件名。

另外，像 /a/b/c 这种以 `'/'` 开头的路径是绝对路径，a/b/c 这种不以 `'/'` 开头的表示相对路径。不论哪一种路径表示，都需要一个路径解析函数，将其中一个个文件名给提取出来。之后，就可以顺着目录树一级一级递归查找，返回目标文件的inode。注意，如果解析的如果是相对路径的话，当前目录需要从**进程 PCB** 中的 pwd 属性中获取。

**重要接口**

```c
static char* skipelem(char *path, char *name)
```

该函数用于解析路径。它将下一个的路径元素从path移除，移动到name，返回指向那个元素的指针。*path=='\0'时就说明已经解析完成

> Examples:
>
> skipelem("a/bb/c", name) = "bb/c", setting name = "a"
>
> skipelem("///a//bb", name) = "bb", setting name = "a"
>
> skipelem("a", name) = "", setting name = "a"
>
> skipelem("", name) = skipelem("////", name) = 0

```c
static struct inode* namex(char *path, int nameiparent, char *name)
```

这个函数根据路径返回 inode，比如说路径/a/b/c，如果 nameiparent 有效，则返回文件 b 的 inode，如果 nameiparent 无效，则返回文件 c 的 inode。这个函数主要是对路径解析函数 skipelem()和查找目录项函数 dirlookup() 函数的运用，根据路径查找文件的步骤大致如下：

- 获取当前目录的 inode
- 根据 inode 获取目录文件
- 在该目录文件下根据文件名查找文件/目录
- 循环上述过程直到文件被找到

注意几个条件判断：

- `(path = skipelem(path, name)) != 0`，当 pathpathpath 为空字符串的才返回 0，也就是说 `skipelem("", name) = 0`。 path 指向一个空字符串，并不是说 path 本身为空
- `if(nameiparent && *path == '\0')`，pathpathpath 为空字符串的时候也就是 "" 的时候 `*path = '\0'`。

```c
struct inode* namei(char *path)
struct inode* nameiparent(char *path, char *name)
//这两个函数通过调用namex,返回路径对应的inode。
```



#### 7、文件描述符层（file.c，file.h）

Unix系统一个著名的设计哲学就是”Everything is a file”，这句话更准确地说是”Everything is a file descriptor”。上文所提的inode数据结构用于抽象文件系统中的文件和目录，而文件描述符除了抽象文件之外，还能抽象包含Pipe、Socket之类的其他IO，成为了一种**通用的I/O接口**。

**数据结构**

```c
struct file {
  enum { FD_NONE, FD_PIPE, FD_INODE, FD_DEVICE } type;
  int ref; // reference count
  char readable;
  char writable;
  struct pipe *pipe; // FD_PIPE
  struct inode *ip;  // FD_INODE and FD_DEVICE
  uint off;          // FD_INODE
  short major;       // FD_DEVICE
};
```

从中可见，一个file数据结构既可以表示一个inode，也可以表示一个pipe。多个file数据结构可以抽象同一个inode，但是Offset可以不同。系统所有的打开文件都在**全局文件描述符表**ftable中，ftable数据结构的声明如下

```c
struct {
  struct spinlock lock;
  struct file file[NFILE];
} ftable;
```

从中可以看出Xv6最多支持同时打开100(`NFILE`)个文件，从`struct proc`中可以看出Xv6中每个进程最多同时可以打开16(`NOFILE`)个文件。

```c
// Per-process state
struct proc {
  struct spinlock lock;

  // p->lock must be held when using these:
  enum procstate state;        // Process state
  void *chan;                  // If non-zero, sleeping on chan
  int killed;                  // If non-zero, have been killed
  int xstate;                  // Exit status to be returned to parent's wait
  int pid;                     // Process ID

  // wait_lock must be held when using this:
  struct proc *parent;         // Parent process

  // these are private to the process, so p->lock need not be held.
  uint64 kstack;               // Virtual address of kernel stack
  uint64 sz;                   // Size of process memory (bytes)
  pagetable_t pagetable;       // User page table
  struct trapframe *trapframe; // data page for trampoline.S
  struct context context;      // swtch() here to run process
  struct file *ofile[NOFILE];  // Open files
  struct inode *cwd;           // Current directory
  char name[16];               // Process name (debugging)
};
```

对File数据结构的基本操作包括`filealloc()`, `filedup()`, `fileclose()`, `fileread()`, `filewrite()`和`filestat()`。命名风格与Unix提供的接口一致，因此从名字很容易就能看出其基本功能。

对于Inode类型的file而言，上述操作的实现依赖于inode的诸如`iread()`，`iwrite()`等基本操作。

**重要接口**

| 名称                                           | 功能                                                         |
| ---------------------------------------------- | ------------------------------------------------------------ |
| `fileinit(void)`                               | 全局文件描述符表初始化                                       |
| `filealloc(void)`                              | 分配一个file结构体                                           |
| `filedup(struct file *f)`                      | 增加file f 的引用次数                                        |
| `fileclose(struct file *f)`                    | 关闭文件(减少引用数，减到0就释放)                            |
| `filestat(struct file *f, uint64 addr)`        | 返回文件元数据，addr是一个用户态虚拟地址，指向一个stat结构体 |
| `fileread(struct file *f, uint64 addr, int n)` | 从file中读数据，addr是一个用户态虚拟地址，是读的目的地址     |
| `fileread(struct file *f, uint64 addr, int n)` | 向file中写数据，addr是一个用户态虚拟地址，是写的源地址       |



#### 8、系统调用(sysfile.c，syscall.c)

利用上一层的实现，大多数系统调用的实现都是比较直接的。Xv6中支持的文件相关系统调用列表如下

| 名称           | 功能                                           |
| :------------- | :--------------------------------------------- |
| `sys_link()`   | 为已有的inode创建一个新的名字                  |
| `sys_unlink()` | 为已有的inode移除一个名字，可能会移除这个inode |
| `sys_open()`   | 打开一个指定的文件描述符                       |
| `sys_mkdir()`  | 创建一个新目录                                 |
| `sys_mknod()`  | 创建一个新文件                                 |
| `sys_chdir()`  | 改变进程当前目录                               |
| `sys_fstat()`  | 改变文件统计信息                               |
| `sys_read()`   | 读文件描述符                                   |
| `sys_write()`  | 写文件描述符                                   |
| `sys_dup()`    | 增加文件描述符的引用                           |

绝大多数系统调用的语义都与Unix标准相同。例如

```c
uint64
sys_read(void)
{
  struct file *f;
  int n;
  uint64 p;

  argaddr(1, &p);
  argint(2, &n);
  if(argfd(0, 0, &f) < 0)
    return -1;
  return fileread(f, p, n);
}
```



#### 9.总结

FFS实现任务分解

> 实现基于块组（block group）的磁盘组织结构，改进现有磁盘结构的性能，并验证其效果；

（1）修改磁盘布局（fs.h,struct superblock）

```
//Disk layout:原布局
[ boot block | super block | log | [inode blocks | free bit map | data blocks] 

//柱面组
[ boot block | super block | log | [inode blocks | free bit map | data blocks] (group 0)
	   							 | [inode blocks | free bit map | data blocks] (group 1)
								 | [inode blocks | free bit map | data blocks] (group 2)
        | ... ]
```



> 基于块组结构，设计在磁盘上放置文件和目录以及相关元数据的策略，以提高性能，并验证其效果；
>
> OSTEP：
>
> 目录的放置：
>
> **找到分配数量少的柱面组**（因为我们希望跨组平衡目录）和大量的自由 inode（因为我们希望随后能够分配一堆文件），并将目录数据和 inode 放在该分组中。
>
> 文件的放置：
>
> 首先，它确保（在一般情况下）将**文件的数据块**分配到**与其 inode 相同的组**中；
>
> 其次， 它将位于同一目录中的所有文件，放在它们所在目录的柱面组中。

（1）实现函数fdgroup(int dev)，寻找分配数量少的柱面组（也就是说，会有很多自由inode）

（2）修改ialloc和balloc，使得它们能够将某个数据块/inode分配到某个特定的柱面组中

（3）修改IBLOCK，因为inode在磁盘上的分布不同了

（4）可能要修改bmap、writei，readi......

**(主要修改inode层以及与block有关的函数==>fs.h，fs.c)**

> 实现对大文件的支持
>
> OSTEP:前 12 个直接块与 inode 放在同一组中。每个后续的间接块，以及它指向的所有块都放在不同的组中。

（1）实现函数，动态监测某个inode所指向的文件的大小，一旦超过了若干块（例如12），启动大文件策略

（2）实现函数，对大文件的放置策略做特殊处理（写一个函数，调用修改后的ialloc与balloc实现大文件的放置策略）
