#ifndef _SYS_SYSCTL_H_
#define _SYS_SYSCTL_H_

#include <sys/types.h>

/* Top-level MIB identifiers */
#define CTL_UNSPEC      0
#define CTL_KERN        1
#define CTL_VM          2
#define CTL_VFS         3
#define CTL_NET         4
#define CTL_DEBUG       5
#define CTL_HW          6
#define CTL_MACHDEP     7
#define CTL_USER        8
#define CTL_DDB         9
#define CTL_PROC        10
#define CTL_VENDOR      11
#define CTL_EMUL        12
#define CTL_SECURITY    13

/* Common CTL_KERN / CTL_HW sub-identifiers */
#define KERN_OSTYPE     1
#define KERN_OSRELEASE  2
#define KERN_OSREV      3
#define KERN_VERSION    4
#define KERN_MAXPROC    6
#define KERN_MAXFILES   7
#define KERN_ARGMAX     8
#define KERN_HOSTNAME   10
#define KERN_CLOCKRATE  12
#define KERN_BOOTTIME   21
#define KERN_DOMAINNAME 22

#define HW_MACHINE      1
#define HW_MODEL        2
#define HW_NCPU         3
#define HW_BYTEORDER    4
#define HW_PHYSMEM      5
#define HW_USERMEM      6
#define HW_PAGESIZE     7
#define HW_MACHINE_ARCH 11

#define USER_CS_PATH            1
#define USER_BC_BASE_MAX        2
#define USER_BC_DIM_MAX         3
#define USER_BC_SCALE_MAX       4
#define USER_BC_STRING_MAX      5
#define USER_COLL_WEIGHTS_MAX   6
#define USER_EXPR_NEST_MAX      7
#define USER_LINE_MAX           8
#define USER_RE_DUP_MAX         9
#define USER_POSIX2_VERSION     10
#define USER_POSIX2_C_BIND      11
#define USER_POSIX2_C_DEV       12
#define USER_POSIX2_CHAR_TERM   13
#define USER_POSIX2_FORT_DEV    14
#define USER_POSIX2_FORT_RUN    15
#define USER_POSIX2_LOCALEDEF   16
#define USER_POSIX2_SW_DEV      17
#define USER_POSIX2_UPE         18
#define USER_STREAM_MAX         19
#define USER_TZNAME_MAX         20

int sysctl(const int *, uint, void *, size_t *, const void *, size_t);
int sysctlbyname(const char *, void *, size_t *, const void *, size_t);

#endif				/* !_SYS_SYSCTL_H_ */
