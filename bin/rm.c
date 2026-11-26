#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

#ifndef O_RDONLY
#define O_RDONLY 0x000
#endif

struct xv6_dirent {
	ushort inum;
	char name[14];
};

static int confirm_prompt(const char *fmt, const char *name)
{
	char line[16];
	int n;

	fprintf(stderr, fmt, name);
	n = read(0, line, sizeof(line) - 1);
	if(n <= 0)
		return 0;
	line[n] = '\0';
	return (line[0] == 'y' || line[0] == 'Y');
}

static int rm_path(const char *path, int fflag, int iflag, int rflag)
{
	struct stat st;
	int fd;
	struct xv6_dirent de;
	char child[512];
	size_t plen;

	if(stat(path, &st) < 0) {
		if(fflag)
			return 0;
		fprintf(stderr, "rm: %s: no such file or directory\n", path);
		return -1;
	}

	if((st.st_mode & S_IFMT) == S_IFDIR) {
		if(!rflag) {
			if(fflag)
				return 0;
			fprintf(stderr, "rm: %s: is a directory\n", path);
			return -1;
		}

		fd = open(path, O_RDONLY);
		if(fd < 0) {
			if(fflag)
				return 0;
			fprintf(stderr, "rm: %s: cannot open directory\n",
				path);
			return -1;
		}

		plen = strlen(path);
		while(read(fd, &de, sizeof(de)) == sizeof(de)) {
			if(de.inum == 0)
				continue;
			if(strcmp(de.name, ".") == 0
			   || strcmp(de.name, "..") == 0)
				continue;

			if(plen + 1 + strlen(de.name) + 1 >= sizeof(child)) {
				close(fd);
				fprintf(stderr, "rm: path too long\n");
				return -1;
			}
			strcpy(child, path);
			if(child[plen - 1] != '/')
				strcat(child, "/");
			strcat(child, de.name);

			if(rm_path(child, fflag, iflag, rflag) < 0) {
				close(fd);
				return -1;
			}
		}
		close(fd);

		if(iflag && !fflag
		   && !confirm_prompt("rm: descend into directory '%s'? ",
				      path))
			return 0;

		if(unlink(path) < 0) {
			if(fflag)
				return 0;
			fprintf(stderr, "rm: %s: failed to remove directory\n",
				path);
			return -1;
		}
		return 0;
	}

	if(iflag && !fflag && !confirm_prompt("rm: remove '%s'? ", path))
		return 0;

	if(unlink(path) < 0) {
		if(fflag)
			return 0;
		fprintf(stderr, "rm: %s: failed to remove\n", path);
		return -1;
	}

	return 0;
}

int main(int argc, char *argv[])
{
	int ch;
	int fflag = 0;
	int iflag = 0;
	int rflag = 0;
	int status = 0;
	int i;

	while((ch = getopt(argc, argv, "firR")) != -1) {
		switch (ch) {
		case 'f':
			fflag = 1;
			iflag = 0;
			break;
		case 'i':
			iflag = 1;
			fflag = 0;
			break;
		case 'r':
		case 'R':
			rflag = 1;
			break;
		default:
			fprintf(stderr, "Usage: rm [-fiRr] file...\n");
			exit(1);
		}
	}

	if(optind >= argc) {
		if(fflag)
			exit(0);
		fprintf(stderr, "Usage: rm [-fiRr] file...\n");
		exit(1);
	}

	for(i = optind; i < argc; i++) {
		if(rm_path(argv[i], fflag, iflag, rflag) < 0)
			status = 1;
	}

	exit(status);
}
