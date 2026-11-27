#ifndef _STDIO_H_
#define _STDIO_H_

#ifndef __NP_NOHOST
#include_next <stdio.h>
#else

#include <sys/types.h>
#include <stdarg.h>

#ifndef NULL
#define NULL ((void *)0)
#endif

#define EOF     (-1)
#define BUFSIZ  1024

#ifndef SEEK_SET
#define SEEK_SET 0
#define SEEK_CUR 1
#define SEEK_END 2
#endif

/* 4.4BSD stdio buffer flags */
#define __SLBF  0x0001		/* line buffered */
#define __SNBF  0x0002		/* unbuffered */
#define __SRD   0x0004		/* OK to read */
#define __SWR   0x0008		/* OK to write */
#define __SRW   0x0010		/* open for reading & writing */
#define __SEOF  0x0020		/* found EOF */
#define __SERR  0x0040		/* found error */
#define __SMBF  0x0080		/* buf is malloc'd */
#define __SOPT  0x0400		/* do fseek() optimisation */
#define __SNPT  0x0800		/* do not do fseek() optimisation */
#define __SOFF  0x1000		/* set iff _offset is in fact correct */
#define __SSTR  0x2000		/* this is an sprintf/snprintf string */
#define __SMSTR 0x4000		/* this is an asnprintf/vasnprintf string */

#define _IOFBF  0		/* setvbuf should set fully buffered */
#define _IOLBF  1		/* setvbuf should set line buffered */
#define _IONBF  2		/* setvbuf should set unbuffered */

#define FOPEN_MAX   20
#define FILENAME_MAX 1024
#define TMP_MAX     32767

#ifndef _SIZE_T_DECLARED
typedef unsigned long size_t;
#define _SIZE_T_DECLARED
#endif

#ifndef _SSIZE_T_DECLARED
typedef long ssize_t;
#define _SSIZE_T_DECLARED
#endif

#ifndef _OFF_T_DECLARED
typedef long off_t;
#define _OFF_T_DECLARED
#endif

typedef off_t fpos_t;

struct __sbuf {
	unsigned char *_base;
	int _size;
};

typedef struct __sFILE {
	unsigned char *_p;	/* current position in (some) buffer */
	int _r;			/* read space left for getc() */
	int _w;			/* write space left for putc() */
	short _flags;		/* flags, below; this FILE is free if 0 */
	short _file;		/* fileno, if Unix descriptor, else -1 */
	struct __sbuf _bf;	/* the buffer (at least 1 byte, if !NULL) */
	int _lbfsize;		/* 0 or -_bf._size, for inline putc */

	void *_cookie;		/* cookie passed to io functions */
	int (*_close)(void *);
	int (*_read)(void *, char *, int);
	 fpos_t(*_seek) (void *, fpos_t, int);
	int (*_write)(void *, const char *, int);

	struct __sbuf _up;	/* saved ungetc() buffer if any */
	unsigned char _ubuf[3];	/* guarantee an ungetc() character */
	unsigned char _nbuf[1];	/* guarantee a getc() character */

	struct __sbuf _lb;	/* buffer for fgetline() */
	int _blksize;		/* stat.st_blksize (may be != _bf._size) */
	fpos_t _offset;		/* current lseek offset */
} FILE;

extern FILE __sF[];

#define stdin   (&__sF[0])
#define stdout  (&__sF[1])
#define stderr  (&__sF[2])

void clearerr(FILE *);
int fclose(FILE *);
int feof(FILE *);
FILE *fdopen(int, const char *);
int fpurge(FILE *);
int ferror(FILE *);
int fflush(FILE *);
int fgetc(FILE *);
int fgetpos(FILE *, fpos_t *);
char *fgets(char *, int, FILE *);
int fileno(FILE *);
FILE *fopen(const char *, const char *);
FILE *funopen(const void *, int (*)(void *, char *, int),
	      int (*)(void *, const char *, int), off_t(*)(void *, off_t, int),
	      int (*)(void *));
int fprintf(FILE *, const char *, ...);
int fputc(int, FILE *);
int fputs(const char *, FILE *);
size_t fread(void *, size_t, size_t, FILE *);
FILE *freopen(const char *, const char *, FILE *);
int fscanf(FILE *, const char *, ...);
int fseek(FILE *, long, int);
int fsetpos(FILE *, const fpos_t *);
long ftell(FILE *);
size_t fwrite(const void *, size_t, size_t, FILE *);
int getc(FILE *);
int getchar(void);
char *gets(char *);
void perror(const char *);
int printf(const char *, ...);
int putc(int, FILE *);
int putchar(int);
int puts(const char *);
int remove(const char *);
int rename(const char *, const char *);
void rewind(FILE *);
int scanf(const char *, ...);
void setbuf(FILE *, char *);
void setbuffer(FILE *, char *, int);
int setlinebuf(FILE *);
int setvbuf(FILE *, char *, int, size_t);
int snprintf(char *, size_t, const char *, ...);
int sprintf(char *, const char *, ...);
int sscanf(const char *, const char *, ...);
FILE *tmpfile(void);
char *tmpnam(char *);
int ungetc(int, FILE *);
int vfprintf(FILE *, const char *, va_list);
int vfscanf(FILE *, const char *, va_list);
int vprintf(const char *, va_list);
int vscanf(const char *, va_list);
int vsnprintf(char *, size_t, const char *, va_list);
int vsprintf(char *, const char *, va_list);
int vsscanf(const char *, const char *, va_list);

#define __sgetc(p) (--(p)->_r < 0 ? __srget(p) : (int)(*(p)->_p++))

static __inline int __sputc(int _c, FILE *_p)
{
	if(--_p->_w >= 0 || (_p->_w >= _p->_lbfsize && (char) _c != '\n'))
		return (*_p->_p++ = _c);
	else
		return (__swbuf(_c, _p));
}

int __srget(FILE *);
int __swbuf(int, FILE *);

#define getc(fp)        __sgetc(fp)
#define putc(x, fp)     __sputc(x, fp)
#define getchar()       getc(stdin)
#define putchar(x)      putc(x, stdout)
#define feof(p)         (((p)->_flags & __SEOF) != 0)
#define ferror(p)       (((p)->_flags & __SERR) != 0)
#define clearerr(p)     ((void)((p)->_flags &= ~(__SERR|__SEOF)))
#define fileno(p)       ((p)->_file)

#endif				/* __NP_NOHOST */

#endif				/* _STDIO_H_ */
