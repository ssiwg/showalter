#include <sys/utsname.h>

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

#define FLG_SYSNAME   (1U << 0)
#define FLG_NODENAME  (1U << 1)
#define FLG_RELEASE   (1U << 2)
#define FLG_VERSION   (1U << 3)
#define FLG_MACHINE   (1U << 4)
#define FLG_ALL       (FLG_SYSNAME | FLG_NODENAME | FLG_RELEASE | FLG_VERSION | FLG_MACHINE)

static void usage(FILE *fp)
{
	fprintf(fp, "usage: uname [-amnrsv]\n");
}

int main(int argc, char *argv[])
{
	struct utsname u;
	unsigned int flags = 0;
	int first = 1;
	int ch;

	while((ch = getopt(argc, argv, "amnrsv")) != -1) {
		switch (ch) {
		case 'a':
			flags |= FLG_ALL;
			break;
		case 'm':
			flags |= FLG_MACHINE;
			break;
		case 'n':
			flags |= FLG_NODENAME;
			break;
		case 'r':
			flags |= FLG_RELEASE;
			break;
		case 's':
			flags |= FLG_SYSNAME;
			break;
		case 'v':
			flags |= FLG_VERSION;
			break;
		default:
			usage(stderr);
			return 1;
		}
	}

	if(optind < argc) {
		usage(stderr);
		return 1;
	}

	if(flags == 0)
		flags = FLG_SYSNAME;

	if(uname(&u) != 0) {
		perror("uname");
		return 1;
	}

	if(flags & FLG_SYSNAME) {
		printf("%s%s", first ? "" : " ", u.sysname);
		first = 0;
	}
	if(flags & FLG_NODENAME) {
		printf("%s%s", first ? "" : " ", u.nodename);
		first = 0;
	}
	if(flags & FLG_RELEASE) {
		printf("%s%s", first ? "" : " ", u.release);
		first = 0;
	}
	if(flags & FLG_VERSION) {
		printf("%s%s", first ? "" : " ", u.version);
		first = 0;
	}
	if(flags & FLG_MACHINE) {
		printf("%s%s", first ? "" : " ", u.machine);
		first = 0;
	}

	putchar('\n');
	return 0;
}
