#include <assert.h>
#include <fcntl.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

typedef uint8_t uchar;
typedef uint16_t ushort;
typedef uint32_t uint;

// this file should be compiled with normal gcc...

struct xv6_stat;
#define stat  xv6_stat  // avoid clash with host struct stat
#define sleep xv6_sleep

#include "../../fs/defines.h"
#include "../../fs/inode.h"

#ifndef static_assert
#define static_assert(a, b)                                                                        \
    do {                                                                                           \
        switch (0)                                                                                 \
        case 0:                                                                                    \
        case (a):;                                                                                 \
    } while (0)
#endif

#define BSIZE         BLOCK_SIZE
#define LOGSIZE       LOG_MAX_SIZE
#define NDIRECT       INODE_NUM_DIRECT
#define NINDIRECT     INODE_NUM_INDIRECT
#define DIRSIZ        FILE_NAME_MAX_LENGTH
#define IPB           (BSIZE / sizeof(InodeEntry))



// mkfs cache.c inode.c
SuperBlock sb;

// block group containing inode i
#define to_block_group_no(inode_no) ((inode_no-1) / (sb.inodes_per_block_group))

// starting block of block group containing inode i
#define to_start_block_no(inode_no) (sb.block_group_start + to_block_group_no(inode_no) * (sb.block_group_size))

// starting block of block group given block group number
#define to_block_group_start_block_no(block_group_no) ((sb.block_group_start) + block_group_no * (sb.block_group_size))

// block containing inode i
#define to_block_no(inode_no) (to_start_block_no(inode_no) + inode_no % (sb.inode_blocks_per_block_group))

// first inode of the given block group
#define first_inode(block_group_no) (block_group_no * (sb.inodes_per_block_group)+1)

// which group a block is in
#define in_block_group_no(block_no) ((block_no - (sb.block_group_start)) / (sb.block_group_size))

// block of free map containing bit for block b

#define bit_map_block_no(block_no) (in_block_group_no(block_no)*sb.block_group_size + sb.inode_blocks_per_block_group + ((block_no - (sb.block_group_meta)) % sb.block_group_size) / BIT_PER_BLOCK)

// offset bit inside bitmap block that contains bit for block b
#define bit_offset(block_no) ((block_no - sb.block_group_start - sb.block_group_meta) % BIT_PER_BLOCK)


#define NINODES 256 

// Disk layout:
//[ boot block | super block | log | [inode blocks | free bit map | data blocks] (group 0)
//	   							   | [inode blocks | free bit map | data blocks] (group 1)
//								   | [inode blocks | free bit map | data blocks] (group 2)
//| ... ]

int num_log_blocks = LOGSIZE;
int nmeta;            // Number of meta blocks (boot, sb, num_log_blocks, inode, bitmap)
int nblocks;          // blocks composing all block groups

int fsfd;
char zeroes[BSIZE];
uint freeinode = 1;
uint freeblock;

void balloc(int);
void wsect(uint, void *);
void winode(uint, struct dinode *);
void rinode(uint inum, struct dinode *ip);
void rsect(uint sec, void *buf);
uint ialloc(ushort type);
void iappend(uint inum, void *p, int n);

// convert to little-endian byte order
ushort xshort(ushort x) {
    ushort y;
    uchar *a = (uchar *)&y;
    a[0] = x;
    a[1] = x >> 8;
    return y;
}

uint xint(uint x) {
    uint y;
    uchar *a = (uchar *)&y;
    a[0] = x;
    a[1] = x >> 8;
    a[2] = x >> 16;
    a[3] = x >> 24;
    return y;
}

