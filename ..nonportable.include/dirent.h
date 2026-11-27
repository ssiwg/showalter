#ifndef _DIRENT_H_
#define _DIRENT_H_
#define _POSIX_DIRENT_H

#include <sys/types.h>
#include <sys/fs.h>

#ifndef MAXNAMLEN
#define MAXNAMLEN 255
#endif

#ifndef DIRENT_NAME_MAX
#define DIRENT_NAME_MAX MAXNAMLEN
#endif

#ifndef _DIRENT_BUF_SIZE
#define _DIRENT_BUF_SIZE 4096
#endif

#define DT_UNKNOWN  0
#define DT_FIFO     1
#define DT_CHR      2
#define DT_DIR      4
#define DT_BLK      6
#define DT_REG      8
#define DT_LNK     10
#define DT_SOCK    12

struct dirent {
	ino_t d_ino;
	unsigned short d_reclen;
	unsigned char d_type;
	char d_name[MAXNAMLEN + 1];
	unsigned char d_namlen;
};

typedef struct _dirdesc {
	int fd;
	uint buf_pos;
	uint buf_len;
	char buf[_DIRENT_BUF_SIZE];
	struct dirent ent;
} DIR;

DIR *opendir(const char *);
struct dirent *readdir(DIR *);
int closedir(DIR *);
void rewinddir(DIR *);

#endif				/* _DIRENT_H_ */
