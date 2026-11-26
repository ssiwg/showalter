#ifndef _SYS_UTSNAME_H_
#define _SYS_UTSNAME_H_

#ifndef _UTSNAME_LENGTH
#define _UTSNAME_LENGTH 65
#endif

struct utsname {
	char sysname[_UTSNAME_LENGTH];
	char nodename[_UTSNAME_LENGTH];
	char release[_UTSNAME_LENGTH];
	char version[_UTSNAME_LENGTH];
	char machine[_UTSNAME_LENGTH];
};

int uname(struct utsname *);

#endif				/* _SYS_UTSNAME_H_ */
