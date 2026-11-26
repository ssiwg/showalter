#include <sys/types.h>
#include <sys/fcntl.h>
#include <stdlib.h>
#include <unistd.h>
#include <dirent.h>
#include <string.h>

#define UFS_REC_HDR 8u

struct ufs_raw_rec {
	uint d_ino;
	ushort d_reclen;
	uchar d_type;
	uchar d_namlen;
	char d_name[];
};

DIR *opendir(const char *name)
{
	int fd;
	DIR *dirp;

	if(name == NULL || name[0] == '\0')
		return NULL;

	fd = open(name, O_RDONLY);
	if(fd < 0)
		return NULL;

	dirp = (DIR *) malloc(sizeof(*dirp));
	if(dirp == NULL) {
		close(fd);
		return NULL;
	}

	dirp->fd = fd;
	dirp->buf_pos = 0u;
	dirp->buf_len = 0u;
	return dirp;
}

struct dirent *readdir(DIR *dirp)
{
	if(dirp == NULL || dirp->fd < 0)
		return NULL;

	for(;;) {
		while(dirp->buf_pos + UFS_REC_HDR <= dirp->buf_len) {
			const struct ufs_raw_rec *rec =
			    (const struct ufs_raw_rec *) (dirp->buf +
							  dirp->buf_pos);
			uint nlen = rec->d_namlen;

			if(rec->d_reclen < UFS_REC_HDR + 1u ||
			   dirp->buf_pos + rec->d_reclen > dirp->buf_len) {
				dirp->buf_pos = dirp->buf_len;
				break;
			}

			dirp->buf_pos += rec->d_reclen;

			if(rec->d_ino != 0u && nlen > 0u &&
			   nlen <= DIRENT_NAME_MAX &&
			   (const char *) rec + UFS_REC_HDR + nlen <=
			   dirp->buf + dirp->buf_len) {
				dirp->ent.d_ino = rec->d_ino;
				dirp->ent.d_reclen = rec->d_reclen;
				dirp->ent.d_type = rec->d_type;
				dirp->ent.d_namlen = (unsigned char) nlen;
				memmove(dirp->ent.d_name, rec->d_name, nlen);
				dirp->ent.d_name[nlen] = '\0';
				return &dirp->ent;
			}
		}

		{
			int n = read(dirp->fd, dirp->buf, sizeof(dirp->buf));
			if(n <= 0)
				return NULL;
			dirp->buf_pos = 0u;
			dirp->buf_len = (uint) n;
		}
	}
}

void rewinddir(DIR *dirp)
{
	if(dirp == NULL || dirp->fd < 0)
		return;

	lseek(dirp->fd, 0, SEEK_SET);
	dirp->buf_pos = 0u;
	dirp->buf_len = 0u;
}

int closedir(DIR *dirp)
{
	int fd;

	if(dirp == NULL)
		return -1;

	fd = dirp->fd;
	free(dirp);
	return close(fd);
}
