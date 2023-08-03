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

1、disk层（virtio.h，virtio_disk.c)

重要接口：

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

