#ifndef _RV64GC_VIRT_SETJMP_H_
#define _RV64GC_VIRT_SETJMP_H_

#include <sys/types.h>

/* Callee-saved RV64 state: ra, sp, s0-s11 (14 * 8 bytes) */
typedef long jmp_buf[14];
typedef long sigjmp_buf[15];

int  setjmp(jmp_buf);
void longjmp(jmp_buf, int) __attribute__((noreturn));

int  sigsetjmp(sigjmp_buf, int);
void siglongjmp(sigjmp_buf, int) __attribute__((noreturn));

#endif /* _RV64GC_VIRT_SETJMP_H_ */
