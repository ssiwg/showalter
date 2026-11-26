#include <ctype.h>
#include <sys/types.h>
#include <stdlib.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

static char digits[] = "0123456789abcdef";

FILE __sF[3] = {
	{._file = 0,._flags = __SRD },
	{._file = 1,._flags = __SWR | __SLBF },
	{._file = 2,._flags = __SWR | __SNBF }
};

struct fmt_buf {
	char *dst;
	size_t cap;
	size_t pos;
};

static int file_to_fd(FILE *fp)
{
	if(fp == NULL)
		return 2;
	if(fp->_file >= 0)
		return fp->_file;
	if(fp == stdin)
		return 0;
	if(fp == stdout)
		return 1;
	if(fp == stderr)
		return 2;
	return 2;
}

static void buf_putc(struct fmt_buf *b, char c)
{
	if(b->pos + 1u < b->cap)
		b->dst[b->pos] = c;
	b->pos++;
}

static void buf_puts(struct fmt_buf *b, const char *s)
{
	if(s == NULL)
		s = "(null)";
	while(*s != '\0')
		buf_putc(b, *s++);
}

static void buf_pad(struct fmt_buf *b, char padch, int count)
{
	while(count-- > 0)
		buf_putc(b, padch);
}

static void
buf_put_str_fmt(struct fmt_buf *b, const char *s, int width, int left_align)
{
	size_t len;
	int pad;

	if(s == NULL)
		s = "(null)";
	len = strlen(s);
	pad = (width > (int) len) ? (width - (int) len) : 0;

	if(!left_align && pad > 0)
		buf_pad(b, ' ', pad);
	buf_puts(b, s);
	if(left_align && pad > 0)
		buf_pad(b, ' ', pad);
}

static void
buf_put_num_fmt(struct fmt_buf *b, unsigned long long mag, int neg, int base,
		int width, int left_align, char padch)
{
	char tmp[64];
	int n = 0;
	int total_len;
	int pad;

	do {
		tmp[n++] = digits[mag % (unsigned long long) base];
		mag /= (unsigned long long) base;
	} while(mag != 0ULL && n < (int) sizeof(tmp));

	total_len = n + (neg ? 1 : 0);
	pad = (width > total_len) ? (width - total_len) : 0;

	if(left_align) {
		if(neg)
			buf_putc(b, '-');
		for(int i = n - 1; i >= 0; i--)
			buf_putc(b, tmp[i]);
		if(pad > 0)
			buf_pad(b, ' ', pad);
		return;
	}

	if(padch == '0') {
		if(neg)
			buf_putc(b, '-');
		if(pad > 0)
			buf_pad(b, '0', pad);
		for(int i = n - 1; i >= 0; i--)
			buf_putc(b, tmp[i]);
	} else {
		if(pad > 0)
			buf_pad(b, ' ', pad);
		if(neg)
			buf_putc(b, '-');
		for(int i = n - 1; i >= 0; i--)
			buf_putc(b, tmp[i]);
	}
}

static void buf_putptr(struct fmt_buf *b, unsigned long long x)
{
	int i;

	buf_puts(b, "0x");
	for(i = 0; i < (int) (sizeof(unsigned long long) * 2u); i++) {
		buf_putc(b,
			 digits[(x >>
				 ((sizeof(unsigned long long) * 2u - 1u -
				   (size_t) i) * 4u)) & 0xfu]);
	}
}

