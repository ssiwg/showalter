#ifndef _SYS_CDEFS_H_
#define _SYS_CDEFS_H_

#ifndef __NP_NOHOST
#include_next <sys/cdefs.h>
#endif

#ifndef __P
#if defined(__STDC__) || defined(__cplusplus)
#define __P(protos) protos
#else
#define __P(protos) ()
#endif
#endif

#ifndef __dead
#define __dead __attribute__((noreturn))
#endif

#ifndef __unused
#define __unused __attribute__((unused))
#endif

#ifndef __RCSID
#define __RCSID(s) struct __allow_trailing_semicolon
#endif

#ifndef __COPYRIGHT
#define __COPYRIGHT(s) struct __allow_trailing_semicolon
#endif

#ifndef __debugused
#ifdef DEBUG
#define __debugused
#else
#define __debugused __attribute__((__unused__))
#endif
#endif

#ifndef __nothing
#define __nothing ((void)0)
#endif

#ifndef __predict_true
#define __predict_true(exp)     __builtin_expect(!!(exp), 1)
#endif

#ifndef __predict_false
#define __predict_false(exp)    __builtin_expect(!!(exp), 0)
#endif

#ifndef __UNVOLATILE
#define __UNVOLATILE(a)         ((void *)(unsigned long)(volatile const void *)(a))
#endif

#ifndef __printflike
#define __printflike(fmtarg, firstvararg) __attribute__((__format__(__printf__, fmtarg, firstvararg)))
#endif

#endif				/* _SYS_CDEFS_H_ */
