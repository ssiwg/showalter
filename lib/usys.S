/* Generated syscall stubs for pmax (mips64, -mabi=64, -EB) */
	.text
	.set noreorder
	.set noat

	.globl fork
	.ent fork
fork:
	li	$v0, 1		/* SYS_fork */
	syscall
	jr	$ra
	nop
	.end fork

	.globl exit
	.ent exit
exit:
	li	$v0, 2		/* SYS_exit */
	syscall
	jr	$ra
	nop
	.end exit

	.globl wait
	.ent wait
wait:
	li	$v0, 3		/* SYS_wait */
	syscall
	jr	$ra
	nop
	.end wait

	.globl pipe
	.ent pipe
pipe:
	li	$v0, 4		/* SYS_pipe */
	syscall
	jr	$ra
	nop
	.end pipe

	.globl read
	.ent read
read:
	li	$v0, 5		/* SYS_read */
	syscall
	jr	$ra
	nop
	.end read

	.globl write
	.ent write
write:
	li	$v0, 6		/* SYS_write */
	syscall
	jr	$ra
	nop
	.end write

	.globl close
	.ent close
close:
	li	$v0, 7		/* SYS_close */
	syscall
	jr	$ra
	nop
	.end close

	.globl kill
	.ent kill
kill:
	li	$v0, 8		/* SYS_kill */
	syscall
	jr	$ra
	nop
	.end kill

	.globl exec
	.ent exec
exec:
	li	$v0, 9		/* SYS_exec */
	syscall
	jr	$ra
	nop
	.end exec

	.globl open
	.ent open
open:
	li	$v0, 10		/* SYS_open */
	syscall
	jr	$ra
	nop
	.end open

	.globl mknod
	.ent mknod
mknod:
	li	$v0, 11		/* SYS_mknod */
	syscall
	jr	$ra
	nop
	.end mknod

	.globl unlink
	.ent unlink
unlink:
	li	$v0, 12		/* SYS_unlink */
	syscall
	jr	$ra
	nop
	.end unlink

	.globl fstat
	.ent fstat
fstat:
	li	$v0, 13		/* SYS_fstat */
	syscall
	jr	$ra
	nop
	.end fstat

	.globl link
	.ent link
link:
	li	$v0, 14		/* SYS_link */
	syscall
	jr	$ra
	nop
	.end link

	.globl mkdir
	.ent mkdir
mkdir:
	li	$v0, 15		/* SYS_mkdir */
	syscall
	jr	$ra
	nop
	.end mkdir

	.globl chdir
	.ent chdir
chdir:
	li	$v0, 16		/* SYS_chdir */
	syscall
	jr	$ra
	nop
	.end chdir

	.globl dup
	.ent dup
dup:
	li	$v0, 17		/* SYS_dup */
	syscall
	jr	$ra
	nop
	.end dup

	.globl getpid
	.ent getpid
getpid:
	li	$v0, 18		/* SYS_getpid */
	syscall
	jr	$ra
	nop
	.end getpid

	.globl sys_sbrk
	.ent sys_sbrk
sys_sbrk:
	li	$v0, 19		/* SYS_sbrk */
	syscall
	jr	$ra
	nop
	.end sys_sbrk

	.globl pause
	.ent pause
pause:
	li	$v0, 20		/* SYS_pause */
	syscall
	jr	$ra
	nop
	.end pause

	.globl uptime
	.ent uptime
uptime:
	li	$v0, 21		/* SYS_uptime */
	syscall
	jr	$ra
	nop
	.end uptime

	.globl sync
	.ent sync
sync:
	li	$v0, 22		/* SYS_sync */
	syscall
	jr	$ra
	nop
	.end sync

	.globl uname
	.ent uname
uname:
	li	$v0, 23		/* SYS_uname */
	syscall
	jr	$ra
	nop
	.end uname

	.globl getuid
	.ent getuid
getuid:
	li	$v0, 24		/* SYS_getuid */
	syscall
	jr	$ra
	nop
	.end getuid

	.globl getgid
	.ent getgid
getgid:
	li	$v0, 25		/* SYS_getgid */
	syscall
	jr	$ra
	nop
	.end getgid

	.globl setuid
	.ent setuid
setuid:
	li	$v0, 26		/* SYS_setuid */
	syscall
	jr	$ra
	nop
	.end setuid

	.globl setgid
	.ent setgid