int vsnprintf(char *str, size_t size, const char *fmt, va_list ap)
{
	struct fmt_buf b;
	const char *p;

	b.dst = str;
	b.cap = size;
	b.pos = 0u;

	if(fmt == NULL) {
		if(size > 0u && str != NULL)
			str[0] = '\0';
		return 0;
	}

	for(p = fmt; *p != '\0'; p++) {
		int left_align = 0;
		char padch = ' ';
		int width = 0;
		int long_cnt = 0;

		if(*p != '%') {
			buf_putc(&b, *p);
			continue;
		}

		p++;
		if(*p == '\0')
			break;

		for(;;) {
			if(*p == '-') {
				left_align = 1;
				p++;
			} else if(*p == '0') {
				padch = '0';
				p++;
			} else {
				break;
			}
		}

		while(*p >= '0' && *p <= '9') {
			width = width * 10 + (*p - '0');
			p++;
		}

		while(*p == 'l') {
			long_cnt++;
			p++;
		}

		if(*p == '\0')
			break;

		switch (*p) {
		case 'd':
		case 'i':{
				long long val;
				int neg = 0;
				unsigned long long mag;

				if(long_cnt >= 2)
					val = va_arg(ap, long long);
				else if(long_cnt == 1)
					val = (long long) va_arg(ap, long);
				else
					val = (long long) va_arg(ap, int);

				if(val < 0) {
					neg = 1;
					mag =
					    (unsigned long long) (-(val + 1)) +
					    1ULL;
				} else {
					mag = (unsigned long long) val;
				}
				buf_put_num_fmt(&b, mag, neg, 10, width,
						left_align, padch);
				break;
			}
		case 'u':{
				unsigned long long mag;

				if(long_cnt >= 2)
					mag = va_arg(ap, unsigned long long);
				else if(long_cnt == 1)
					mag =
					    (unsigned long long) va_arg(ap,
									unsigned
									long);
				else
					mag =
					    (unsigned long long) va_arg(ap,
									unsigned
									int);

				buf_put_num_fmt(&b, mag, 0, 10, width,
						left_align, padch);
				break;
			}
		case 'x':
		case 'X':{
				unsigned long long mag;

				if(long_cnt >= 2)
					mag = va_arg(ap, unsigned long long);
				else if(long_cnt == 1)
					mag =
					    (unsigned long long) va_arg(ap,
									unsigned
									long);
				else
					mag =
					    (unsigned long long) va_arg(ap,
									unsigned
									int);

				buf_put_num_fmt(&b, mag, 0, 16, width,
						left_align, padch);
				break;
			}
		case 'p':
			buf_putptr(&b,
				   (unsigned long long) va_arg(ap, uintptr_t));
			break;
		case 's':
			buf_put_str_fmt(&b, va_arg(ap, const char *), width,
					left_align);
			break;
		case 'c':{
				char ch_buf[2];
				ch_buf[0] = (char) va_arg(ap, int);
				ch_buf[1] = '\0';
				buf_put_str_fmt(&b, ch_buf, width, left_align);
				break;
			}
		case '%':
			buf_putc(&b, '%');
			break;
		default:
			buf_putc(&b, '%');
			buf_putc(&b, *p);
			break;
		}
	}

	if(size > 0u && str != NULL) {
		if(b.pos < size)
			str[b.pos] = '\0';
		else
			str[size - 1u] = '\0';
	}

	return (int) b.pos;
}

int snprintf(char *str, size_t size, const char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsnprintf(str, size, fmt, ap);
	va_end(ap);
	return n;
}

int vasprintf(char **strp, const char *fmt, va_list ap)
{
	va_list ap_copy;
	int needed;
	char *buf;

	if(strp == NULL)
		return -1;

	va_copy(ap_copy, ap);
	needed = vsnprintf(NULL, 0u, fmt, ap_copy);
	va_end(ap_copy);

	if(needed < 0) {
		*strp = NULL;
		return -1;
	}

	buf = (char *) malloc((size_t) needed + 1u);
	if(buf == NULL) {
		*strp = NULL;
		return -1;
	}

	vsnprintf(buf, (size_t) needed + 1u, fmt, ap);
	*strp = buf;
	return needed;
}

int asprintf(char **strp, const char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vasprintf(strp, fmt, ap);
	va_end(ap);
	return n;
}

int vdprintf(int fd, const char *fmt, va_list ap)
{
	char stack_buf[512];
	char *dyn_buf = NULL;
	va_list ap_copy;
	int needed;
	int written;

	va_copy(ap_copy, ap);
	needed = vsnprintf(stack_buf, sizeof(stack_buf), fmt, ap_copy);
	va_end(ap_copy);

	if(needed < 0)
		return -1;

	if((size_t) needed < sizeof(stack_buf)) {
		written = write(fd, stack_buf, (size_t) needed);
		return written;
	}

	dyn_buf = (char *) malloc((size_t) needed + 1u);
	if(dyn_buf == NULL)
		return -1;

	vsnprintf(dyn_buf, (size_t) needed + 1u, fmt, ap);
	written = write(fd, dyn_buf, (size_t) needed);
	free(dyn_buf);
	return written;
}

int dprintf(int fd, const char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vdprintf(fd, fmt, ap);
	va_end(ap);
	return n;
}

int
 (vfprintf) (FILE * fp, const char *fmt, va_list ap) {
	return vdprintf(file_to_fd(fp), fmt, ap);
}

int
 (fprintf) (FILE * fp, const char *fmt, ...) {
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vfprintf(fp, fmt, ap);
	va_end(ap);
	return n;
}

