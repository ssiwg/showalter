#ifndef _PWD_H_
#define _PWD_H_

#include <sys/types.h>

struct passwd {
	char *pw_name;
	char *pw_passwd;
	uint pw_uid;
	uint pw_gid;
	char *pw_gecos;
	char *pw_dir;
	char *pw_shell;
};

void setpwent(void);
void endpwent(void);
struct passwd *getpwent(void);
struct passwd *getpwnam(const char *);
struct passwd *getpwuid(uint);

#endif				/* _PWD_H_ */
