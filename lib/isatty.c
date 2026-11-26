#include <sys/types.h>
#include <sys/stat.h>
#include <unistd.h>

int isatty(int fd)
{
	struct stat st;

	if(fd < 0)
		return 0;
	if(fstat(fd, &st) < 0)
		return 0;
	return S_ISCHR(st.st_mode) ? 1 : 0;
}