int fvffprintf(FILE *fp, const char *fmt, va_list ap)
{
	return vdprintf(file_to_fd(fp), fmt, ap);
}

int ffprintf(FILE *fp, const char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = fvffprintf(fp, fmt, ap);
	va_end(ap);
	return n;
}

void perror(const char *s)
{
	if(s != NULL && *s != '\0')
		dprintf(2, "%s: error\n", s);
	else
		dprintf(2, "error\n");
}

#undef putchar
int putchar(int c)
{
	unsigned char ch = (unsigned char) c;

	if(write(1, &ch, 1) != 1)
		return EOF;
	return (int) ch;
}

#undef fputc
int fputc(int c, FILE *fp)
{
	unsigned char ch = (unsigned char) c;

	if(write(file_to_fd(fp), &ch, 1) != 1)
		return EOF;
	return (int) ch;
}

int vprintf(const char *fmt, va_list ap)
{
	return vdprintf(1, fmt, ap);
}

int printf(const char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vdprintf(1, fmt, ap);
	va_end(ap);
	return n;
}

void progprintf(const char *fmt, ...)
{
	va_list ap;

	va_start(ap, fmt);
	vprintf(fmt, ap);
	va_end(ap);
}

FILE *funopen(const void *cookie,
	      int (*readfn)(void *, char *, int),
	      int(*writefn)(void *, const char *, int),
	      off_t(*seekfn)(void *, off_t, int), int(*closefn)(void *))
{
	FILE *fp =(FILE *) malloc(sizeof(*fp));

	if(fp == NULL)
		return NULL;
	memset(fp, 0, sizeof(*fp));
	fp->_file = -1;
	fp->_cookie = (void *) (uintptr_t) cookie;
	fp->_read = readfn;
	fp->_write = writefn;
	fp->_seek = seekfn;
	fp->_close = closefn;
	if(readfn != NULL && writefn != NULL)
		fp->_flags = __SRW | __SNBF;
	else if(readfn != NULL)
		fp->_flags = __SRD | __SNBF;
	else if(writefn != NULL)
		fp->_flags = __SWR | __SNBF;
	else
		fp->_flags = __SNBF;
	return fp;
}

char *fgetln(int fd, size_t *lenp)
{
	static char *line = NULL;
	static size_t cap = 0u;
	size_t len = 0u;
	char c;

	if(fd < 0 || lenp == NULL)
		return NULL;

	for(;;) {
		int r = read(fd, &c, 1);
		if(r <= 0) {
			if(len == 0u)
				return NULL;
			break;
		}

		if(len + 2u > cap) {
			size_t ncap = (cap == 0u) ? 128u : cap * 2u;
			char *next = (char *) malloc(ncap);
			if(next == NULL)
				return NULL;
			if(len > 0u)
				memmove(next, line, len);
			if(line != NULL)
				free(line);
			line = next;
			cap = ncap;
		}

		line[len++] = c;
		if(c == '\n')
			break;
	}

	line[len] = '\0';
	*lenp = len;
	return line;
}

char *fparseln(int fd, size_t *lenp, size_t *lineno, const char delim[3],
	       int flags)
{
	char esc = (delim && delim[0]) ? delim[0] : '\\';
	char cont = (delim && delim[1]) ? delim[1] : '\\';
	char comm = (delim && delim[2]) ? delim[2] : '#';
	char *buf = NULL;
	size_t cap = 0u;
	size_t len = 0u;
	int escaped = 0;

	(void) flags;

	for(;;) {
		size_t rlen = 0u;
		char *raw = fgetln(fd, &rlen);
		size_t i;
		int continued = 0;

		if(raw == NULL)
			break;

		if(lineno != NULL)
			(*lineno)++;

		for(i = 0u; i < rlen; i++) {
			char ch = raw[i];

			if(!escaped && comm != '\0' && ch == comm)
				break;

			if(!escaped && ch == esc) {
				escaped = 1;
				continue;
			}

			if(escaped && ch == '\n' && cont != '\0') {
				escaped = 0;
				continued = 1;
				continue;
			}

			escaped = 0;
			if(ch == '\n')
				continue;

			if(len + 2u > cap) {
				size_t ncap = (cap == 0u) ? 128u : cap * 2u;
				char *next = (char *) malloc(ncap);
				if(next == NULL) {
					if(buf != NULL)
						free(buf);
					return NULL;
				}
				if(len > 0u)
					memmove(next, buf, len);
				if(buf != NULL)
					free(buf);
				buf = next;
				cap = ncap;
			}

			buf[len++] = ch;
		}

		if(!continued)
			break;
	}

	if(buf == NULL && len == 0u)
		return NULL;

	if(buf == NULL) {
		buf = (char *) malloc(1u);
		if(buf == NULL)
			return NULL;
	}
	buf[len] = '\0';
	if(lenp != NULL)
		*lenp = len;
	return buf;
}

