#ifndef _GRP_H_
#define _GRP_H_

#include <sys/types.h>

struct group {
	char *gr_name;
	char *gr_passwd;
	uint gr_gid;
	char **gr_mem;
};

void setgrent(void);
void endgrent(void);
struct group *getgrent(void);
struct group *getgrnam(const char *);
struct group *getgrgid(uint);

#endif				/* _GRP_H_ */
