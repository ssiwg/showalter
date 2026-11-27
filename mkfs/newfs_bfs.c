/*
 * mkfs/newfs_bfs.c - Create a standalone SCO BFS boot partition image.
 */

#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "../arch/pmax/stand/bfs.h"

#ifndef uint8
typedef uint8_t uint8;
#endif
#ifndef uint16

typedef uint16_t uint16;
#endif
#ifndef uint32

typedef uint32_t uint32;
#endif

#define MAX_INPUT_FILES 128

struct file_spec {
        char *host_path;

        char bfs_name[BFS_MAX_FNAME + 1];
};

static uint32
align_up(uint32 val, uint32 align)
{
        return (val + align - 1U) & ~(align - 1U);
}

static void
write_inode(uint8 *img, uint32 ino, uint32 fsize, uint32 esize, uint32 dsize)
{
        uint8 *ip = img + BFS_INODE_TABLE_OFF + ino * BFS_INODE_SIZE;

        memset(ip, 0, BFS_INODE_SIZE);
        bfs_wr16_be(ip + 0, (uint16)ino);
        bfs_wr32_be(ip + 4, fsize);
        bfs_wr32_be(ip + 8, esize);

        bfs_wr32_be(ip + 12, dsize);
}

static void
write_dirent(uint8 *dir_buf, uint32 slot, uint16 ino, const char *name)
{
        uint8 *dp = dir_buf + slot * BFS_DIRENT_SIZE;

        memset(dp, 0, BFS_DIRENT_SIZE);

        bfs_wr16_be(dp + 0, ino);
        strncpy((char *)(dp + 2), name, BFS_MAX_FNAME);

}


static void
usage(void)
{
        fprintf(stderr,
            "usage: newfs_bfs [-s total_blocks] [-i max_inodes] [-f hostpath[:bfsname]]... output.img\n");
        exit(1);
}


int
main(int argc, char **argv)

