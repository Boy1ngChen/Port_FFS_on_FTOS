# 在FTOS上实现FFS快速文件系统

### 简介

(1)xv6-ffs-master:在xv6-x86上实现FFS(Github上找的)

(2)xv6:在xv6-x86上实现FFS(Github上找的)(更全面，有测试代码)

(3)xv6-riscv:在xv6-riscv上实现FFS(参考2实现的，稍微改了一下。FTOS跟它很像)

(4)FTOS:已完成，参考xv6文件夹下的实现。

### 进度

8.3 

（1）配置好GitHub进行版本管理；

（2）找到供参考的ffs on xv6

（3）配置好vscode调试xv6环境，准备深入学习xv6文件系统

8.4

（1）阅读与调试xv6代码到日志层

8.7

（1）完成xv6文件系统源码的调试与阅读

（2）分解ffs实现的任务

（3）对比学习xv6-ffs与xv6-riscv代码

8.8

（1）学习理解xv6-ffs，分析需要改的内容，开始coding（任务：将ffs移植到xv6上）

（2）目标：修改磁盘布局为block group

8.9

（1）成功修改磁盘布局为block group

（2）分析从main到第一个用户程序

（3）分析要实现按块组分配文件与目录，需要修改的函数

8.10

（1）完成按块组分配文件与目录的修改，调试运行通过

8.11

（1）完成vm虚拟机硬盘扩容

8.13

（1）分析Makefile信息，了解FTOS大致情况

（2）配置vscode调试FTOS开发环境（失败，先用printf调试吧......）

（3）分析需要修改的部分

9.4

（1）阅读分析FTOS源码，与组员讨论

（2）将xv6用户程序cat、echo移植到FTOS

9.5

（1）与组员一起讨论,在FTOS上实现FFS的三个功能

（2）将ls移植到FTOS，实现sys_unlinkat，移植rm（出错）

9.6

​	修改了一些关于inode和bitmap的宏

9.7

（1）调试解决openat出错的问题

（2）编写FFS三个特征的功能测试代码
