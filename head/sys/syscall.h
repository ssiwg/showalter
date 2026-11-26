#ifndef _SYS_SYSCALL_H_
#define _SYS_SYSCALL_H_

#define SYS_syscall     0
#define SYS_exit        1
#define SYS_fork        2
#define SYS_getpid      20
#define SYS_kill        37

#define SYS_exec        59
#define SYS_execve      59
#define SYS_getpgrp     81
#define SYS_setpriority 97

#define SYS_setpgid     109
#define SYS_wait4       7
#define SYS_uptime      233
#define SYS_pause       299
#define SYS_wait        304
#define SYS_ps          305


#define SYS_read        3
#define SYS_write       4
#define SYS_open        5
#define SYS_close       6
#define SYS_link        9
#define SYS_unlink      10

#define SYS_chdir       12
#define SYS_mknod       14
#define SYS_chmod       15
#define SYS_chown       16

#define SYS_lseek       19
#define SYS_sync        36
#define SYS_dup         41
#define SYS_pipe        42

#define SYS_ioctl       54
#define SYS_readlink    58
#define SYS_umask       60
#define SYS_dup2        63

#define SYS_mkdir       136
#define SYS_rmdir       137
#define SYS_fstat       189
#define SYS_lstat       190

#define SYS_setuid      23
#define SYS_getuid      24
#define SYS_getgid      47

#define SYS_geteuid     49
#define SYS_getegid     50
#define SYS_uname       164
#define SYS_setgid      182

#define SYS_sbrk        69

#define SYS_sigaction   1006
#define SYS_sigprocmask 1007
#define SYS_sigsuspend  1008
#define SYS_sigreturn   1009

#define SYS_tcgetattr   1000
#define SYS_tcgetpgrp   1001
#define SYS_tcsetpgrp   1002
#define SYS_sysctl      1003

#endif /* _SYS_SYSCALL_H_ */
