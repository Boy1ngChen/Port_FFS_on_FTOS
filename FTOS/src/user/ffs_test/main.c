#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <core/syscallno.h>
#include <fs/defines.h>

#define NUM_DIRS       4
#define SMALL_FILE_SZ  (2 * BLOCK_SIZE)   // 1 KB (2 blocks)
#define BIG_FILE_BLKS  40                 // 20 KB = 3 full 12-block chunks + 4 blocks
#define BIG_FILE_SZ    (BIG_FILE_BLKS * BLOCK_SIZE)

static int failures = 0;

static int bgstat(int group_no, struct bgstat *st) {
    return (int)syscall(SYS_bgstat, group_no, st);
}

static int fbgstat(const char *path, struct fbgstat *st) {
    return (int)syscall(SYS_fbgstat, path, st);
}

static void check(int cond, const char *label) {
    if (cond) {
        printf("  [PASS] %s\n", label);
    } else {
        printf("  [FAIL] %s\n", label);
        failures++;
    }
}

static int write_and_verify(const char *path, int total_bytes, unsigned char seed) {
    static unsigned char wbuf[BLOCK_SIZE];
    static unsigned char rbuf[BLOCK_SIZE];

    int fd = open(path, O_WRONLY | O_CREAT | O_TRUNC);
    if (fd < 0)
        return -1;

    int written = 0;
    while (written < total_bytes) {
        int chunk = total_bytes - written;
        if (chunk > BLOCK_SIZE)
            chunk = BLOCK_SIZE;
        for (int i = 0; i < chunk; i++)
            wbuf[i] = (unsigned char)((seed + written + i) & 0xff);
        if (write(fd, wbuf, (size_t)chunk) != chunk) {
            close(fd);
            return -1;
        }
        written += chunk;
    }
    close(fd);

    fd = open(path, O_RDONLY);
    if (fd < 0)
        return -1;

    int verified = 0;
    while (verified < total_bytes) {
        int chunk = total_bytes - verified;
        if (chunk > BLOCK_SIZE)
            chunk = BLOCK_SIZE;
        if (read(fd, rbuf, (size_t)chunk) != chunk) {
            close(fd);
            return -1;
        }
        for (int i = 0; i < chunk; i++) {
            unsigned char expected = (unsigned char)((seed + verified + i) & 0xff);
            if (rbuf[i] != expected) {
                close(fd);
                return -1;
            }
        }
        verified += chunk;
    }
    close(fd);
    return 0;
}

static void print_group_usage(const char *title, int count) {
    printf("  %s:\n", title);
    printf("    group  inodes  data_blocks\n");
    for (int g = 0; g < count; g++) {
        struct bgstat bg;
        if (bgstat(g, &bg) == 0 && (g < 8 || bg.allocated_inodes > 0 || bg.allocated_data_blocks > 0)) {
            printf("    G%-2u    %2u/8    %4u/2046\n",
                   bg.block_group_num, bg.allocated_inodes, bg.allocated_data_blocks);
        }
    }
}

