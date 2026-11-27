#ifndef _PMAX_STAND_BFS_H_
#define _PMAX_STAND_BFS_H_

#include <stdint.h>
#ifndef uint8
typedef uint8_t uint8;
#endif
#ifndef uint16

typedef uint16_t uint16;
#endif
#ifndef uint32

typedef uint32_t uint32;
#endif

#define BFS_BLKSIZE             512U
#define BFS_MAGIC               0x1badfaceU
#define BFS_ROOT_INO            1U
#define BFS_MAX_FNAME           14U
#define BFS_DEFAULT_INODES      64U

#define BFS_OFF_MAGIC           0U
#define BFS_OFF_START           4U
#define BFS_OFF_END             8U
#define BFS_OFF_FROM            12U

#define BFS_OFF_TO              16U
#define BFS_OFF_FSNAME          24U
#define BFS_OFF_VOLUME          30U

#define BFS_INODE_SIZE          64U
#define BFS_INODE_TABLE_OFF     BFS_BLKSIZE

#define BFS_DIRENT_SIZE         16U

static inline uint32

bfs_rd32_be(const uint8 *p)
{

        return ((uint32)p[0] << 24) |
               ((uint32)p[1] << 16) |
               ((uint32)p[2] << 8)  |
               ((uint32)p[3]);
}

static inline void
bfs_wr32_be(uint8 *p, uint32 v)
{
        p[0] = (uint8)((v >> 24) & 0xffU);
        p[1] = (uint8)((v >> 16) & 0xffU);
        p[2] = (uint8)((v >> 8)  & 0xffU);

        p[3] = (uint8)(v & 0xffU);
}


static inline uint16
bfs_rd16_be(const uint8 *p)
{
        return (uint16)(((uint16)p[0] << 8) | (uint16)p[1]);
}

static inline void
bfs_wr16_be(uint8 *p, uint16 v)
{
        p[0] = (uint8)((v >> 8) & 0xffU);
        p[1] = (uint8)(v & 0xffU);

}


#endif /* !_PMAX_STAND_BFS_H_ */