int vsprintf(char *str, const char *fmt, va_list ap)
{
	return vsnprintf(str, (size_t) -1, fmt, ap);
}

int fflush(FILE *fp)
{
	if(fp == NULL)
		return 0;
	return 0;
}

int fpurge(FILE *fp)
{
	if(fp == NULL)
		return EOF;
	return 0;
}

int setvbuf(FILE *fp, char *buf, int mode, size_t size)
{
	(void) buf;
	(void) size;
	if(fp == NULL)
		return EOF;
	fp->_flags &= ~(__SLBF | __SNBF);
	if(mode == _IONBF)
		fp->_flags |= __SNBF;
	else if(mode == _IOLBF)
		fp->_flags |= __SLBF;
	return 0;
}

int fputs(const char *s, FILE *fp)
{
	size_t len;
	int n;

	if(s == NULL || fp == NULL)
		return EOF;
	len = strlen(s);
	if(len == 0u)
		return 0;
	if(fp->_file < 0 && fp->_write != NULL) {
		n = fp->_write(fp->_cookie, s, (int) len);
		return (n < 0) ? EOF : 0;
	}
	n = write(file_to_fd(fp), s, (int) len);
	return (n < 0) ? EOF : 0;
}

int fclose(FILE *fp)
{
	int r = 0;

	if(fp == NULL)
		return EOF;
	if(fflush(fp) != 0)
		r = EOF;
	if(fp->_file < 0) {
		if(fp->_close != NULL) {
			if(fp->_close(fp->_cookie) < 0)
				r = EOF;
		}
		if(fp != stdin && fp != stdout && fp != stderr)
			free(fp);
	} else if(fp != stdin && fp != stdout && fp != stderr) {
		if(close(fp->_file) < 0)
			r = EOF;
		free(fp);
	}
	return r;
}

int __swbuf(int c, FILE *fp)
{
	return fputc(c, fp);
}

static int parse_stdio_mode(const char *mode, int *oflags, short *sflags)
{
	int rd = 0, wr = 0, app = 0, plus = 0;
	const char *p = mode;

	if(p == NULL || *p == '\0')
		return -1;

	if(*p == 'r') {
		rd = 1;
	} else if(*p == 'w') {
		wr = 1;
	} else if(*p == 'a') {
		wr = 1;
		app = 1;
	} else {
		return -1;
	}

	for(p++; *p != '\0'; p++) {
		if(*p == '+')
			plus = 1;
		else if(*p == 'b');
	}

	if(plus) {
		*oflags = O_RDWR | (wr
				    && !app ? (O_CREAT | O_TRUNC) : 0) | (app
									  ?
									  (O_CREAT
									   |
									   O_APPEND)
									  : 0);
		*sflags = __SRW;
	} else if(rd) {
		*oflags = O_RDONLY;
		*sflags = __SRD;
	} else {
		*oflags = O_WRONLY | O_CREAT | (app ? O_APPEND : O_TRUNC);
		*sflags = __SWR;
	}
	return 0;
}

FILE *fdopen(int fd, const char *mode)
{
	int oflags;
	short sflags;
	FILE *fp;

	if(fd < 0 || parse_stdio_mode(mode, &oflags, &sflags) != 0)
		return NULL;

	fp = (FILE *) malloc(sizeof(*fp));
	if(fp == NULL)
		return NULL;
	memset(fp, 0, sizeof(*fp));
	fp->_file = (short) fd;
	fp->_flags = sflags;
	return fp;
}

FILE *fopen(const char *path, const char *mode)
{
	int oflags;
	short sflags;
	int fd;
	FILE *fp;

	if(path == NULL || parse_stdio_mode(mode, &oflags, &sflags) != 0)
		return NULL;

	fd = open(path, oflags, 0666);
	if(fd < 0)
		return NULL;

	fp = fdopen(fd, mode);
	if(fp == NULL)
		close(fd);
	return fp;
}