int main(void) {
    const char *dirs[NUM_DIRS] = {"_ffs_d1", "_ffs_d2", "_ffs_d3", "_ffs_d4"};
    const char *small_files[5] = {
        "_ffs_d2/f1", "_ffs_d2/f2", "_ffs_d2/f3",
        "_ffs_d3/f1", "_ffs_d3/f2"
    };
    const int small_parent_idx[5] = {1, 1, 1, 2, 2};
    const char *big_file = "_ffs_d4/big.bin";

    struct bgstat before[NBLOCKGROUPS];
    for (int g = 0; g < NBLOCKGROUPS; g++)
        bgstat(g, &before[g]);

    printf("============================================================\n");
    printf("FTOS Fast File System (FFS) Interactive Verification Suite\n");
    printf("============================================================\n");
    printf("Disk layout: %d Block Groups | 2048 blks/group | 8 inodes/group\n", NBLOCKGROUPS);
    printf("Chunk size : %d direct blocks (%d KB) before rolling to next group\n\n",
           INODE_NUM_DIRECT, (INODE_NUM_DIRECT * BLOCK_SIZE) / 1024);

    /* ------------------------------------------------------------------ */
    printf("[1/4] Heuristic 1: Spread directories across least-busy groups\n");
    printf("  Why: Separate directory trees start in different groups so each\n");
    printf("       directory has local space for its own future files.\n");

    struct fbgstat dir_st[NUM_DIRS];
    int dirs_ok = 1;
    printf("  dir      inode  inode_group  data_group\n");
    for (int i = 0; i < NUM_DIRS; i++) {
        if (mkdir(dirs[i], 0) < 0 || fbgstat(dirs[i], &dir_st[i]) < 0) {
            printf("  ERROR creating/statting %s\n", dirs[i]);
            dirs_ok = 0;
            continue;
        }
        printf("  %-8s %5u  G%-10u  G%u\n",
               dirs[i], dir_st[i].inode_num, dir_st[i].inode_block_group_num,
               dir_st[i].num_data_blocks > 0 ? dir_st[i].data_block_bgroups[0] : 0);
        for (int j = 0; j < i; j++) {
            if (dir_st[i].inode_block_group_num == dir_st[j].inode_block_group_num)
                dirs_ok = 0;
        }
    }
    check(dirs_ok, "All 4 new directories landed in 4 distinct block groups");
    printf("\n");

    /* ------------------------------------------------------------------ */
    printf("[2/4] Heuristic 2: Keep files & data in their parent dir's group\n");
    printf("  Why: Files in the same directory are often read together; keeping\n");
    printf("       their inodes and data blocks nearby avoids long disk seeks.\n");

    int local_ok = 1;
    int integrity_ok = 1;
    printf("  path        parent_grp  inode  inode_grp  data_blocks\n");
    for (int i = 0; i < 5; i++) {
        if (write_and_verify(small_files[i], SMALL_FILE_SZ, (unsigned char)(10 + i)) < 0) {
            integrity_ok = 0;
        }
        struct fbgstat fst;
        if (fbgstat(small_files[i], &fst) < 0) {
            local_ok = 0;
            continue;
        }
        u32 pgrp = dir_st[small_parent_idx[i]].inode_block_group_num;
        printf("  %-11s G%-9u  %5u  G%-8u  [",
               small_files[i], pgrp, fst.inode_num, fst.inode_block_group_num);
        if (fst.inode_block_group_num != pgrp || fst.num_data_blocks != 2)
            local_ok = 0;
        for (u32 b = 0; b < fst.num_data_blocks; b++) {
            printf("%sG%u", b ? ", " : "", fst.data_block_bgroups[b]);
            if (fst.data_block_bgroups[b] != pgrp)
                local_ok = 0;
        }
        printf("]\n");
    }
    check(local_ok, "All 5 files placed inode + data blocks in parent's block group");
    check(integrity_ok, "All 5 files passed byte-for-byte readback verification");
    printf("\n");

    /* ------------------------------------------------------------------ */
    printf("[3/4] Heuristic 3: Spread large files in 12-block (6 KB) chunks\n");
    printf("  Why: One large file must not fill its home group and crowd out\n");
    printf("       sibling files; FFS rolls to the next group every 12 blocks.\n");

    int big_data_ok = (write_and_verify(big_file, BIG_FILE_SZ, 0x5a) == 0);
    struct fbgstat bst;
    int chunk_ok = 0;
    if (fbgstat(big_file, &bst) == 0) {
        u32 home = bst.inode_block_group_num;
        chunk_ok = (home == dir_st[3].inode_block_group_num) && (bst.num_data_blocks == BIG_FILE_BLKS);
        printf("  %s (%d bytes, %u blocks, inode #%u in G%u):\n",
               big_file, BIG_FILE_SZ, bst.num_data_blocks, bst.inode_num, home);

        u32 start = 0;
        while (start < bst.num_data_blocks) {
            u32 grp = bst.data_block_bgroups[start];
            u32 end = start;
            while (end + 1 < bst.num_data_blocks && bst.data_block_bgroups[end + 1] == grp)
                end++;
            printf("    blocks %2u..%-2u (%2u blks) -> G%u\n",
                   start, end, end - start + 1, grp);
            start = end + 1;
        }

        for (u32 i = 0; i < bst.num_data_blocks; i++) {
            u32 expected_grp = (home + (i / INODE_NUM_DIRECT)) % NBLOCKGROUPS;
            if (bst.data_block_bgroups[i] != expected_grp)
                chunk_ok = 0;
        }
    }
    check(chunk_ok, "40 blocks chunked cleanly across 4 consecutive groups (12+12+12+4)");
    check(big_data_ok, "20 KB large file passed byte-for-byte readback verification");
    printf("\n");

    /* ------------------------------------------------------------------ */
    printf("[4/4] Block group usage snapshot & cleanup reclamation\n");
    print_group_usage("Before cleanup (with all test dirs & files on disk)", 10);

    int rm_ok = 1;
    if (unlink(big_file) < 0)
        rm_ok = 0;
    for (int i = 0; i < 5; i++) {
        if (unlink(small_files[i]) < 0)
            rm_ok = 0;
    }
    for (int i = 0; i < NUM_DIRS; i++) {
        if (unlink(dirs[i]) < 0)
            rm_ok = 0;
    }

    int reclaim_ok = rm_ok;
    for (int g = 0; g < NBLOCKGROUPS; g++) {
        struct bgstat after;
        if (bgstat(g, &after) < 0 ||
            after.allocated_inodes != before[g].allocated_inodes ||
            after.allocated_data_blocks != before[g].allocated_data_blocks) {
            reclaim_ok = 0;
        }
    }
    print_group_usage("After cleanup (all test inodes & blocks reclaimed)", 10);
    check(reclaim_ok, "All test inodes & data blocks reclaimed cleanly (repeatable)");

    printf("\n============================================================\n");
    if (failures == 0) {
        printf("RESULT: ALL CHECKS PASSED (0 failures)\n");
        printf("============================================================\n");
        exit(0);
    } else {
        printf("RESULT: %d CHECK(S) FAILED\n", failures);
        printf("============================================================\n");
        exit(1);
    }
}