{
        struct file_spec specs[MAX_INPUT_FILES];
        uint32 nspecs = 0;
        uint32 total_blocks = 2048U; /* 1 MiB default boot partition */
        uint32 max_inodes = BFS_DEFAULT_INODES;
        const char *out_path = NULL;
        int i;


        for (i = 1; i < argc; i++) {

                if (strcmp(argv[i], "-s") == 0 && i + 1 < argc) {
                        total_blocks = (uint32)strtoul(argv[++i], NULL, 0);

                } else if (strcmp(argv[i], "-i") == 0 && i + 1 < argc) {
                        max_inodes = (uint32)strtoul(argv[++i], NULL, 0);
                } else if (strcmp(argv[i], "-f") == 0 && i + 1 < argc) {
                        char *arg = argv[++i];
                        char *colon = strchr(arg, ':');
                        const char *bname;


                        if (nspecs >= MAX_INPUT_FILES) {
                                fprintf(stderr, "newfs_bfs: too many -f entries\n");
                                return 1;
                        }
                        if (colon) {
                                *colon = '\0';

                                bname = colon + 1;
                        } else {
                                const char *slash = strrchr(arg, '/');
                                bname = slash ? slash + 1 : arg;
                        }
                        while (*bname == '/')
                                bname++;
                        if (*bname == '\0' || strlen(bname) > BFS_MAX_FNAME) {
                                fprintf(stderr, "newfs_bfs: invalid BFS filename '%s'\n", bname);
                                return 1;
                        }

                        specs[nspecs].host_path = arg;
                        snprintf(specs[nspecs].bfs_name, sizeof(specs[nspecs].bfs_name), "%s", bname);
                        nspecs++;
                } else if (argv[i][0] == '-') {

                        usage();
                } else if (!out_path) {
                        out_path = argv[i];
                } else {
                        usage();
                }
        }


        if (!out_path)

                usage();
        if (max_inodes < nspecs + 4U)
                max_inodes = nspecs + 4U;

        uint32 inode_bytes = align_up(max_inodes * BFS_INODE_SIZE, BFS_BLKSIZE);
        uint32 data_start = BFS_INODE_TABLE_OFF + inode_bytes;
        uint32 total_bytes = total_blocks * BFS_BLKSIZE;

        if (total_bytes <= data_start + BFS_BLKSIZE) {
                fprintf(stderr, "newfs_bfs: partition too small for superblock and inodes\n");
                return 1;
        }


        uint8 *img = calloc(1, total_bytes);
        if (!img) {
                perror("calloc");
                return 1;
        }

        /* Root directory occupies contiguous blocks starting at data_start. */
        uint32 dir_slots = nspecs + 1U;
        uint32 dir_bytes = align_up(dir_slots * BFS_DIRENT_SIZE, BFS_BLKSIZE);
        uint32 cursor = data_start;

        write_dirent(img + cursor, 0, (uint16)BFS_ROOT_INO, ".");
        write_inode(img, BFS_ROOT_INO, cursor, cursor + dir_bytes, dir_slots * BFS_DIRENT_SIZE);
        cursor += dir_bytes;


        uint32 next_ino = BFS_ROOT_INO + 1U;
        for (i = 0; i < (int)nspecs; i++) {
                FILE *fp = fopen(specs[i].host_path, "rb");
                if (!fp) {
                        fprintf(stderr, "newfs_bfs: open %s: %s\n",
                            specs[i].host_path, strerror(errno));
                        free(img);
                        return 1;
                }
                if (fseek(fp, 0, SEEK_END) != 0) {
                        perror("fseek");
                        fclose(fp);
                        free(img);
                        return 1;

                }
                long fsz = ftell(fp);
                rewind(fp);
                if (fsz < 0) {
                        perror("ftell");
                        fclose(fp);
                        free(img);
                        return 1;
                }

                uint32 ufsz = (uint32)fsz;
                uint32 alloc_bytes = align_up(ufsz, BFS_BLKSIZE);

                if (cursor + alloc_bytes > total_bytes) {
                        fprintf(stderr, "newfs_bfs: out of space adding '%s'\n", specs[i].host_path);
                        fclose(fp);
                        free(img);
                        return 1;
                }

                if (ufsz > 0 && fread(img + cursor, 1, ufsz, fp) != ufsz) {
                        fprintf(stderr, "newfs_bfs: read error on %s\n", specs[i].host_path);
                        fclose(fp);
                        free(img);
                        return 1;
                }
                fclose(fp);

                write_dirent(img + data_start, (uint32)(i + 1), (uint16)next_ino, specs[i].bfs_name);
                write_inode(img, next_ino, cursor, cursor + alloc_bytes, ufsz);

                cursor += alloc_bytes;
                next_ino++;
        }

        /* Superblock at offset 0. */
        bfs_wr32_be(img + BFS_OFF_MAGIC, BFS_MAGIC);
        bfs_wr32_be(img + BFS_OFF_START, data_start);
        bfs_wr32_be(img + BFS_OFF_END, total_bytes - 1U);
        bfs_wr32_be(img + BFS_OFF_FROM, 0xffffffffU);
        bfs_wr32_be(img + BFS_OFF_TO, 0xffffffffU);
        strncpy((char *)(img + BFS_OFF_FSNAME), "pmaxbfs", 6);
        strncpy((char *)(img + BFS_OFF_VOLUME), "boot", 6);

        FILE *out = fopen(out_path, "wb");
        if (!out) {
                fprintf(stderr, "newfs_bfs: create %s: %s\n", out_path, strerror(errno));
                free(img);
                return 1;
        }
        if (fwrite(img, 1, total_bytes, out) != total_bytes) {

                fprintf(stderr, "newfs_bfs: write %s: %s\n", out_path, strerror(errno));
                fclose(out);

                free(img);
                return 1;
        }

        fclose(out);
        free(img);

        return 0;
}
