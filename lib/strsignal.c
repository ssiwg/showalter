#include <stddef.h>
#include <string.h>

char *strsignal(int sig)
{
	static char buf[32];
	const char *name;
	unsigned int u;
	char digits[16];
	int i = 0, k = 0;

	switch (sig) {
	case 1:
		name = "Hangup";
		break;
	case 2:
		name = "Interrupt";
		break;
	case 3:
		name = "Quit";
		break;
	case 4:
		name = "Illegal instruction";
		break;
	case 6:
		name = "Aborted";
		break;
	case 8:
		name = "Floating point exception";
		break;
	case 9:
		name = "Killed";
		break;
	case 11:
		name = "Segmentation fault";
		break;
	case 13:
		name = "Broken pipe";
		break;
	case 14:
		name = "Alarm clock";
		break;
	case 15:
		name = "Terminated";
		break;
	default:{
			const char *prefix = "Signal ";

			while(prefix[i] != '\0' && i < (int) sizeof(buf) - 1) {
				buf[i] = prefix[i];
				i++;
			}
			if(sig < 0 && i < (int) sizeof(buf) - 1) {
				buf[i++] = '-';
				u = (unsigned int) (-(long) sig);
			} else {
				u = (unsigned int) sig;
			}
			do {
				digits[k++] = (char) ('0' + (u % 10U));
				u /= 10U;
			} while(u > 0U && k < (int) sizeof(digits));
			while(k > 0 && i < (int) sizeof(buf) - 1) {
				buf[i++] = digits[--k];
			}
			buf[i] = '\0';
			return buf;
		}
	}

	i = 0;
	while(name[i] != '\0' && i < (int) sizeof(buf) - 1) {
		buf[i] = name[i];
		i++;
	}
	buf[i] = '\0';
	return buf;
}
