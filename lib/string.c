#include "sys/types.h"
#include <string.h>
#include <errno.h>

char *strcat(char *dst, const char *src)
{
	char *p = dst;
	while(*p)
		p++;
	while((*p++ = *src++) != '\0');
	return dst;
}

char *strncat(char *dst, const char *src, uint n)
{
	char *p = dst;
	while(*p)
		p++;
	while(n-- > 0 && (*p = *src) != '\0') {
		p++;
		src++;
	}
	*p = '\0';
	return dst;
}

char *strncpy(char *dst, const char *src, uint n)
{
	uint i = 0;
	while(i < n && src[i] != '\0') {
		dst[i] = src[i];
		i++;
	}
	while(i < n) {
		dst[i] = '\0';
		i++;
	}
	return dst;
}

char *strrchr(const char *s, int c)
{
	const char *last = 0;
	char target = (char) c;
	for(; *s; s++) {
		if(*s == target)
			last = s;
	}
	if(target == '\0')
		return (char *) s;
	return (char *) last;
}

char *strchr(const char *s, int c)
{
	char target = (char) c;
	for(; *s; s++) {
		if(*s == target)
			return (char *) s;
	}
	if(target == '\0')
		return (char *) s;
	return 0;
}

int strncmp(const char *p, const char *q, uint n)
{
	while(n > 0 && *p && *p == *q) {
		p++;
		q++;
		n--;
	}
	if(n == 0)
		return 0;
	return (uchar) * p - (uchar) * q;
}

char *strerror(int errnum)
{
	static char unknown_buf[32];
	const char *msg;

	switch (errnum) {
	case 0:
		msg = "No error";
		break;
	case EPERM:
		msg = "Operation not permitted";
		break;
	case ENOENT:
		msg = "No such file or directory";
		break;
	case ESRCH:
		msg = "No such process";
		break;
	case EINTR:
		msg = "Interrupted system call";
		break;
	case EIO:
		msg = "Input/output error";
		break;
	case ENXIO:
		msg = "No such device or address";
		break;
	case E2BIG:
		msg = "Argument list too long";
		break;
	case ENOEXEC:
		msg = "Exec format error";
		break;
	case EBADF:
		msg = "Bad file descriptor";
		break;
	case ECHILD:
		msg = "No child processes";
		break;
	case EAGAIN:
		msg = "Resource temporarily unavailable";
		break;
	case ENOMEM:
		msg = "Cannot allocate memory";
		break;
	case EACCES:
		msg = "Permission denied";
		break;
	case EFAULT:
		msg = "Bad address";
		break;
	case ENOTBLK:
		msg = "Block device required";
		break;
	case EBUSY:
		msg = "Device or resource busy";
		break;
	case EEXIST:
		msg = "File exists";
		break;
	case EXDEV:
		msg = "Invalid cross-device link";
		break;
	case ENODEV:
		msg = "No such device";
		break;
	case ENOTDIR:
		msg = "Not a directory";
		break;
	case EISDIR:
		msg = "Is a directory";
		break;
	case EINVAL:
		msg = "Invalid argument";
		break;
	case ENFILE:
		msg = "Too many open files in system";
		break;
	case EMFILE:
		msg = "Too many open files";
		break;
	case ENOTTY:
		msg = "Inappropriate ioctl for device";
		break;
	case ETXTBSY:
		msg = "Text file busy";
		break;
	case EFBIG:
		msg = "File too large";
		break;
	case ENOSPC:
		msg = "No space left on device";
		break;
	case ESPIPE:
		msg = "Illegal seek";
		break;
	case EROFS:
		msg = "Read-only file system";
		break;
	case EMLINK:
		msg = "Too many links";
		break;
	case EPIPE:
		msg = "Broken pipe";
		break;
	case EDOM:
		msg = "Numerical argument out of domain";
		break;
	case ERANGE:
		msg = "Numerical result out of range";
		break;
	case EILSEQ:
		msg = "Illegal byte sequence";
		break;
	case ELOOP:
		msg = "Too many levels of symbolic links";
		break;
	case ENAMETOOLONG:
		msg = "File name too long";
		break;
	case ENOSYS:
		msg = "Function not implemented";
		break;
	default:{
			const char *prefix = "Unknown error ";
			char digits[16];
			int i = 0, j = 0, k = 0;
			unsigned int u;

			while(prefix[j] != '\0'
			      && i < (int) sizeof(unknown_buf) - 1) {
				unknown_buf[i++] = prefix[j++];
			}
			if(errnum < 0 && i < (int) sizeof(unknown_buf) - 1) {
				unknown_buf[i++] = '-';
				u = (unsigned int) (-(long) errnum);
			} else {
				u = (unsigned int) errnum;
			}
			do {
				digits[k++] = (char) ('0' + (u % 10U));
				u /= 10U;
			} while(u > 0U && k < (int) sizeof(digits));
			while(k > 0 && i < (int) sizeof(unknown_buf) - 1) {
				unknown_buf[i++] = digits[--k];
			}
			unknown_buf[i] = '\0';
			return unknown_buf;
		}
	}

	return (char *) msg;
}

