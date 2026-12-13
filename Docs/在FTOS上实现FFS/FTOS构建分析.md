# FTOS构建分析

### 1、cmake信息

```bash
user@ubuntu:~/Desktop/lib14/build$ cmake ..
-- The C compiler identification is GNU 9.4.0
-- The ASM compiler identification is GNU
-- Found assembler: /usr/bin/cc
-- Detecting C compiler ABI info
-- Detecting C compiler ABI info - done
-- Check for working C compiler: /usr/bin/cc - skipped
-- Detecting C compile features
-- Detecting C compile features - done
QEMU version: 5.1.0. Use raspi3.
-- Configuring done (0.6s)
-- Generating done (0.0s)
-- Build files have been written to: /home/user/Desktop/lib14/build
```



### 2、make qemu输出

```bash
user@ubuntu:~/Desktop/lib14/build$ make qemu
[  1%] Built target init-libc
[  3%] Compiling musl...
make[4]: 进入目录“/home/user/Desktop/lib14/libc”
make[4]: 对“all”无需做任何事。
make[4]: 离开目录“/home/user/Desktop/lib14/libc”
[  3%] Built target libc
[  4%] Building C object src/user/CMakeFiles/sh.dir/sh/main.c.o
[  6%] Linking C executable sh
[  6%] Built target sh
[  8%] Building C object src/user/CMakeFiles/init.dir/init/main.c.o
[  9%] Linking C executable init
[  9%] Built target init
[  9%] Built target user_binaries
[ 11%] Generating mkfs
[ 11%] Built target mkfs
[ 12%] Generating fs.img
nmeta 92 (boot, super, log blocks 63 inode blocks 26, bitmap blocks 1) blocks 908 total 1000
input: 'init' -> 'init'
input: 'sh' -> 'sh'
balloc: first 198 blocks have been allocated
balloc: write bitmap block at sector 91
[ 12%] Built target fs-image
[ 14%] Building C object src/fs/CMakeFiles/fs.dir/block_device.c.o
[ 16%] Building C object src/fs/CMakeFiles/fs.dir/cache.c.o
[ 17%] Building C object src/fs/CMakeFiles/fs.dir/file.c.o
[ 19%] Building C object src/fs/CMakeFiles/fs.dir/fs.c.o
[ 20%] Building C object src/fs/CMakeFiles/fs.dir/inode.c.o
[ 22%] Linking C static library libfs.a
[ 22%] Built target fs
[ 24%] Building C object src/aarch64/CMakeFiles/aarch64.dir/intrinsic.c.o
[ 25%] Building C object src/aarch64/CMakeFiles/aarch64.dir/kernel_pt.c.o
[ 27%] Linking C static library libaarch64.a
[ 27%] Built target aarch64
[ 29%] Building ASM object src/asm/CMakeFiles/asm.dir/exception_vector.S.o
[ 30%] Building ASM object src/asm/CMakeFiles/asm.dir/swtch.S.o
[ 32%] Building ASM object src/asm/CMakeFiles/asm.dir/trap.S.o
[ 33%] Linking ASM static library libasm.a
[ 33%] Built target asm
[ 35%] Building C object src/common/CMakeFiles/common.dir/bitmap.c.o
[ 37%] Building C object src/common/CMakeFiles/common.dir/defines.c.o
[ 38%] Building C object src/common/CMakeFiles/common.dir/format.c.o
[ 40%] Building C object src/common/CMakeFiles/common.dir/list.c.o
[ 41%] Building C object src/common/CMakeFiles/common.dir/rc.c.o
[ 43%] Building C object src/common/CMakeFiles/common.dir/spinlock.c.o
[ 45%] Building C object src/common/CMakeFiles/common.dir/string.c.o
[ 46%] Linking C static library libcommon.a
[ 46%] Built target common
[ 48%] Building C object src/core/CMakeFiles/core.dir/arena.c.o
[ 50%] Building C object src/core/CMakeFiles/core.dir/char_device.c.o
[ 51%] Building C object src/core/CMakeFiles/core.dir/console.c.o
[ 53%] Building C object src/core/CMakeFiles/core.dir/container.c.o
[ 54%] Building C object src/core/CMakeFiles/core.dir/exec.c.o
[ 56%] Building C object src/core/CMakeFiles/core.dir/physical_memory.c.o
[ 58%] Building C object src/core/CMakeFiles/core.dir/proc.c.o
[ 59%] Building C object src/core/CMakeFiles/core.dir/sched.c.o
[ 61%] Building C object src/core/CMakeFiles/core.dir/sched_simple.c.o
[ 62%] Building C object src/core/CMakeFiles/core.dir/sleeplock.c.o
[ 64%] Building C object src/core/CMakeFiles/core.dir/syscall.c.o
[ 66%] Building C object src/core/CMakeFiles/core.dir/sysfile.c.o
[ 67%] Building C object src/core/CMakeFiles/core.dir/sysproc.c.o
[ 69%] Building C object src/core/CMakeFiles/core.dir/sysproc_my.c.o
[ 70%] Building C object src/core/CMakeFiles/core.dir/trap.c.o
[ 72%] Building C object src/core/CMakeFiles/core.dir/virtual_memory.c.o
[ 74%] Linking C static library libcore.a
[ 74%] Built target core
[ 75%] Building C object src/driver/CMakeFiles/driver.dir/clock.c.o
[ 77%] Building C object src/driver/CMakeFiles/driver.dir/interrupt.c.o
[ 79%] Building C object src/driver/CMakeFiles/driver.dir/mbox.c.o
[ 80%] Building C object src/driver/CMakeFiles/driver.dir/sd.c.o
[ 82%] Building C object src/driver/CMakeFiles/driver.dir/uart.c.o
[ 83%] Linking C static library libdriver.a
[ 83%] Built target driver
[ 85%] Building ASM object src/user/CMakeFiles/user.dir/init.S.o
[ 87%] Building ASM object src/user/CMakeFiles/user.dir/loop.S.o
[ 88%] Linking ASM static library libuser.a
[ 88%] Built target user
[ 90%] Building C object src/CMakeFiles/kernel8.elf.dir/main.c.o
[ 91%] Building ASM object src/CMakeFiles/kernel8.elf.dir/start.S.o
[ 93%] Linking C executable kernel8.elf
[ 93%] Built target kernel8.elf
[ 95%] Generating kernel8.asm
[ 96%] Generating kernel8.hdr
[ 98%] Generating kernel8.img
[ 98%] Built target kernel
[100%] Generating sd.img
> dd if=/dev/zero of=/home/user/Desktop/lib14/build/boot/boot.img seek=131071 bs=512 count=1
记录了1+0 的读入
记录了1+0 的写出
512字节已复制，0.000270023 s，1.9 MB/s
> mkfs.vfat -F 32 -s 1 /home/user/Desktop/lib14/build/boot/boot.img
mkfs.fat 4.1 (2017-01-24)
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img /home/user/Desktop/lib14/build/src/kernel8.img ::kernel8.img;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img armstub8-rpi4.bin ::armstub8-rpi4.bin;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img bootcode.bin ::bootcode.bin;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img config.txt ::config.txt;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img COPYING.linux ::COPYING.linux;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img fixup_cd.dat ::fixup_cd.dat;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img fixup.dat ::fixup.dat;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img fixup4.dat ::fixup4.dat;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img fixup4cd.dat ::fixup4cd.dat;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img LICENCE.broadcom ::LICENCE.broadcom;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img start_cd.elf ::start_cd.elf;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img start.elf ::start.elf;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img start4.elf ::start4.elf;
> mcopy -i /home/user/Desktop/lib14/build/boot/boot.img start4cd.elf ::start4cd.elf;
> dd if=/dev/zero of=/home/user/Desktop/lib14/build/boot/sd.img seek=262143 bs=512 count=1
记录了1+0 的读入
记录了1+0 的写出
512字节已复制，0.000161403 s，3.2 MB/s
> printf "2048, 65536K, c,\n133120, 64512K, L,\n" | sfdisk /home/user/Desktop/lib14/build/boot/sd.img
请检查现在是不是有人在使用此磁盘... 好的

Disk /home/user/Desktop/lib14/build/boot/sd.img：128 MiB，134217728 字节，262144 个扇区
单元：扇区 / 1 * 512 = 512 字节
扇区大小(逻辑/物理)：512 字节 / 512 字节
I/O 大小(最小/最佳)：512 字节 / 512 字节

>>> 创建了一个磁盘标识符为 0xd8b25613 的新 DOS 磁盘标签。
/home/user/Desktop/lib14/build/boot/sd.img1: 创建了一个新分区 1，类型为“W95 FAT32 (LBA)”，大小为 64 MiB。
/home/user/Desktop/lib14/build/boot/sd.img2: 创建了一个新分区 2，类型为“Linux”，大小为 63 MiB。
/home/user/Desktop/lib14/build/boot/sd.img3: 完成。

新状况：
磁盘标签类型：dos
磁盘标识符：0xd8b25613

设备                                        启动   起点   末尾   扇区 大小 Id 类型
/home/user/Desktop/lib14/build/boot/sd.img1        2048 133119 131072  64M  c W95 
/home/user/Desktop/lib14/build/boot/sd.img2      133120 262143 129024  63M 83 Linu

分区表已调整。
正在同步磁盘。
> dd if=/home/user/Desktop/lib14/build/boot/boot.img of=/home/user/Desktop/lib14/build/boot/sd.img seek=2048 conv=notrunc
记录了131072+0 的读入
记录了131072+0 的写出
67108864字节（67 MB，64 MiB）已复制，0.720705 s，93.1 MB/s
> dd if=/home/user/Desktop/lib14/build/src/user/fs.img of=/home/user/Desktop/lib14/build/boot/sd.img seek=133120 conv=notrunc
记录了1000+0 的读入
记录了1000+0 的写出
512000字节（512 kB，500 KiB）已复制，0.00266911 s，192 MB/s
[100%] Built target sd-image
In test
Test_Map_Region Pass!
arena_test begin.
init_arena okay.
allocate_object okay.
free_object okay.
re-allocate_object okay.
clear_arena okay.
- mbox write: 0x3eff9d78
- mbox_read: 0x3eff9d78
- clock rate 50000000
- SD base clock rate from mailbox: 50000000.
- sdInit: reset the card
- Divisor selected = 104, pow 2 shift count = 6
- EMMC: Set clock, status 0x1ff0000 CONTROL1: 0xe6807
- Send IX_GO_IDLE_STATE command
- sdSendCommandA response: 0
- EMMC: Sending ACMD41 SEND_OP_COND status 1ff0000
- Divisor selected = 2, pow 2 shift count = 0
- EMMC: Set clock, status 0x1ff0000 CONTROL1: 0xe0207
- EMMC: SD Card Type 2 SC 128Mb UHS-I 0 mfr 170 'XY:QEMU!' r0.1 2/2006, #deadbeef RCA 4567
0x20800
0x1f800
mknodat: path 'console', major:minor 1:1
init: starting sh
sh: argv[0] = 'sh'
sh: testenv = 'FROM_INIT'
$ 
```

分析：可以看到，目前的FTOS是完整拥有shell框架的，只是没有实现任何shell命令。

![image-20230813141635473](../figs/ftos-ffs-1.png)

