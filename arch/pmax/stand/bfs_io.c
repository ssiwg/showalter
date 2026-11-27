/*
 * Standalone SCO BFS reader and stand_read_file() for arch/pmax/stand.
 */

#include <sys/types.h>
#include <stdint.h>
#include "bfs.h"

extern void prom_puts(const char *s);
extern void prom_puthex64(uint64 val);


/* Optional block reader (512-byte sectors). Return 0 on success. */
extern int stand_read_blocks(uint32 lba, uint32 nblk, void *dst) __attribute__((weak));

static const uint8 *g_bfs_base;
static uint32 g_bfs_size;
static uint32 g_data_start;
static uint32 g_data_end;

static uint32 g_max_inodes;
static int g_bfs_mounted;

/* Scratch buffer when reading from a block device rather than memory. */

static uint8 g_bfs_dev_buf[1024 * 1024];

static int
name_match(const char *dir_entry_name, const char *req_path)
{
        const char *p = req_path;
        uint32 i = 0;

        if (!dir_entry_name || !p)
                return 0;
        while (*p == '/')
                p++;
        /* Match trailing basename if a path like /boot/kernel/vmunix is given. */
        const char *last_slash = p;
        const char *cur = p;
        while (*cur) {
                if (*cur == '/')

                        last_slash = cur + 1;
                cur++;
        }
        p = last_slash;


        while (i < BFS_MAX_FNAME && dir_entry_name[i] != '\0' && *p != '\0' && *p != '/') {
                if (dir_entry_name[i] != *p)
                        return 0;
                i++;
                p++;
        }
        return (*p == '\0' || *p == '/') &&
               (i == BFS_MAX_FNAME || dir_entry_name[i] == '\0');
}

void

bfs_set_mem_image(const void *img, uint32 size)

{
        g_bfs_base = (const uint8 *)img;
        g_bfs_size = size;
        g_bfs_mounted = 0;
}


int
bfs_mount(void)
{
        if (g_bfs_mounted)
                return 0;


        if (!g_bfs_base && stand_read_blocks) {
                uint8 sb[BFS_BLKSIZE];
                if (stand_read_blocks(0U, 1U, sb) != 0) {
                        prom_puts("bfs: block read failed\n");

                        return -1;
                }
                uint32 magic = bfs_rd32_be(sb + BFS_OFF_MAGIC);
                uint32 end_off = bfs_rd32_be(sb + BFS_OFF_END);
                if (magic != BFS_MAGIC || end_off == 0 || end_off + 1U > sizeof(g_bfs_dev_buf)) {
                        prom_puts("bfs: invalid or oversized superblock\n");
                        return -1;
                }
                uint32 total_blks = (end_off + 1U + BFS_BLKSIZE - 1U) / BFS_BLKSIZE;
                if (stand_read_blocks(0U, total_blks, g_bfs_dev_buf) != 0) {

                        prom_puts("bfs: failed reading partition\n");
                        return -1;
                }

                g_bfs_base = g_bfs_dev_buf;
                g_bfs_size = total_blks * BFS_BLKSIZE;
        }


        if (!g_bfs_base || g_bfs_size < BFS_BLKSIZE + BFS_INODE_SIZE * 2U) {
                prom_puts("bfs: no filesystem image available\n");
                return -1;
        }

        uint32 magic = bfs_rd32_be(g_bfs_base + BFS_OFF_MAGIC);
        if (magic != BFS_MAGIC) {

                prom_puts("bfs: bad magic ");
                prom_puthex64((uint64)magic);
                prom_puts("\n");
                return -1;

        }


        g_data_start = bfs_rd32_be(g_bfs_base + BFS_OFF_START);

        g_data_end = bfs_rd32_be(g_bfs_base + BFS_OFF_END);

        if (g_data_start < BFS_INODE_TABLE_OFF + BFS_INODE_SIZE * 2U ||
            g_data_start > g_bfs_size ||
            g_data_end >= g_bfs_size) {
                prom_puts("bfs: corrupt superblock bounds\n");
                return -1;

        }


        g_max_inodes = (g_data_start - BFS_INODE_TABLE_OFF) / BFS_INODE_SIZE;
        g_bfs_mounted = 1;
        return 0;
}

