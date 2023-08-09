// On-disk file system format.
// Both the kernel and user programs use this header file.


#define ROOTINO  1   // root i-number
#define BSIZE 1024  // block size

// Disk layout:
//[ boot block | super block | log | [inode blocks | free bit map | data blocks] (group 0)
//	   							 | [inode blocks | free bit map | data blocks] (group 1)
//								   | [inode blocks | free bit map | data blocks] (group 2)
//| ... ]

// mkfs computes the super block and builds an initial file system. The
// super block describes the disk layout:
struct superblock {
  uint magic;        // Must be FSMAGIC
  uint size;         // Size of file system image (blocks)

  uint logstart;     // Block number of first log block
  uint nlog;         // Number of log blocks

  uint groupstart;   // Block number of the first block in the first group
  uint ngroups;      // Number of total group blocks 
  uint groupnum;     // Number of groups.
  
  uint inode_off;    // Block offset of first inode block in group
  uint ninodes;      // Number of inode blocks per group
  uint inodenum;     // Number of inode entry per group.
  
  uint bmap_off;     // Block offset of first bitmap block in group
  uint nbmap;        // Number of bitmap blocks per group

  uint data_off;     // Block offset of first data block in group
  uint ndata;        // Number of data blocks per group
};

#define FSMAGIC 0x10203040

#define NDIRECT 12
#define NINDIRECT (BSIZE / sizeof(uint))
#define MAXFILE (NDIRECT + NINDIRECT)

// On-disk inode structure
struct dinode {
  short type;           // File type
  short major;          // Major device number (T_DEVICE only)
  short minor;          // Minor device number (T_DEVICE only)
  short nlink;          // Number of links to inode in file system
  uint size;            // Size of file (bytes)
  uint addrs[NDIRECT+1];   // Data block addresses
};

// Inodes per block.
#define IPB           (BSIZE / sizeof(struct dinode))

// Group containing inode i
#define IGROUP(i, sb)     (i/sb.ninodes)

// Block containing inode i
#define IBLOCK(i, sb)     (((i%sb.inodenum) / IPB) + sb.groupstart + IGROUP(i, sb)*BGSIZE)

// Group containing bit for block b
#define BGROUP(b, sb)     ((b-sb.groupstart) / BGSIZE)

// Bitmap bits per block
#define BPB           (BSIZE*8)

// Block of free map containing bit for block b
#define BBLOCK(b, sb) ((((b-sb.groupstart) % BGSIZE - sb.data_off) / BPB) + sb.groupstart + sb.bmap_off + BGROUP(b, sb)*BGSIZE)

// Directory is a file containing a sequence of dirent structures.
#define DIRSIZ 14

struct dirent {
  ushort inum;
  char name[DIRSIZ];
};

