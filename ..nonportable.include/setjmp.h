#ifndef _SETJMP_H_
#define _SETJMP_H_

#if defined(__vax__)
typedef int jmp_buf[20];
typedef int sigjmp_buf[20];
#else
typedef long jmp_buf[32];
typedef long sigjmp_buf[32];
#endif

int setjmp(jmp_buf env);
void longjmp(jmp_buf env, int val) __attribute__((__noreturn__));
int sigsetjmp(sigjmp_buf env, int savemask);
void siglongjmp(sigjmp_buf env, int val) __attribute__((__noreturn__));

#endif				/* !_SETJMP_H_ */
