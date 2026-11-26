#include <unistd.h>
#include <sys/stat.h>

int access(const char *path, int mode)
{
	struct stat st;

	if(!path)
		return -1;
	if(stat(path, &st) < 0)
		return -1;
	(void) mode;
	return 0;
}