int main(int argc, char *argv[]) {
    int i, cc, fd;
    uint rootino, inum, off;
    struct dirent de;
    char buf[BSIZE];
    InodeEntry din;
    
    int ninodes = NINODES % NBLOCKGROUPS == 0 ? NINODES : NINODES - (NINODES % NBLOCKGROUPS); // round down to nearest mutiple of NBLOCKGROUPS
    int fssize = (FSSIZE - (2 + num_log_blocks)) % NBLOCKGROUPS == 0 ? FSSIZE : (FSSIZE - ((FSSIZE - (2 + num_log_blocks)) % NBLOCKGROUPS)); // round down
    int bgroup_size = (fssize - (2+num_log_blocks)) / NBLOCKGROUPS;
    int inode_blocks_per_bgroup = (((ninodes / NBLOCKGROUPS) - 1) / IPB) + 1;
    int bmap_blocks_per_bgroup = (((bgroup_size - inode_blocks_per_bgroup) - 1) / BIT_PER_BLOCK) + 1;
    int data_blocks_per_bgroup = bgroup_size - bmap_blocks_per_bgroup - inode_blocks_per_bgroup;

    static_assert(sizeof(int) == 4, "Integers must be 4 bytes!");

    if (argc < 2) {
        fprintf(stderr, "Usage: mkfs fs.img files...\n");
        exit(1);
    }

    assert((BSIZE % sizeof(struct dinode)) == 0);
    assert((BSIZE % sizeof(struct dirent)) == 0);

    fsfd = open(argv[1], O_RDWR | O_CREAT | O_TRUNC, 0666);
    if (fsfd < 0) {
        perror(argv[1]);
        exit(1);
    }

    // 1 fs block = 1 disk sector
    nmeta = 2 + num_log_blocks;
    nblocks = FSSIZE - nmeta;

    sb.num_blocks = xint(fssize);
    sb.num_data_blocks = xint(nblocks);  // blocks composing all block groups
    sb.num_inodes = xint(ninodes);
    sb.num_log_blocks = xint(num_log_blocks);
    sb.log_start = xint(2);

    sb.num_block_groups = xint(NBLOCKGROUPS);
    sb.block_group_start = xint(nmeta);
    sb.block_group_size = xint(bgroup_size);
    sb.inodes_per_block_group = xint(ninodes / NBLOCKGROUPS);
    sb.inode_blocks_per_block_group = xint(inode_blocks_per_bgroup);
    sb.bit_map_blocks_per_block_group = xint(bmap_blocks_per_bgroup);
    sb.data_blocks_per_block_group = xint(data_blocks_per_bgroup);
    sb.block_group_meta = xint(inode_blocks_per_bgroup + bmap_blocks_per_bgroup);

    printf("\nfs layout\n");
    printf("fssize = %d, num of all data blocks = %d, num of inodes =  %d\n", fssize, nblocks, ninodes);
    printf("nmeta %d (boot, super, log blocks %u)\n",nmeta, num_log_blocks);                    
    printf("num of block groups is %d, size of each group is: %d\n",NBLOCKGROUPS, bgroup_size);
    printf("inodes_per_bgroup is %d, inode_blocks_per_bgroup: %d\n",ninodes/NBLOCKGROUPS, inode_blocks_per_bgroup);
    printf("bmap_blocks_per_bgroup: %d, data_blocks_per_bgroup: %d\n",bmap_blocks_per_bgroup, data_blocks_per_bgroup);
    printf("group start = %d\n",sb.block_group_start);

    freeblock = nmeta + inode_blocks_per_bgroup + bmap_blocks_per_bgroup; // the first free block that we can allocate

    for (i = 0; i < FSSIZE; i++)
        wsect(i, zeroes);

    memset(buf, 0, sizeof(buf));
    memmove(buf, &sb, sizeof(sb));
    wsect(1, buf);

    rootino = ialloc(INODE_DIRECTORY);
    assert(rootino == ROOT_INODE_NO);

    bzero(&de, sizeof(de));
    de.inode_no = xshort(rootino);
    strcpy(de.name, ".");
    iappend(rootino, &de, sizeof(de));

    bzero(&de, sizeof(de));
    de.inode_no = xshort(rootino);
    strcpy(de.name, "..");
    iappend(rootino, &de, sizeof(de));

    for (i = 2; i < argc; i++) {
        char *path = argv[i];
        int j = 0;
        for (; *argv[i]; argv[i]++) {
            if (*argv[i] == '/')
                j = -1;
            j++;
        }
        argv[i] -= j;
        printf("input: '%s' -> '%s'\n", path, argv[i]);

        assert(index(argv[i], '/') == 0);

        if ((fd = open(path, 0)) < 0) {
            perror(argv[i]);
            exit(1);
        }

        // Skip leading _ in name when writing to file system.
        // The binaries are named _rm, _cat, etc. to keep the
        // build operating system from trying to execute them
        // in place of system binaries like rm and cat.
        if (argv[i][0] == '_')
            ++argv[i];

        inum = ialloc(INODE_REGULAR);

        bzero(&de, sizeof(de));
        de.inode_no = xshort(inum);
        strncpy(de.name, argv[i], DIRSIZ);
        iappend(rootino, &de, sizeof(de));

        while ((cc = read(fd, buf, sizeof(buf))) > 0)
            iappend(inum, buf, cc);

        close(fd);
    }

    // fix size of root inode dir
    rinode(rootino, &din);
    off = xint(din.num_bytes);
    off = ((off / BSIZE) + 1) * BSIZE;
    din.num_bytes = xint(off);
    winode(rootino, &din);

    //balloc(freeblock);

    exit(0);
}

