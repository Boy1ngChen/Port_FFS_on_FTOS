# FFS实现任务分解

### 1、分析

> 实现基于块组（block group）的磁盘组织结构，改进现有磁盘结构的性能，并验证其效果；

（1）修改磁盘布局（fs.h,struct superblock）

```
//Disk layout:原布局
[ boot block | super block | log | inode blocks | free bit map | data blocks] 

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

### 2、对比后需要修改的函数

(1)修改磁盘布局

```
//数据结构和宏（fs.h，mkfs.c，param.h......）
superblock
BGSIZE
FSSIZE
IGROUP
IBLOCK
BGROUP
BBLOCK
//函数
mkfs.c中的balloc与iappend
```

(2)文件与目录的放置策略(sysfile.c)

```
//函数
create（创建文件和目录）
int igno (int inum)
groupnum()
fdgroup()
balloc-->ballocg
bfree(修改)
iinit(修改)
ialloc-->iallocg
ilock(修改)
bmap(修改)
```

(3)对大文件的支持

思路：检测文件大小或修改**调用过writei的地方**
