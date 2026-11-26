#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>

static int mkdir_parents(const char *path)
{
	char buf[512];
	size_t len;
	char *p;

	len = strlen(path);
	if(len == 0 || len >= sizeof(buf))
		return -1;

	strcpy(buf, path);
	while(len > 1 && buf[len - 1] == '/') {
		buf[len - 1] = '\0';
		len--;
	}

	for(p = buf + 1; *p != '\0'; p++) {
		if(*p == '/') {
			*p = '\0';
			if(mkdir(buf) < 0) {
				struct stat st;
				if(stat(buf, &st) < 0
				   || (st.st_mode & S_IFMT) != S_IFDIR) {
					*p = '/';
					return -1;
				}
			}
			*p = '/';
		}
	}

	if(mkdir(buf) < 0) {
		struct stat st;
		if(stat(buf, &st) < 0 || (st.st_mode & S_IFMT) != S_IFDIR)
			return -1;
	}

	return 0;
}

int main(int argc, char *argv[])
{
	int ch;
	int pflag = 0;
	int status = 0;
	int i;

	while((ch = getopt(argc, argv, "p")) != -1) {
		switch (ch) {
		case 'p':
			pflag = 1;
			break;
		default:
			fprintf(stderr, "Usage: mkdir [-p] directory...\n");
			exit(1);
		}
	}

	if(optind >= argc) {
		fprintf(stderr, "Usage: mkdir [-p] directory...\n");
		exit(1);
	}

	for(i = optind; i < argc; i++) {
		int rc = pflag ? mkdir_parents(argv[i]) : mkdir(argv[i]);
		if(rc < 0) {
			fprintf(stderr,
				"mkdir: %s: failed to create directory\n",
				argv[i]);
			status = 1;
		}
	}

	exit(status);
}
