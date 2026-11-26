#include <stdio.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef O_RDONLY
#define O_RDONLY 0x000
#endif

#ifndef O_WRONLY
#define O_WRONLY 0x001
#endif

#ifndef O_CREATE
#define O_CREATE 0x200
#endif

int main(int argc, char *argv[])
{
	int ch;
	int cflag = 0;
	int status = 0;
	int i;

	while((ch = getopt(argc, argv, "c")) != -1) {
		switch (ch) {
		case 'c':
			cflag = 1;
			break;
		default:
			fprintf(stderr, "Usage: touch [-c] file...\n");
			exit(1);
		}
	}

	if(optind >= argc) {
		fprintf(stderr, "Usage: touch [-c] file...\n");
		exit(1);
	}

	for(i = optind; i < argc; i++) {
		struct stat st;
		int fd;

		if(stat(argv[i], &st) == 0) {
			fd = open(argv[i], O_WRONLY);
			if(fd < 0)
				fd = open(argv[i], O_RDONLY);
			if(fd < 0) {
				fprintf(stderr, "touch: %s: cannot open\n",
					argv[i]);
				status = 1;
				continue;
			}
			close(fd);
		} else {
			if(cflag)
				continue;
			fd = open(argv[i], O_CREATE | O_WRONLY);
			if(fd < 0) {
				fprintf(stderr, "touch: %s: cannot create\n",
					argv[i]);
				status = 1;
				continue;
			}
			close(fd);
		}
	}

	exit(status);
}
