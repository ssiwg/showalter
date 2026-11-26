#include <stdio.h>
#include <unistd.h>
#include <string.h>
#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

static int rmdir_one(const char *path)
{
	struct stat st;

	if(stat(path, &st) < 0)
		return -1;
	if((st.st_mode & S_IFMT) != S_IFDIR)
		return -1;
	return rmdir(path);
}

static int rmdir_parents(const char *path)
{
	char buf[512];
	size_t len;
	char *slash;

	len = strlen(path);
	if(len == 0 || len >= sizeof(buf))
		return -1;

	strcpy(buf, path);
	for(;;) {
		while(len > 1 && buf[len - 1] == '/') {
			buf[len - 1] = '\0';
			len--;
		}
		if(len == 0 || strcmp(buf, "/") == 0)
			break;

		if(rmdir_one(buf) < 0)
			return -1;

		slash = strrchr(buf, '/');
		if(slash == NULL)
			break;
		if(slash == buf) {
			buf[1] = '\0';
			len = 1;
		} else {
			*slash = '\0';
			len = strlen(buf);
		}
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
			fprintf(stderr, "Usage: rmdir [-p] directory...\n");
			exit(1);
		}
	}

	if(optind >= argc) {
		fprintf(stderr, "Usage: rmdir [-p] directory...\n");
		exit(1);
	}

	for(i = optind; i < argc; i++) {
		int rc = pflag ? rmdir_parents(argv[i]) : rmdir_one(argv[i]);
		if(rc < 0) {
			fprintf(stderr,
				"rmdir: %s: failed to remove directory\n",
				argv[i]);
			status = 1;
		}
	}

	exit(status);
}
