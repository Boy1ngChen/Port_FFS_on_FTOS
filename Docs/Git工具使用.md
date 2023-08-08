# Git工具使用

在Windows下使用Git远程连接GitHub仓库

### 1、下载并配置Git on Windows

下载git on Windows，将Download/Git/bin加入用户环境变量，将Git/cmd与Git/bin加入系统环境变量

![image-20230803102857151](.\FS_Port_exercise\Docs\figures\11.png)

### 2、创建本地仓库并提交项目

在本地创建一个文件夹，如Repository，右键打开Open Git Bash Here

![image-20230803103038132](./figures/12.png)

在bash中依次输入：

```
git init
git add .  #将文件夹中所有内容加入本地仓库，也可以git add [文件路径]加入某个文件，删除是git rm [-r] [文件名]
git commit -m "commit(对本次提交的说明)"  # 提交对本地仓库的更改
```

### 3、连接GitHub上的远程仓库

注册GitHub账号

打开Git Bash窗口，输入命令 `ssh-keygen -t rsa -C "你的注册邮箱"`，创建并配置SSH密钥。

![img](./figures/13.png)

执行命令后，会提示相关信息，我们只需要一直回车即可。执行完毕之后，我们可以切回到目录中，可以发现已经生成了id_rsa、id_rsa.pub文件。

![img](./figures/14.png)

将密钥添加添加到Github中:

![img](./figures/15.png)

然后复制id_rsa.pub文件里面的内容，粘贴到Key区域中即可。

![img](./figures/16.png)

添加成功之后即可显示

![img](./figures/17.png)

然后我们再切换到Git Bash窗口中，看看能不能连接上Github，显示successfully则表示连接成功！

```
ssh -T git@github.com  # 测试能否连通GitHub网站
```

![image-20230803104524004](./figures/18.png)

在GitHub上新建一个仓库，记录仓库地址（应该是SSH地址）

![img](./figures/19.png)

输入下面的命令，建立推送时的连接桥梁：

```
git remote add origin [仓库地址] #建立本地仓库与远程仓库的连接
                                #仓库地址例如git@github.com:Yingzi2021/FFS-on-FTOS.git
```

输入指令 ，将本地仓库推送到服务器

```
git push -u origin [分支名] # 如 master
```

> 关于-u参数的解释
>
> 简单来说使用git push -u origin master以后就可以直接使用不带别的参数的git pull从之前push到的分支来pull。更详细的解说请参看StackOverflow：[http://stackoverflow.com/quest](https://link.zhihu.com/?target=http%3A//stackoverflow.com/questions/5697750/what-exactly-does-the-u-do-git-push-u-origin-master-vs-git-push-origin-ma)

![](./figures/20.png)

此后就可以在GitHub上看到我们提交的代码啦！

![image-20230803105713734](./figures/21.png)

### 4、版本回滚

首先，找到想要回退到某个版本的版本号，查看版本号的命令为`git log`，例如

![image-20230803105923321](./figures/22.png)

如上图所示，找到想要回退的版本号之后，在本地 Git 仓库执行如下命令：

```
git reset --hard [版本号]或者git reset --soft [版本号]
```

对于上述两条命令，仅有--hard和--soft参数的不同，两者的区别是：

--hard，抛弃当前工作区的修改
--soft，回退到之前的版本，但保留当前工作区的修改，可以重新提交
执行完本地回滚之后，还需要执行如下命令，同步远端的内容：

```
git push origin [分支名]
```

在执行上述命令的时候，可能会提示本地的版本落后于远端的版本，因此我们还需要在上述命令中加上--force参数：

```
git push origin [分支名] --force
```

到这里，我们就可以把本地和远端的代码都回退到某一个指定的版本了。



### 5、多人协作开发

情景：学习完xv6文件系统的基本实现后，我准备一边在Windows下写Docs，一边在虚拟机上写代码+调试，所以在虚拟机上也加了一个ssh的key，连接上了远程仓库，fork了一个代码。但是当我改了一些东西准备push的时候，竟然报错了

```
$ git push origin master
To git@github.com:qzmly100/repository-.git
! [rejected] master -> master (fetch first)
error: failed to push some refs to 'git@github.com:qzmly100/repository-.git'
hint: Updates were rejected because the remote contains work that you do
hint: not have locally. This is usually caused by another repository pushing
hint: to the same ref. You may want to first integrate the remote changes
hint: (e.g., 'git pull ...') before pushing again.
hint: See the 'Note about fast-forwards' in 'git push --help' for details.
```

上网查询后发现这是因为在不同的机器上做了提交。

> 远程分支上存在本地分支中不存在的提交，往往是多人协作开发过程中遇到的问题，可以先`fetch`再`merge`，也就是`pull`，把远程分支上的提交合并到本地分支之后再`push`。
>
> 如果你确定远程分支上那些提交都不需要了，那么直接`git push origin master -f`，强行让本地分支覆盖远程分支。

`git pull` 命令用于从远程获取代码并合并本地的版本。

`git pull` 其实就是 `git fetch` 和 `git merge FETCH_HEAD` 的简写。

命令格式如下：

```
git pull <远程主机名> <远程分支名>:<本地分支名>
```

**实例**

将远程主机 origin 的 master 分支拉取过来，与本地的 brantest 分支合并。

```
git pull origin master:brantest
```

如果远程分支是与当前分支合并，则冒号后面的部分可以省略。

```
git pull origin master
```

上面命令表示，取回 origin/master 分支，再与本地的 brantest 分支合并。

### 6、总结常用命令

```
git add [文件路径]
git commit -m "提交时的说明"
git push origin [分支名]
git pull origin master
git reset --soft [版本号]
git push origin [分支名] --force
```

