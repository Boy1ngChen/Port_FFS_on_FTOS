#include <fs/block_device.h>
#include <fs/cache.h>
#include <fs/defines.h>
#include <fs/fs.h>
#include <fs/inode.h>

static const BlockCache *cache;

void init_filesystem() {
    init_block_device();
    const SuperBlock *sblock = get_super_block();
    init_bcache(sblock, &block_device);
    init_inodes(sblock, &bcache);
    
    printf("\n-------------------print fs layout----------------------\n");
    printf("num_blocks: %d\nnum_log_blocks: %d\nlog_start: %d\nnum_data_blocks: %d\nnum_inodes: %d\n", 
        sblock->num_blocks, 
        sblock->num_log_blocks, 
        sblock->log_start, 
        sblock->num_data_blocks, 
        sblock->num_inodes);
    printf("\n");
    printf("num_block_groups: %d\nblock_group_size: %d\nblock_group_start: %d\ninodes_per_block_group: %d\ninode_blocks_per_block_group: %d\nbit_map_blocks_per_block_group: %d\ndata_blocks_per_block_group: %d\nblock_group_meta: %d\n", 
        sblock->num_block_groups,
        sblock->block_group_size,
        sblock->block_group_start,
        sblock->inodes_per_block_group,
        sblock->inode_blocks_per_block_group,
        sblock->bit_map_blocks_per_block_group,
        sblock->data_blocks_per_block_group,
        sblock->block_group_meta);
    printf("-------------------print fs layout----------------------\n\n");
}