setgid:
	li	$v0, 27		/* SYS_setgid */
	syscall
	jr	$ra
	nop
	.end setgid

	.globl rmdir
	.ent rmdir
rmdir:
	li	$v0, 28		/* SYS_rmdir */
	syscall
	jr	$ra
	nop
	.end rmdir

	.globl ioctl
	.ent ioctl
ioctl:
	li	$v0, 29		/* SYS_ioctl */
	syscall
	jr	$ra
	nop
	.end ioctl

	.globl lseek
	.ent lseek
lseek:
	li	$v0, 30		/* SYS_lseek */
	syscall
	jr	$ra
	nop
	.end lseek

	.globl geteuid
	.ent geteuid
geteuid:
	li	$v0, 31		/* SYS_geteuid */
	syscall
	jr	$ra
	nop
	.end geteuid

	.globl getegid
	.ent getegid
getegid:
	li	$v0, 32		/* SYS_getegid */
	syscall
	jr	$ra
	nop
	.end getegid

	.globl execve
	.ent execve
execve:
	li	$v0, 33		/* SYS_execve */
	syscall
	jr	$ra
	nop
	.end execve

	.globl umask
	.ent umask
umask:
	li	$v0, 34		/* SYS_umask */
	syscall
	jr	$ra
	nop
	.end umask

	.globl dup2
	.ent dup2
dup2:
	li	$v0, 35		/* SYS_dup2 */
	syscall
	jr	$ra
	nop
	.end dup2

	.globl getpgrp
	.ent getpgrp
getpgrp:
	li	$v0, 36		/* SYS_getpgrp */
	syscall
	jr	$ra
	nop
	.end getpgrp

	.globl setpgid
	.ent setpgid
setpgid:
	li	$v0, 37		/* SYS_setpgid */
	syscall
	jr	$ra
	nop
	.end setpgid

	.globl setpriority
	.ent setpriority
setpriority:
	li	$v0, 38		/* SYS_setpriority */
	syscall
	jr	$ra
	nop
	.end setpriority

	.globl lstat
	.ent lstat
lstat:
	li	$v0, 39		/* SYS_lstat */
	syscall
	jr	$ra
	nop
	.end lstat

	.globl readlink
	.ent readlink
readlink:
	li	$v0, 40		/* SYS_readlink */
	syscall
	jr	$ra
	nop
	.end readlink

	.globl tcgetattr
	.ent tcgetattr
tcgetattr:
	li	$v0, 41		/* SYS_tcgetattr */
	syscall
	jr	$ra
	nop
	.end tcgetattr

	.globl tcgetpgrp
	.ent tcgetpgrp
tcgetpgrp:
	li	$v0, 42		/* SYS_tcgetpgrp */
	syscall
	jr	$ra
	nop
	.end tcgetpgrp

	.globl tcsetpgrp
	.ent tcsetpgrp
tcsetpgrp:
	li	$v0, 43		/* SYS_tcsetpgrp */
	syscall
	jr	$ra
	nop
	.end tcsetpgrp

	.globl wait4
	.ent wait4
wait4:
	li	$v0, 44		/* SYS_wait4 */
	syscall
	jr	$ra
	nop
	.end wait4

	.globl sysctl
	.ent sysctl
sysctl:
	li	$v0, 45		/* SYS_sysctl */
	syscall
	jr	$ra
	nop
	.end sysctl

	.globl ps
	.ent ps
ps:
	li	$v0, 46		/* SYS_ps */
	syscall
	jr	$ra
	nop
	.end ps

	.globl _sigaction
	.ent _sigaction
_sigaction:
	li	$v0, 47		/* SYS_sigaction */
	syscall
	jr	$ra
	nop
	.end _sigaction

	.globl _sigprocmask
	.ent _sigprocmask
_sigprocmask:
	li	$v0, 48		/* SYS_sigprocmask */
	syscall
	jr	$ra
	nop
	.end _sigprocmask

	.globl _sigreturn
	.ent _sigreturn
_sigreturn:
	li	$v0, 49		/* SYS_sigreturn */
	syscall
	jr	$ra
	nop
	.end _sigreturn

	.globl _sigsuspend
	.ent _sigsuspend
_sigsuspend:
	li	$v0, 50		/* SYS_sigsuspend */
	syscall
	jr	$ra
	nop
	.end _sigsuspend

