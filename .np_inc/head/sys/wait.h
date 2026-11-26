#ifndef _SYS_WAIT_H_
#define _SYS_WAIT_H_

#include <sys/types.h>
#include <sys/resource.h>
#include <sys/defs.h>

#ifndef _PID_T_DECLARED
typedef int pid_t;
#define _PID_T_DECLARED
#endif

/* BSD/POSIX wait status encoding macros */
#define _W_INT(w)   (*(const int *)&(w))

#define _WSTATUS(x) (_W_INT(x) & 0177)
#define _WSTOPPED   0177

#define WEXITSTATUS(x)  ((_W_INT(x) >> 8) & 0xff)
#define WTERMSIG(x)     (_W_INT(x) & 0x7f)
#define WSTOPSIG(x)     ((_W_INT(x) >> 8) & 0xff)

#define WIFEXITED(x)    (_WSTATUS(x) == 0)
#define WIFSIGNALED(x)  (_WSTATUS(x) != _WSTOPPED && _WSTATUS(x) != 0)
#define WIFSTOPPED(x)   (_WSTATUS(x) == _WSTOPPED)
#define WIFCONTINUED(x) (_W_INT(x) == 0x13)
#define WCOREDUMP(x)    (_W_INT(x) & 0200)

/* Legacy BSD wait status union */
#define WCOREFLAG   0200
union wait {
	int w_status;
	struct {
		unsigned int w_Termsig:7;
		unsigned int w_Coredump:1;
		unsigned int w_Retcode:8;
		unsigned int w_Filler:16;
	} w_T;
	struct {
		unsigned int w_Stopval:8;
		unsigned int w_Sig:8;
		unsigned int w_Filler:16;
	} w_S;
};
#define w_termsig   w_T.w_Termsig
#define w_coredump  w_T.w_Coredump
#define w_retcode   w_T.w_Retcode
#define w_stopval   w_S.w_Stopval
#define w_stopsig   w_S.w_Sig

#define WNOHANG         0x00000001
#define WUNTRACED       0x00000002
#define WCONTINUED      0x00000008
#define WNOWAIT         0x01000000

pid_t wait(int *);
pid_t waitpid(pid_t, int *, int);
pid_t wait3(int *, int, struct rusage *);
pid_t wait4(pid_t, int *, int, struct rusage *);

#endif				/* _SYS_WAIT_H_ */
