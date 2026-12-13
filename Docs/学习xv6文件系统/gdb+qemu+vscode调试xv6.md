# gdb+vscode+qemu调试xv6

### 0、前提：已经配置好gdb远程连接qemu，调试xv6源码

![gdb+qemu调试内核（docker同）](../figs/xv6-study-gdb+qemu调试内核（docker同）.jpg)

### 1、在Ubuntu20.04上下载VSCode

1、从vscode官网下载最新版本，deb包下载地址：[https://code.visualstudio.com/](https://link.zhihu.com/?target=https%3A//code.visualstudio.com/)

2、cd 到存储deb包的文件夹下

3、安装：dpkg -i [安装包]

4、在终端输入`code`打开vscode

### 2、配置VSCode

1、安装拓展`C/C++`

2、添加默认编译器为riscv64-unknown-elf-gcc，打开代码所在的文件夹

3、找到.vscode文件夹，添加两个配置文件（点击“运行”自动弹出.vscode文件夹）

launch.json

```
// xv6-riscv/.vscode/launch.json
{
    "version": "0.2.0",
    "configurations": [
        {
            "name": "xv6debug",
            "type": "cppdbg",
            "request": "launch",
            "program": "${workspaceFolder}/kernel/kernel",
            "stopAtEntry": true,
            "cwd": "${workspaceFolder}",
            "miDebuggerServerAddress": "127.0.0.1:26000", //见.gdbinit 中 target remote xxxx:xx
            "miDebuggerPath": "/usr/bin/gdb-multiarch",   // where the gdb-multiarch
            "MIMode": "gdb",
            "preLaunchTask": "xv6build"
        }
    ]
}
```

tasks.json

```
// xv6-riscv/.vscode/tasks.json
{
    "version": "2.0.0",
    "tasks": [
        {
            "label": "xv6build",
            "type": "shell",
            "isBackground": true,
            "command": "make qemu-gdb",
            "problemMatcher": [
                {
                    "pattern": [
                        {
                            "regexp": ".",
                            "file": 1,
                            "location": 2,
                            "message": 3
                        }
                    ],
                    "background": {
                        "beginsPattern": ".*Now run 'gdb' in another window.",
                        // 要对应编译成功后,一句echo的内容. 此处对应 Makefile Line:170
                        "endsPattern": "."
                    }
                }
            ]
        }
    ]
}
```

4、找到./xv6-riscv下的隐藏文件(ls -a).gdbinit(运行make qemu-gdb自动生成的)，注释掉target remote 127.0.0.1:26000

```
set confirm off
set architecture riscv:rv64
@REM target remote 127.0.0.1:26000 
symbol-file kernel/kernel
set disassemble-next-line auto
set riscv use-compressed-breakpoints yes
```

@REM就是该文件中的注释符号。

5、F5开始调试！

![image-20230803160945556](../figs/xv6-study-vscode调试内核.png)
