/*
 * mknod: make special device files (character or block).
 * Usage: mknod name c|b major minor
 */

#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

#ifdef makedev
static dev_t
make_devnum(unsigned int maj, unsigned int min)
{
        return (makedev(maj, min));
}
#else
static dev_t
make_devnum(unsigned int maj, unsigned int min)
{
        return ((dev_t)(((maj & 0xff) << 8) | (min & 0xff)));
}
#endif

static void
usage(void)
{
        fprintf(stderr, "usage: mknod name c|b major minor\n");
        exit(2);
}

int
main(int argc, char *argv[])
{
        mode_t mode;
        unsigned int maj, min;
        char *endp;
        dev_t dev;

        if(argc != 5)
                usage();

        if(strcmp(argv[2], "c") == 0 || strcmp(argv[2], "u") == 0)
                mode = S_IFCHR | 0666;
        else if(strcmp(argv[2], "b") == 0)
                mode = S_IFBLK | 0666;
        else
                usage();

        errno = 0;
        maj = (unsigned int)strtoul(argv[3], &endp, 0);
        if(errno != 0 || *argv[3] == '\0' || *endp != '\0')
                usage();

        errno = 0;
        min = (unsigned int)strtoul(argv[4], &endp, 0);
        if(errno != 0 || *argv[4] == '\0' || *endp != '\0')
                usage();

        dev = make_devnum(maj, min);

        if(mknod(argv[1], mode, dev) < 0) {
                perror(argv[1]);
                exit(1);
        }

        return (0);
}
