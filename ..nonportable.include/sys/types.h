#ifndef _SYS_TYPES_H_
#define _SYS_TYPES_H_

#ifndef __NP_NOHOST
#include <sys/types.h>
#else

#include <sys/cdefs.h>

#ifndef __ASSEMBLER__
#include <stdbool.h>

typedef unsigned char uchar;
typedef unsigned short ushort;
typedef unsigned int uint;
typedef unsigned long uint64;
typedef long int64;

typedef signed char int8;
typedef unsigned char uint8;
typedef short int16;
typedef unsigned short uint16;
typedef int int32;
typedef unsigned int uint32;

typedef unsigned char uint8_t;
typedef unsigned short uint16_t;
typedef unsigned int uint32_t;
typedef unsigned long uint64_t;
typedef signed char int8_t;
typedef short int16_t;
typedef int int32_t;
typedef long int64_t;

typedef unsigned long uintptr_t;
typedef long intptr_t;

typedef unsigned long size_t;
typedef long ssize_t;
typedef long off_t;
typedef int pid_t;
typedef uint uid_t;
typedef uint gid_t;
typedef uint mode_t;
typedef long dev_t;
typedef unsigned long ino_t;
typedef unsigned long nlink_t;
typedef long time_t;
typedef long suseconds_t;

#ifndef _QUAD_T_DECLARED
typedef long quad_t;
typedef unsigned long u_quad_t;
#define _QUAD_T_DECLARED
#endif

#ifndef _U_CHAR_DEFINED
#define _U_CHAR_DEFINED
typedef unsigned char u_char;
#endif

#ifndef _U_SHORT_DEFINED
#define _U_SHORT_DEFINED
typedef unsigned short u_short;
#endif

#ifndef _U_INT_DEFINED
#define _U_INT_DEFINED
typedef unsigned int u_int;
#endif

#ifndef _U_LONG_DEFINED
#define _U_LONG_DEFINED
typedef unsigned long u_long;
#endif
#endif				/* !__ASSEMBLER__ */

#ifndef NULL
#define NULL ((void *)0)
#endif

#endif				/* __NP_NOHOST */

#endif				/* _SYS_TYPES_H_ */
