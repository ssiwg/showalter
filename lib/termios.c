#include <sys/types.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <termios.h>
#include <unistd.h>

speed_t cfgetispeed(const struct termios *t)
{
	if(!t) {
		errno = EINVAL;
		return (speed_t) 0;
	}
	return t->c_ispeed;
}

speed_t cfgetospeed(const struct termios *t)
{
	if(!t) {
		errno = EINVAL;
		return (speed_t) 0;
	}
	return t->c_ospeed;
}

int cfsetispeed(struct termios *t, speed_t speed)
{
	if(!t) {
		errno = EINVAL;
		return -1;
	}
	t->c_ispeed = speed;
	return 0;
}

int cfsetospeed(struct termios *t, speed_t speed)
{
	if(!t) {
		errno = EINVAL;
		return -1;
	}
	t->c_ospeed = speed;
	return 0;
}

void cfmakeraw(struct termios *t)
{
	if(!t)
		return;

	t->c_iflag &=
	    ~(IGNBRK | BRKINT | PARMRK | ISTRIP | INLCR | IGNCR | ICRNL | IXON);
	t->c_oflag &= ~OPOST;
	t->c_lflag &= ~(ECHO | ECHONL | ICANON | ISIG | IEXTEN);
	t->c_cflag &= ~(CSIZE | PARENB);
	t->c_cflag |= CS8;
	t->c_cc[VMIN] = 1;
	t->c_cc[VTIME] = 0;
}

int tcgetattr(int fd, struct termios *t)
{
	if(!t) {
		errno = EINVAL;
		return -1;
	}
	return ioctl(fd, TIOCGETA, t);
}

int tcsetattr(int fd, int optional_actions, const struct termios *t)
{
	unsigned long req;

	if(!t) {
		errno = EINVAL;
		return -1;
	}

	switch (optional_actions) {
	case TCSANOW:
		req = TIOCSETA;
		break;
	case TCSADRAIN:
		req = TIOCSETAW;
		break;
	case TCSAFLUSH:
		req = TIOCSETAF;
		break;
	default:
		errno = EINVAL;
		return -1;
	}

	return ioctl(fd, req, (void *) t);
}

int tcsendbreak(int fd, int duration)
{
	unsigned int secs;

	if(!isatty(fd)) {
		errno = ENOTTY;
		return -1;
	}
#ifdef TIOCSBRK
#ifdef TIOCCBRK
	if(ioctl(fd, TIOCSBRK, 0) < 0)
		return -1;
	secs =
	    (duration <=
	     0) ? 1U : (unsigned int) (((duration * 250U) + 999U) / 1000U);
	if(secs == 0U)
		secs = 1U;
	sleep(secs);
	return ioctl(fd, TIOCCBRK, 0);
#endif
#endif

	(void) duration;
	secs =
	    (duration <=
	     0) ? 1U : (unsigned int) (((duration * 250U) + 999U) / 1000U);
	if(secs == 0U)
		secs = 1U;
	sleep(secs);
	return 0;
}

int tcdrain(int fd)
{
	if(!isatty(fd)) {
		errno = ENOTTY;
		return -1;
	}
#ifdef TIOCDRAIN
	return ioctl(fd, TIOCDRAIN, 0);
#else
	return 0;
#endif
}

int tcflush(int fd, int queue_selector)
{
	int mode;

	switch (queue_selector) {
	case TCIFLUSH:
		mode = 1;
		break;
	case TCOFLUSH:
		mode = 2;
		break;
	case TCIOFLUSH:
		mode = 3;
		break;
	default:
		errno = EINVAL;
		return -1;
	}

	return ioctl(fd, TIOCFLUSH, &mode);
}

int tcflow(int fd, int action)
{
	struct termios t;

	if(tcgetattr(fd, &t) < 0)
		return -1;

	switch (action) {
	case TCOOFF:
#ifdef TIOCSTOP
		return ioctl(fd, TIOCSTOP, 0);
#else
		if(t.c_cc[VSTOP] != _POSIX_VDISABLE) {
			cc_t ch = t.c_cc[VSTOP];
			return (write(fd, &ch, 1) == 1) ? 0 : -1;
		}
		return 0;
#endif
	case TCOON:
#ifdef TIOCSTART
		return ioctl(fd, TIOCSTART, 0);
#else
		if(t.c_cc[VSTART] != _POSIX_VDISABLE) {
			cc_t ch = t.c_cc[VSTART];
			return (write(fd, &ch, 1) == 1) ? 0 : -1;
		}
		return 0;
#endif
	case TCIOFF:
		if(t.c_iflag & IXOFF) {
			if(t.c_cc[VSTOP] != _POSIX_VDISABLE) {
				cc_t ch = t.c_cc[VSTOP];
				return (write(fd, &ch, 1) == 1) ? 0 : -1;
			}
		}
		return 0;
	case TCION:
		if(t.c_iflag & IXOFF) {
			if(t.c_cc[VSTART] != _POSIX_VDISABLE) {
				cc_t ch = t.c_cc[VSTART];
				return (write(fd, &ch, 1) == 1) ? 0 : -1;
			}
		}
		return 0;
	default:
		errno = EINVAL;
		return -1;
	}
}

pid_t tcgetsid(int fd)
{
	pid_t pgrp = 0;

	if(ioctl(fd, TIOCGPGRP, &pgrp) < 0)
		return (pid_t) - 1;
	return pgrp;
}