void wsect(uint sec, void *buf) {
    if (lseek(fsfd, sec * BSIZE, 0) != sec * BSIZE) {
        perror("lseek");
        exit(1);
    }
    if (write(fsfd, buf, BSIZE) != BSIZE) {
        perror("write");
        exit(1);
    }
}

//MODIFIED
void winode(uint inum, struct dinode *ip) {
    char buf[BSIZE];
    uint bn;
    struct dinode *dip;
    
    bn = to_block_no(inum);
    int start = to_start_block_no(inum);
    printf("inum = %d,winode pos = %d\n",inum,bn);
    rsect(bn, buf);
    dip = ((struct dinode *)buf) + (inum % IPB);
    *dip = *ip;
    wsect(bn, buf);
}

//MODIFIED
void rinode(uint inum, struct dinode *ip) {
    char buf[BSIZE];
    uint bn;
    struct dinode *dip;

    bn = to_block_no(inum);
    rsect(bn, buf);
    dip = ((struct dinode *)buf) + (inum % IPB);
    *ip = *dip;
}

void rsect(uint sec, void *buf) {
    if (lseek(fsfd, sec * BSIZE, 0) != sec * BSIZE) {
        perror("lseek");
        exit(1);
    }
    if (read(fsfd, buf, BSIZE) != BSIZE) {
        perror("read");
        exit(1);
    }
}

void balloc(int used)
{
  uchar buf[BSIZE];
  int i;
  int groupused;
  int gno = 0;
  
  used -= (sb.block_group_meta + sb.block_group_start);
  while(used > 0) {
    groupused = used > sb.data_blocks_per_block_group ? sb.data_blocks_per_block_group:used;
    printf("balloc: first %d datablocks in group %d have been allocated\n", groupused, gno);
    assert(groupused <= sb.data_blocks_per_block_group);
    bzero(buf, BSIZE);
    for(i = 0; i < used; i++){
      buf[i/8] = buf[i/8] | (0x1 << (i%8));
    }
    printf("balloc: write bitmap block at sector %d\n", sb.block_group_start + sb.block_group_meta + gno*sb.block_group_size);
    wsect(sb.block_group_start + sb.block_group_meta + gno*sb.block_group_size, buf);

    gno ++;
    used -= groupused;
  }
}

uint ialloc(ushort type) {
    uint inum = freeinode++;
    struct dinode din;

    bzero(&din, sizeof(din));
    din.type = xshort(type);
    din.num_links = xshort(1);
    din.num_bytes = xint(0);
    winode(inum, &din);
    return inum;
}

#define min(a, b) ((a) < (b) ? (a) : (b))

void iappend(uint inum, void *xp, int n) {
    char *p = (char *)xp;
    uint fbn, off, n1;
    struct dinode din;
    char buf[BSIZE];
    uint indirect[NINDIRECT];
    uint x;

    rinode(inum, &din);
    off = xint(din.num_bytes);
    //printf("append inum %d at off %d sz %d\n", inum, off, n);
    
    while (n > 0) {
        fbn = off / BSIZE;
        assert(fbn < INODE_MAX_BLOCKS);
        if (fbn < NDIRECT) {
            if (xint(din.addrs[fbn]) == 0) {
                din.addrs[fbn] = xint(freeblock++);
            }
            x = xint(din.addrs[fbn]);
        } else {
            if (xint(din.indirect) == 0) {
                din.indirect = xint(freeblock++);
            }
            rsect(xint(din.indirect), (char *)indirect);
            if (indirect[fbn - NDIRECT] == 0) {
                indirect[fbn - NDIRECT] = xint(freeblock++);
                wsect(xint(din.indirect), (char *)indirect);
            }
            x = xint(indirect[fbn - NDIRECT]);
        }
        n1 = min(n, (fbn + 1) * BSIZE - off);
        rsect(x, buf);
        bcopy(p, buf + off - (fbn * BSIZE), n1);
        wsect(x, buf);
        n -= n1;
        off += n1;
        p += n1;
    }
    din.num_bytes = xint(off);
    winode(inum, &din);
}

