#include <signal.h>
#include <unistd.h>

static sig_t u_handlers[NSIG];
static sigset_t u_blocked = 0ULL;
static int u_sig_inited = 0;

extern int _sigaction(int signo, const struct sigaction *act,
		      struct sigaction *oact);
extern int _sigprocmask(int how, const sigset_t * set, sigset_t * oset);
extern int _sigsuspend(const sigset_t * mask);
int kill(int, int);

static void ensure_sig(void)
{
	int i;

	if(u_sig_inited)
		return;
	for(i = 0; i < NSIG; i++)
		u_handlers[i] = SIG_DFL;
	u_sig_inited = 1;
}

sig_t signal(int signo, sig_t func)
{
	struct sigaction act, oact;

	ensure_sig();
	if(signo <= 0 || signo >= NSIG || func == SIG_ERR)
		return (SIG_ERR);
	if(signo == SIGKILL || signo == SIGSTOP)
		return (SIG_ERR);

	act.sa_handler = func;
	act.sa_mask = 0ULL;
	act.sa_flags = 0;

	if(sigaction(signo, &act, &oact) < 0)
		return (SIG_ERR);

	return (oact.sa_handler);
}

int sigaction(int signo, const struct sigaction *act, struct sigaction *oact)
{
	struct sigaction kact, koact;
	int ret;

	ensure_sig();
	if(signo <= 0 || signo >= NSIG)
		return (-1);
	if(act && (act->sa_handler == SIG_ERR ||
		   ((signo == SIGKILL || signo == SIGSTOP) &&
		    act->sa_handler != SIG_DFL)))
		return (-1);

	if(act) {
		kact = *act;
		kact.sa_mask &= ~(_SIGBIT(SIGKILL) | _SIGBIT(SIGSTOP));
	}

	ret = _sigaction(signo, act ? &kact : 0, oact ? &koact : 0);
	if(ret < 0)
		return (-1);

	if(oact)
		*oact = koact;
	if(act)
		u_handlers[signo] = act->sa_handler;
	return (0);
}

int sigprocmask(int how, const sigset_t *set, sigset_t *oset)
{
	sigset_t kset, koset;
	int ret;

	ensure_sig();
	if(set)
		kset = *set & ~(_SIGBIT(SIGKILL) | _SIGBIT(SIGSTOP));

	ret = _sigprocmask(how, set ? &kset : 0, oset ? &koset : 0);
	if(ret < 0)
		return (-1);

	if(oset)
		*oset = koset;
	if(set) {
		if(how == SIG_BLOCK)
			u_blocked |= kset;
		else if(how == SIG_UNBLOCK)
			u_blocked &= ~kset;
		else if(how == SIG_SETMASK)
			u_blocked = kset;
		u_blocked &= ~(_SIGBIT(SIGKILL) | _SIGBIT(SIGSTOP));
	}
	return (0);
}

int sigsuspend(const sigset_t *mask)
{
	sigset_t kmask;

	ensure_sig();
	kmask =
	    mask ? (*mask & ~(_SIGBIT(SIGKILL) | _SIGBIT(SIGSTOP))) : u_blocked;
	return (_sigsuspend(&kmask));
}

int sigblock(int mask)
{
	sigset_t set = (sigset_t) (unsigned int) mask;
	sigset_t oset;

	if(sigprocmask(SIG_BLOCK, &set, &oset) < 0)
		return (-1);
	return ((int) oset);
}

int sigsetmask(int mask)
{
	sigset_t set = (sigset_t) (unsigned int) mask;
	sigset_t oset;

	if(sigprocmask(SIG_SETMASK, &set, &oset) < 0)
		return (-1);
	return ((int) oset);
}

int sigpause(int mask)
{
	sigset_t temp = (sigset_t) (unsigned int) mask;

	return (sigsuspend(&temp));
}

int raise(int signo)
{
	sig_t h;

	ensure_sig();
	if(signo <= 0 || signo >= NSIG)
		return (-1);
	h = u_handlers[signo];
	if(h != SIG_DFL && h != SIG_IGN) {
		h(signo);
		return (0);
	}
	if(signo == SIGKILL || signo == SIGTERM || signo == SIGINT ||
	   signo == SIGQUIT || signo == SIGHUP || signo == SIGABRT)
		exit();
	return (0);
}

