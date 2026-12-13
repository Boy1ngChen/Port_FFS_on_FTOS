#pragma once

#ifndef DEFINES_H
#define DEFINES_H
#include <common/defines.h>

/**
 * this file contains on-disk representations of primitives in our filesystem.
 */

#define BLOCK_SIZE 512

// maximum number of distinct block numbers can be recorded in the log header.
#define LOG_MAX_SIZE ((BLOCK_SIZE - sizeof(usize)) / sizeof(usize))

#define INODE_NUM_DIRECT   12
#define INODE_NUM_INDIRECT (BLOCK_SIZE / sizeof(u32))
#define INODE_PER_BLOCK    (BLOCK_SIZE / sizeof(InodeEntry))
#define INODE_MAX_BLOCKS   (INODE_NUM_DIRECT + INODE_NUM_INDIRECT)
#define INODE_MAX_BYTES    (INODE_MAX_BLOCKS * BLOCK_SIZE)

// the maximum length of file names, including trailing '\0'.
#define FILE_NAME_MAX_LENGTH 14

// inode types:
#define INODE_INVALID   0
#define INODE_DIRECTORY 1
#define INODE_REGULAR   2  // regular file
#define INODE_DEVICE    3

typedef u16 InodeType;

#define BIT_PER_BLOCK (BLOCK_SIZE * 8)

// Disk layout:
//[ boot block | super block | log | [inode blocks | free bit map | data blocks] (group 0)
//	   							   | [inode blocks | free bit map | data blocks] (group 1)
//								   | [inode blocks | free bit map | data blocks] (group 2)
//| ... ]
// `mkfs` generates the super block and builds an initial filesystem. The
// super block describes the disk layout.
typedef struct {
    u32 num_blocks;  // total number of blocks in filesystem.
    u32 num_data_blocks;   // blocks composing all block groups
    u32 num_inodes;
    u32 num_log_blocks;  // number of blocks for logging, including log header.
    u32 log_start;       // the first block of logging area.
    // u32 inode_start;     // the first block of inode area.
    // u32 bitmap_start;    // the first block of bitmap area.

    u32 num_block_groups;   // number of block groups
    u32 block_group_start;  // block number of the first block of the first block group
    u32 block_group_size;   // size of a block group
    u32 inodes_per_block_group;
    u32 inode_blocks_per_block_group;
    u32 bit_map_blocks_per_block_group;
    u32 data_blocks_per_block_group;
    u32 block_group_meta; // Number of blocks for metadata per block group = inode_blocks_per_block_group + bit_map_blocks_per_block_group
} SuperBlock;

// SuperBlock sb;

// FOR TEST
// Used to hold information about a block group to be used with system call bgstat().
struct bgstat {
    u32 block_group_num;         // Block group number
    u32 first_block_num; // Number of first block in this block group
    u32 allocated_inodes; // Number of allocated inodes in this block group
    u32 allocated_data_blocks; // Number of allocated data blocks in this block group
};

// Used to hold information about a file's blocks to be used with system call fbgstat().
struct fbgstat {
    u32 inode_num;          // Inode number
    u32 inode_block_group_num;   // Block group number that the inode belongs to
    u32 num_data_blocks;   // Number of data blocks allocated for this file
    u32 data_block_bgroups[INODE_NUM_DIRECT + INODE_NUM_INDIRECT]; // Block group number of each data block in this group.
};

// `type == INODE_INVALID` implies this inode is free.
typedef struct dinode {
    InodeType type;
    u16 major;                    // major device id, for INODE_DEVICE only.
    u16 minor;                    // minor device id, for INODE_DEVICE only.
    u16 num_links;                // number of hard links to this inode in the filesystem.
    u32 num_bytes;                // number of bytes in the file, i.e. the size of file.
    u32 addrs[INODE_NUM_DIRECT];  // direct addresses/block numbers.
    u32 indirect;                 // the indirect address block.
} InodeEntry;

// the block pointed by `InodeEntry.indirect`.
typedef struct {
    u32 addrs[INODE_NUM_INDIRECT];
} IndirectBlock;

// directory entry. `inode_no == 0` implies this entry is free.
typedef struct dirent {
    u16 inode_no;
    char name[FILE_NAME_MAX_LENGTH];
} DirEntry;

typedef struct {
    usize num_blocks;
    usize block_no[LOG_MAX_SIZE];
} LogHeader;

// mkfs only
// #define FSSIZE 1000  // Size of file system in blocks
#define LOGSIZE       LOG_MAX_SIZE
#define FSSIZE       ((2048*32)+2+LOGSIZE)  // size of file system in blocks
#define NBLOCKGROUPS 32  // number of block groups in the fs.
// block group size = (FSSIZE - 2 - 30) / NBLOCKGROUPS
// nmeta 123 (boot, super, log blocks 30 inode blocks 26, bitmap blocks 65) blocks 262053 total 262176

// Shared FFS block-group layout helpers (used by kernel fs layer and host mkfs).
static INLINE usize ffs_inode_group(const SuperBlock *sb, usize inode_no) {
    return (inode_no - 1) / sb->inodes_per_block_group;
}

static INLINE usize ffs_group_start(const SuperBlock *sb, usize group_no) {
    return sb->block_group_start + group_no * sb->block_group_size;
}

static INLINE usize ffs_group_first_inode(const SuperBlock *sb, usize group_no) {
    return group_no * sb->inodes_per_block_group + 1;
}

static INLINE usize ffs_inode_block(const SuperBlock *sb, usize inode_no) {
    usize group_no = ffs_inode_group(sb, inode_no);
    usize group_idx = (inode_no - 1) % sb->inodes_per_block_group;
    return ffs_group_start(sb, group_no) + group_idx / INODE_PER_BLOCK;
}

static INLINE usize ffs_inode_offset(const SuperBlock *sb, usize inode_no) {
    usize group_idx = (inode_no - 1) % sb->inodes_per_block_group;
    return group_idx % INODE_PER_BLOCK;
}

static INLINE usize ffs_block_group(const SuperBlock *sb, usize block_no) {
    return (block_no - sb->block_group_start) / sb->block_group_size;
}

static INLINE usize ffs_group_bitmap_block(const SuperBlock *sb, usize group_no, usize bmap_idx) {
    return ffs_group_start(sb, group_no) + sb->inode_blocks_per_block_group + bmap_idx;
}

static INLINE usize ffs_group_data_start(const SuperBlock *sb, usize group_no) {
    return ffs_group_start(sb, group_no) + sb->block_group_meta;
}

static INLINE usize ffs_bitmap_block(const SuperBlock *sb, usize block_no) {
    usize group_no = ffs_block_group(sb, block_no);
    usize data_off = block_no - ffs_group_data_start(sb, group_no);
    return ffs_group_bitmap_block(sb, group_no, data_off / BIT_PER_BLOCK);
}

static INLINE usize ffs_bitmap_offset(const SuperBlock *sb, usize block_no) {
    usize group_no = ffs_block_group(sb, block_no);
    usize data_off = block_no - ffs_group_data_start(sb, group_no);
    return data_off % BIT_PER_BLOCK;
}

#endif