FILE *freopen(const char *path, const char *mode, FILE *fp)
{
	int oflags;
	short sflags;
	int fd;

	if(fp == NULL || path == NULL
	   || parse_stdio_mode(mode, &oflags, &sflags) != 0)
		return NULL;

	if(fp->_file >= 0 && fp != stdin && fp != stdout && fp != stderr)
		close(fp->_file);

	fd = open(path, oflags, 0666);
	if(fd < 0) {
		fp->_flags |= __SERR;
		return NULL;
	}

	fp->_file = (short) fd;
	fp->_flags = sflags;
	fp->_r = 0;
	fp->_w = 0;
	fp->_offset = 0;
	return fp;
}

int __srget(FILE *fp)
{
	unsigned char ch;
	ssize_t n;

	if(fp == NULL)
		return EOF;
	if(fp->_flags & (__SEOF | __SERR))
		return EOF;

	if(fp->_file < 0 && fp->_read != NULL) {
		n = fp->_read(fp->_cookie, (char *) &ch, 1);
	} else {
		n = read(file_to_fd(fp), &ch, 1);
	}

	if(n == 1) {
		fp->_offset += 1;
		return (int) ch;
	}
	if(n == 0)
		fp->_flags |= __SEOF;
	else
		fp->_flags |= __SERR;
	return EOF;
}

#undef fgetc
int fgetc(FILE *fp)
{
	if(fp == NULL)
		return EOF;
	if(fp->_r > 0 && fp->_p != NULL) {
		fp->_r--;
		return (int) (*fp->_p++);
	}
	return __srget(fp);
}

#undef getc
int getc(FILE *fp)
{
	return fgetc(fp);
}

#undef getchar
int getchar(void)
{
	return fgetc(stdin);
}

int ungetc(int c, FILE *fp)
{
	if(c == EOF || fp == NULL)
		return EOF;
	fp->_flags &= ~__SEOF;
	if(fp->_r == 0) {
		fp->_ubuf[0] = (unsigned char) c;
		fp->_p = fp->_ubuf;
		fp->_r = 1;
		return (unsigned char) c;
	}
	if(fp->_p > fp->_ubuf && fp->_p <= fp->_ubuf + sizeof(fp->_ubuf)) {
		*--fp->_p = (unsigned char) c;
		fp->_r++;
		return (unsigned char) c;
	}
	return EOF;
}

char *fgets(char *s, int size, FILE *fp)
{
	int i = 0;

	if(s == NULL || size <= 0 || fp == NULL)
		return NULL;

	while(i < size - 1) {
		int c = fgetc(fp);
		if(c == EOF) {
			if(i == 0)
				return NULL;
			break;
		}
		s[i++] = (char) c;
		if(c == '\n')
			break;
	}
	s[i] = '\0';
	return s;
}

int puts(const char *s)
{
	if(s == NULL)
		return EOF;
	if(fputs(s, stdout) == EOF)
		return EOF;
	if(putchar('\n') == EOF)
		return EOF;
	return 0;
}

size_t fread(void *ptr, size_t size, size_t nmemb, FILE *fp)
{
	size_t total, done = 0;
	unsigned char *dst = (unsigned char *) ptr;

	if(ptr == NULL || fp == NULL || size == 0 || nmemb == 0)
		return 0;
	if(nmemb > (size_t) -1 / size)
		return 0;

	total = size * nmemb;
	while(done < total) {
		int c = fgetc(fp);
		if(c == EOF)
			break;
		dst[done++] = (unsigned char) c;
	}
	return done / size;
}

size_t fwrite(const void *ptr, size_t size, size_t nmemb, FILE *fp)
{
	size_t total, done = 0;
	const unsigned char *src = (const unsigned char *) ptr;

	if(ptr == NULL || fp == NULL || size == 0 || nmemb == 0)
		return 0;
	if(nmemb > (size_t) -1 / size)
		return 0;

	total = size * nmemb;
	if(fp->_file < 0 && fp->_write != NULL) {
		int w =
		    fp->_write(fp->_cookie, (const char *) src, (int) total);
		return (w > 0) ? ((size_t) w / size) : 0;
	}

	while(done < total) {
		if(fputc(src[done], fp) == EOF)
			break;
		done++;
	}
	return done / size;
}