const char *const sys_siglist[NSIG] = {
	[0] = "Signal 0",
	[SIGHUP] = "Hangup",
	[SIGINT] = "Interrupt",
	[SIGQUIT] = "Quit",
	[SIGILL] = "Illegal instruction",
	[SIGTRAP] = "Trace/BPT trap",
	[SIGABRT] = "Abort trap",
	[SIGBUS] = "Bus error",
	[SIGFPE] = "Floating point exception",
	[SIGKILL] = "Killed",
	[SIGUSR1] = "User defined signal 1",
	[SIGSEGV] = "Segmentation fault",
	[SIGUSR2] = "User defined signal 2",
	[SIGPIPE] = "Broken pipe",
	[SIGALRM] = "Alarm clock",
	[SIGTERM] = "Terminated",
	[16] = "Signal 16",
	[SIGCHLD] = "Child exited",
	[SIGCONT] = "Continued",
	[SIGSTOP] = "Stopped (signal)",
	[SIGTSTP] = "Stopped",
	[SIGTTIN] = "Stopped (tty input)",
	[SIGTTOU] = "Stopped (tty output)",
	[23] = "Signal 23",
	[SIGXCPU] = "Cputime limit exceeded",
	[SIGXFSZ] = "Filesize limit exceeded",
	[26] = "Signal 26",
	[27] = "Signal 27",
	[28] = "Signal 28",
	[SIGINFO] = "Information request",
	[30] = "Signal 30",
	[31] = "Signal 31",
};

const char *const sys_signame[NSIG] = {
	[0] = "sig0",
	[SIGHUP] = "hup",
	[SIGINT] = "int",
	[SIGQUIT] = "quit",
	[SIGILL] = "ill",
	[SIGTRAP] = "trap",
	[SIGABRT] = "abrt",
	[SIGBUS] = "bus",
	[SIGFPE] = "fpe",
	[SIGKILL] = "kill",
	[SIGUSR1] = "usr1",
	[SIGSEGV] = "segv",
	[SIGUSR2] = "usr2",
	[SIGPIPE] = "pipe",
	[SIGALRM] = "alrm",
	[SIGTERM] = "term",
	[16] = "sig16",
	[SIGCHLD] = "chld",
	[SIGCONT] = "cont",
	[SIGSTOP] = "stop",
	[SIGTSTP] = "tstp",
	[SIGTTIN] = "ttin",
	[SIGTTOU] = "ttou",
	[23] = "sig23",
	[SIGXCPU] = "xcpu",
	[SIGXFSZ] = "xfsz",
	[26] = "sig26",
	[27] = "sig27",
	[28] = "sig28",
	[SIGINFO] = "info",
	[30] = "sig30",
	[31] = "sig31",
};

int sigvec(int signo, struct sigvec *vec, struct sigvec *ovec)
{
	struct sigaction act, oact;

	if(ovec) {
		if(sigaction(signo, 0, &oact) < 0)
			return (-1);
		ovec->sv_handler = oact.sa_handler;
		ovec->sv_mask = (int) oact.sa_mask;
		ovec->sv_flags = oact.sa_flags;
	}
	if(vec) {
		act.sa_handler = vec->sv_handler;
		act.sa_mask = (sigset_t) (unsigned int) vec->sv_mask;
		act.sa_flags = vec->sv_flags;
		if(sigaction(signo, &act, 0) < 0)
			return (-1);
	}
	return (0);
}

int killpg(int pgrp, int sig)
{
	if(pgrp <= 0)
		return (-1);
	return (kill(-pgrp, sig));
}

int sigemptyset(sigset_t *set)
{
	if(!set)
		return (-1);
	*set = 0ULL;
	return (0);
}

int sigaddset(sigset_t *set, int signo)
{
	if(!set || signo <= 0 || signo >= NSIG)
		return (-1);
	*set |= _SIGBIT(signo);
	return (0);
}
