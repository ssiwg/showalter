#ifndef _SYS_IOCTL_H_
#define _SYS_IOCTL_H_

#include <sys/types.h>

/*
 * 4.4BSD ioctl command encoding:
 *   bits 31..29 : direction (IOC_VOID, IOC_OUT, IOC_IN, IOC_INOUT)
 *   bits 28..16 : parameter byte length (13 bits, up to 8191 bytes)
 *   bits 15..8  : group / type character
 *   bits  7..0  : command number within group
 */
#define IOCPARM_MASK    0x1fffUL
#define IOCPARM_LEN(x)  (((x) >> 16) & IOCPARM_MASK)
#define IOCBASECMD(x)   ((x) & ~(IOCPARM_MASK << 16))
#define IOCGROUP(x)     (((x) >> 8) & 0xffUL)

#define IOCPARM_MAX     (IOCPARM_MASK + 1)
#define IOC_VOID        0x20000000UL	/* no parameters */
#define IOC_OUT         0x40000000UL	/* copy out parameters */
#define IOC_IN          0x80000000UL	/* copy in parameters */
#define IOC_INOUT       (IOC_IN | IOC_OUT)
#define IOC_DIRMASK     (IOC_VOID | IOC_OUT | IOC_IN)

#define _IOC(inout, group, num, len) \
  ((unsigned long)((inout) | (((len) & IOCPARM_MASK) << 16) | \
                   ((unsigned long)(unsigned char)(group) << 8) | \
                   (unsigned long)(num)))

#define _IO(g, n)       _IOC(IOC_VOID,  (g), (n), 0)
#define _IOR(g, n, t)   _IOC(IOC_OUT,   (g), (n), sizeof(t))
#define _IOW(g, n, t)   _IOC(IOC_IN,    (g), (n), sizeof(t))
#define _IOWR(g, n, t)  _IOC(IOC_INOUT, (g), (n), sizeof(t))

/* File / descriptor ioctls ('f') */
#define FIOCLEX         _IO('f', 1)	/* set close-on-exec on fd */
#define FIONCLEX        _IO('f', 2)	/* clear close-on-exec on fd */
#define FIONREAD        _IOR('f', 127, int)	/* get # bytes to read */
#define FIONBIO         _IOW('f', 126, int)	/* set/clear non-blocking i/o */
#define FIOASYNC        _IOW('f', 125, int)	/* set/clear async i/o */
#define FIOSETOWN       _IOW('f', 124, int)	/* set owner (pid or -pgrp) */
#define FIOGETOWN       _IOR('f', 123, int)	/* get owner (pid or -pgrp) */

/* Socket ioctls ('s') */
#define SIOCSHIWAT      _IOW('s', 0, int)	/* set high watermark */
#define SIOCGHIWAT      _IOR('s', 1, int)	/* get high watermark */
#define SIOCSLOWAT      _IOW('s', 2, int)	/* set low watermark */
#define SIOCGLOWAT      _IOR('s', 3, int)	/* get low watermark */
#define SIOCATMARK      _IOR('s', 7, int)	/* at oob mark? */
#define SIOCSPGRP       _IOW('s', 8, int)	/* set process group */
#define SIOCGPGRP       _IOR('s', 9, int)	/* get process group */

/* TTY / termios ioctls ('t') */
#ifndef _CC_T_DECLARED
typedef unsigned char cc_t;
#define _CC_T_DECLARED
#endif

#ifndef _SPEED_T_DECLARED
typedef unsigned int speed_t;
#define _SPEED_T_DECLARED
#endif

#ifndef _TCFLAG_T_DECLARED
typedef unsigned int tcflag_t;
#define _TCFLAG_T_DECLARED
#endif

#ifndef NCCS
#define NCCS 20
#endif

#ifndef _STRUCT_TERMIOS_DECLARED
struct termios {
	tcflag_t c_iflag;
	tcflag_t c_oflag;
	tcflag_t c_cflag;
	tcflag_t c_lflag;
	cc_t c_cc[NCCS];
	speed_t c_ispeed;
	speed_t c_ospeed;
};
#define _STRUCT_TERMIOS_DECLARED
#endif

#ifndef _STRUCT_WINSIZE_DECLARED
struct winsize {
	unsigned short ws_row;
	unsigned short ws_col;
	unsigned short ws_xpixel;
	unsigned short ws_ypixel;
};
#define _STRUCT_WINSIZE_DECLARED
#endif

#define TIOCMODG        _IOR('t', 3, int)	/* get modem bits */
#define TIOCMODS        _IOW('t', 4, int)	/* set modem bits */
#define TIOCEXCL        _IO('t', 13)	/* set exclusive use of tty */
#define TIOCNXCL        _IO('t', 14)	/* reset exclusive use of tty */
#define TIOCFLUSH       _IOW('t', 16, int)	/* flush buffers */
#define TIOCGETA        _IOR('t', 19, struct termios)	/* get termios struct */
#define TIOCSETA        _IOW('t', 20, struct termios)	/* set termios struct */
#define TIOCSETAW       _IOW('t', 21, struct termios)	/* drain output, set termios */
#define TIOCSETAF       _IOW('t', 22, struct termios)	/* drain, flush, set termios */
#define TIOCGETD        _IOR('t', 26, int)	/* get line discipline */
#define TIOCSETD        _IOW('t', 27, int)	/* set line discipline */
#define TIOCGDRAINWAIT  _IOR('t', 86, int)	/* get drain wait */
#define TIOCSDRAINWAIT  _IOW('t', 87, int)	/* set drain wait */
#define TIOCGWINSZ      _IOR('t', 104, struct winsize)	/* get window size */
#define TIOCSWINSZ      _IOW('t', 105, struct winsize)	/* set window size */
#define TIOCNOTTY       _IO('t', 113)	/* void tty association */
#define TIOCSCTTY       _IO('t', 97)	/* become controlling tty */
#define TIOCGPGRP       _IOR('t', 119, int)	/* get pgrp of tty */
#define TIOCSPGRP       _IOW('t', 118, int)	/* set pgrp of tty */
#define TIOCOUTQ        _IOR('t', 115, int)	/* output queue size */
#define TIOCSTI         _IOW('t', 114, char)	/* simulate terminal input */

#endif				/* _SYS_IOCTL_H_ */
