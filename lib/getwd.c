#include <sys/types.h>
#include <sys/stat.h>
#include <sys/fs.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <string.h>

char *getcwd(char *buf, size_t size)
{
	struct stat st, dotst;
	char path[512];
	char *comps[64];
	int depth = 0;

	if(!buf || size == 0)
		return 0;

	if(stat(".", &dotst) < 0) {
		if(size < 2)
			return 0;
		strcpy(buf, "/");
		return buf;
	}

	path[0] = '\0';
	for(;;) {
		int fd = open("..", O_RDONLY);
		struct stat parst;
		struct dirent de;
		int found = 0;

		if(fd < 0 || fstat(fd, &parst) < 0) {
			if(fd >= 0)
				close(fd);
			break;
		}

		if(parst.st_dev == dotst.st_dev && parst.st_ino == dotst.st_ino) {
			close(fd);
			break;
		}

		while(read(fd, &de, sizeof(de)) == sizeof(de)) {
			if(de.inum == 0)
				continue;
			if(de.name[0] == '.' &&
			   (de.name[1] == '\0'
			    || (de.name[1] == '.' && de.name[2] == '\0')))
				continue;
			if((uint) de.inum == (uint) dotst.st_ino) {
				char *seg = malloc(DIRSIZ + 1);
				if(!seg)
					break;
				memmove(seg, de.name, DIRSIZ);
				seg[DIRSIZ] = '\0';
				if(depth < 64) {
					comps[depth++] = seg;
					found = 1;
				} else {
					free(seg);
				}
				break;
			}
		}
		close(fd);

		if(!found)
			break;
		if(chdir("..") < 0)
			break;
		dotst = parst;
	}

	if(depth == 0) {
		if(size < 2)
			return 0;
		strcpy(buf, "/");
		return buf;
	}

	size_t pos = 0;
	for(int i = depth - 1; i >= 0; i--) {
		size_t slen = strlen(comps[i]);
		if(pos + 1 + slen + 1 > size) {
			pos = 0;
			break;
		}
		buf[pos++] = '/';
		memmove(buf + pos, comps[i], slen);
		pos += slen;
	}

	for(int i = 0; i < depth; i++)
		free(comps[i]);

	if(pos > 0) {
		for(int i = depth - 1; i >= 0; i--)
			chdir(comps[i]);
	}

	if(pos == 0)
		return 0;

	buf[pos] = '\0';
	return buf;
}

char *getwd(char *buf)
{
	if(!buf)
		return 0;
	if(getcwd(buf, 1024) != 0)
		return buf;
	strcpy(buf, "/");
	return buf;
}