static unsigned char ascii_tolower(unsigned char c)
{
	if(c >= 'A' && c <= 'Z')
		return (unsigned char) (c + ('a' - 'A'));
	return c;
}

int strcasecmp(const char *s1, const char *s2)
{
	const unsigned char *p1 = (const unsigned char *) s1;
	const unsigned char *p2 = (const unsigned char *) s2;
	unsigned char c1, c2;

	do {
		c1 = ascii_tolower(*p1++);
		c2 = ascii_tolower(*p2++);
		if(c1 != c2)
			return (int) c1 - (int) c2;
	} while(c1 != '\0');

	return 0;
}

int strncasecmp(const char *s1, const char *s2, uint n)
{
	const unsigned char *p1 = (const unsigned char *) s1;
	const unsigned char *p2 = (const unsigned char *) s2;
	unsigned char c1, c2;

	if(n == 0)
		return 0;

	do {
		c1 = ascii_tolower(*p1++);
		c2 = ascii_tolower(*p2++);
		if(c1 != c2)
			return (int) c1 - (int) c2;
		if(c1 == '\0')
			return 0;
	} while(--n > 0);

	return 0;
}

void bcopy(const void *src, void *dst, size_t n)
{
	memmove(dst, src, (int) n);
}

char *strstr(const char *haystack, const char *needle)
{
	size_t nlen;

	if(!haystack || !needle)
		return 0;
	if(*needle == '\0')
		return (char *) haystack;
	nlen = strlen(needle);
	for(; *haystack != '\0'; haystack++) {
		if(*haystack == *needle && strncmp(haystack, needle, nlen) == 0)
			return (char *) haystack;
	}
	return 0;
}

size_t strlcpy(char *dst, const char *src, size_t dsize)
{
	const char *osrc = src;
	size_t nleft = dsize;

	if(nleft != 0) {
		while(--nleft != 0) {
			if((*dst++ = *src++) == '\0')
				break;
		}
	}
	if(nleft == 0) {
		if(dsize != 0)
			*dst = '\0';
		while(*src++);
	}
	return (size_t) (src - osrc - 1);
}

size_t strlcat(char *dst, const char *src, size_t dsize)
{
	const char *odst = dst;
	const char *osrc = src;
	size_t n = dsize;
	size_t dlen;

	while(n-- != 0 && *dst != '\0')
		dst++;
	dlen = (size_t) (dst - odst);
	n = dsize - dlen;

	if(n-- == 0)
		return dlen + strlen(src);
	while(*src != '\0') {
		if(n != 0) {
			*dst++ = *src;
			n--;
		}
		src++;
	}
	*dst = '\0';
	return dlen + (size_t) (src - osrc);
}

char *strdup(const char *s)
{
	size_t len;
	char *copy;

	if(s == NULL)
		return NULL;
	len = (size_t) strlen(s) + 1u;
	copy = (char *) malloc(len);
	if(copy != NULL)
		memcpy(copy, s, (uint) len);
	return copy;
}

char *strtok_r(char *str, const char *delim, char **saveptr)
{
	char *s;

	if(str != NULL)
		s = str;
	else if(saveptr != NULL && *saveptr != NULL)
		s = *saveptr;
	else
		return NULL;

	while(*s != '\0' && strchr(delim, *s) != NULL)
		s++;
	if(*s == '\0') {
		if(saveptr != NULL)
			*saveptr = s;
		return NULL;
	}

	str = s;
	while(*s != '\0' && strchr(delim, *s) == NULL)
		s++;
	if(*s != '\0') {
		*s = '\0';
		if(saveptr != NULL)
			*saveptr = s + 1;
	} else if(saveptr != NULL) {
		*saveptr = s;
	}
	return str;
}

void *memchr(const void *s, int c, size_t n)
{
	const unsigned char *p = (const unsigned char *) s;
	unsigned char uc = (unsigned char) c;
	size_t i;

	for(i = 0; i < n; i++) {
		if(p[i] == uc)
			return (void *) (p + i);
	}
	return NULL;
}
