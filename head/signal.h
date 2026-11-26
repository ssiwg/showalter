#ifndef _SIGNAL_H_
#define _SIGNAL_H_

#include <sys/types.h>

#define NSIG 32

typedef unsigned long long sigset_t;
typedef void (*sig_t)(int);

#define SIG_DFL ((sig_t)0)
#define SIG_IGN ((sig_t)1)
#define SIG_ERR ((sig_t)-1)

#define SIG_BLOCK   1
#define SIG_UNBLOCK 2
#define SIG_SETMASK 3

#define _SIGBIT(s) (1ULL << ((s) - 1))
#ifndef sigmask
#define sigmask(s) (1 << ((s) - 1))
#endif

#ifndef _SIG_ATOMIC_T_DEFINED
#define _SIG_ATOMIC_T_DEFINED
typedef int sig_atomic_t;
#endif

#define SIGHUP    1
#define SIGINT    2
#define SIGQUIT   3
#define SIGILL    4
#define SIGTRAP   5
#define SIGABRT   6
#define SIGBUS    7
#define SIGFPE    8
#define SIGKILL   9
#define SIGUSR1  10
#define SIGSEGV  11
#define SIGUSR2  12
#define SIGPIPE  13
#define SIGALRM  14
#define SIGTERM  15
#define SIGCHLD  17
#define SIGCONT  18
#define SIGSTOP  19
#define SIGTSTP  20
#define SIGTTIN  21
#define SIGTTOU  22
#define SIGXCPU  24
#define SIGXFSZ  25
#define SIGWINCH 28
#define SIGINFO  29

extern const char *const sys_siglist[NSIG];
extern const char *const sys_signame[NSIG];

struct sigaction {
	sig_t sa_handler;
	sigset_t sa_mask;
	int sa_flags;
};

struct sigvec {
	sig_t sv_handler;
	int sv_mask;
	int sv_flags;
};

sig_t signal(int, sig_t);
int sigaction(int, const struct sigaction *, struct sigaction *);
int sigvec(int, struct sigvec *, struct sigvec *);
int sigprocmask(int, const sigset_t *, sigset_t *);
int sigblock(int);
int sigsetmask(int);
int sigpause(int);
int kill(int, int);
int raise(int);

#endif				/* _SIGNAL_H_ */