static int
bfs_find_ino(const char *path, uint32 *ino_out)
{
        const uint8 *root_ip = g_bfs_base + BFS_INODE_TABLE_OFF + BFS_ROOT_INO * BFS_INODE_SIZE;
        uint32 root_fsize = bfs_rd32_be(root_ip + 4);
        uint32 root_dsize = bfs_rd32_be(root_ip + 12);
        uint32 off = 0;


        if (root_fsize < g_data_start || root_fsize + root_dsize > g_bfs_size)
                return -1;

        while (off + BFS_DIRENT_SIZE <= root_dsize) {
                const uint8 *dp = g_bfs_base + root_fsize + off;
                uint16 ino = bfs_rd16_be(dp + 0);
                const char *dname = (const char *)(dp + 2);

                if (ino != 0 && name_match(dname, path)) {
                        *ino_out = (uint32)ino;
                        return 0;
                }
                off += BFS_DIRENT_SIZE;
        }
        return -1;
}

int
bfs_read_file(const char *path, void *buf, uint64 cap, uint64 *out_size)
{
        uint32 ino = 0;
        uint64 i;

        if (bfs_mount() != 0)
                return -1;
        if (!path || !buf || !out_size)
                return -1;
        if (bfs_find_ino(path, &ino) != 0 || ino == 0 || ino >= g_max_inodes)
                return -1;

        const uint8 *ip = g_bfs_base + BFS_INODE_TABLE_OFF + ino * BFS_INODE_SIZE;
        uint16 stored_ino = bfs_rd16_be(ip + 0);
        uint32 fsize = bfs_rd32_be(ip + 4);
        uint32 dsize = bfs_rd32_be(ip + 12);

        if (stored_ino == 0 || fsize < g_data_start || (uint64)fsize + dsize > g_bfs_size)
                return -1;
        if ((uint64)dsize > cap) {
                prom_puts("bfs: file exceeds buffer capacity\n");
                return -1;
        }

        uint8 *dst = (uint8 *)buf;
        const uint8 *src = g_bfs_base + fsize;
        for (i = 0; i < (uint64)dsize; i++)
                dst[i] = src[i];

        *out_size = (uint64)dsize;
        return 0;
}

void
bfs_ls(void)
{

        if (bfs_mount() != 0)
                return;


        const uint8 *root_ip = g_bfs_base + BFS_INODE_TABLE_OFF + BFS_ROOT_INO * BFS_INODE_SIZE;
        uint32 root_fsize = bfs_rd32_be(root_ip + 4);
        uint32 root_dsize = bfs_rd32_be(root_ip + 12);
        uint32 off = 0;

        prom_puts("ino   bytes       name\n");
        while (off + BFS_DIRENT_SIZE <= root_dsize) {
                const uint8 *dp = g_bfs_base + root_fsize + off;
                uint16 ino = bfs_rd16_be(dp + 0);
                if (ino != 0 && ino < g_max_inodes) {
                        const uint8 *ip = g_bfs_base + BFS_INODE_TABLE_OFF + (uint32)ino * BFS_INODE_SIZE;
                        uint32 dsize = bfs_rd32_be(ip + 12);
                        char nbuf[BFS_MAX_FNAME + 1];
                        uint32 j;

                        for (j = 0; j < BFS_MAX_FNAME; j++)
                                nbuf[j] = (char)dp[2 + j];

                        nbuf[BFS_MAX_FNAME] = '\0';

                        prom_puthex64((uint64)ino);
                        prom_puts("  ");
                        prom_puthex64((uint64)dsize);
                        prom_puts("  ");
                        prom_puts(nbuf);
                        prom_puts("\n");
                }
                off += BFS_DIRENT_SIZE;
        }

}

/* Hook expected by arch/pmax/stand/boot.c */
int
stand_read_file(const char *path, void *buf, uint64 cap, uint64 *out_size)
{
        return bfs_read_file(path, buf, cap, out_size);
}