int fseek(FILE *fp, long offset, int whence)
{
	off_t pos;

	if(fp == NULL)
		return -1;
	fp->_r = 0;
	fp->_w = 0;
	fp->_flags &= ~__SEOF;

	if(fp->_file < 0) {
		if(fp->_seek == NULL)
			return -1;
		pos = fp->_seek(fp->_cookie, (off_t) offset, whence);
		if(pos < 0)
			return -1;
		fp->_offset = pos;
		return 0;
	}

	pos = lseek(file_to_fd(fp), (off_t) offset, whence);
	if(pos < 0)
		return -1;
	fp->_offset = pos;
	return 0;
}

long ftell(FILE *fp)
{
	if(fp == NULL)
		return -1L;
	if(fp->_file >= 0) {
		off_t pos = lseek(file_to_fd(fp), 0, SEEK_CUR);
		if(pos >= 0)
			fp->_offset = pos;
	}
	return (long) fp->_offset;
}

void rewind(FILE *fp)
{
	if(fp == NULL)
		return;
	(void) fseek(fp, 0L, SEEK_SET);
	fp->_flags &= ~__SERR;
}

int sprintf(char *str, const char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsnprintf(str, (size_t) -1, fmt, ap);
	va_end(ap);
	return n;
}

int vsscanf(const char *str, const char *fmt, va_list ap)
{
	const char *s = str;
	const char *f = fmt;
	int matched = 0;

	if(s == NULL || f == NULL)
		return EOF;

	while(*f != '\0') {
		if(isspace((unsigned char) *f)) {
			while(isspace((unsigned char) *f))
				f++;
			while(isspace((unsigned char) *s))
				s++;
			continue;
		}
		if(*f != '%') {
			if(*s != *f)
				break;
			s++;
			f++;
			continue;
		}
		f++;
		if(*f == '%') {
			if(*s != '%')
				break;
			s++;
			f++;
			continue;
		}
		if(*f == 's') {
			char *out = va_arg(ap, char *);
			while(isspace((unsigned char) *s))
				s++;
			if(*s == '\0')
				break;
			while(*s != '\0' && !isspace((unsigned char) *s))
				*out++ = *s++;
			*out = '\0';
			matched++;
			f++;
		} else if(*f == 'c') {
			char *out = va_arg(ap, char *);
			if(*s == '\0')
				break;
			*out = *s++;
			matched++;
			f++;
		} else if(*f == 'd' || *f == 'i') {
			int *out = va_arg(ap, int *);
			long val;
			char *endp;
			while(isspace((unsigned char) *s))
				s++;
			val = strtol(s, &endp, (*f == 'i') ? 0 : 10);
			if(endp == s)
				break;
			*out = (int) val;
			s = endp;
			matched++;
			f++;
		} else if(*f == 'u') {
			unsigned int *out = va_arg(ap, unsigned int *);
			unsigned long val;
			char *endp;
			while(isspace((unsigned char) *s))
				s++;
			val = strtoul(s, &endp, 10);
			if(endp == s)
				break;
			*out = (unsigned int) val;
			s = endp;
			matched++;
			f++;
		} else if(*f == 'x' || *f == 'X') {
			unsigned int *out = va_arg(ap, unsigned int *);
			unsigned long val;
			char *endp;
			while(isspace((unsigned char) *s))
				s++;
			val = strtoul(s, &endp, 16);
			if(endp == s)
				break;
			*out = (unsigned int) val;
			s = endp;
			matched++;
			f++;
		} else {
			break;
		}
	}
	return (matched == 0 && *s == '\0') ? EOF : matched;
}

int sscanf(const char *str, const char *fmt, ...)
{
	va_list ap;
	int n;

	va_start(ap, fmt);
	n = vsscanf(str, fmt, ap);
	va_end(ap);
	return n;
}

void setbuf(FILE *fp, char *buf)
{
	setvbuf(fp, buf, (buf != NULL) ? _IOFBF : _IONBF, BUFSIZ);
}

void setbuffer(FILE *fp, char *buf, int size)
{
	setvbuf(fp, buf, (buf != NULL) ? _IOFBF : _IONBF,
		(size > 0) ? (size_t) size : 0u);
}

int setlinebuf(FILE *fp)
{
	return setvbuf(fp, NULL, _IOLBF, 0u);
}

int remove(const char *path)
{
	if(path == NULL)
		return -1;
	if(unlink(path) == 0)
		return 0;
	return rmdir(path);
}

int rename(const char *oldpath, const char *newpath)
{
	if(oldpath == NULL || newpath == NULL)
		return -1;
	if(link(oldpath, newpath) < 0)
		return -1;
	if(unlink(oldpath) < 0) {
		unlink(newpath);
		return -1;
	}
	return 0;
}
