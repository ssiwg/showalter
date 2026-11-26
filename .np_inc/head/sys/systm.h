/*-
 * Kernel prototypes and global diagnostic state.
 */

#ifndef _SYS_SYSTM_H_
#define	_SYS_SYSTM_H_

#include <stdarg.h>
#include <sys/cdefs.h>

#ifndef __dead2
#define	__dead2		__attribute__((noreturn))
#endif

#ifndef __printflike
#define	__printflike(fmtarg, firstvararg) \
	__attribute__((format(printf, fmtarg, firstvararg)))
#endif

extern volatile int panicking;
extern volatile int panicked;

int vprintf(const char *fmt, va_list ap);
int printf(const char *fmt, ...) __printflike(1, 2);
int log(const char *subsys, const char *code, const char *fmt, ...)
__printflike(3, 4);
void panic(const char *s) __dead2;
void prfinit(void);

#endif				/* !_SYS_SYSTM_H_ */
