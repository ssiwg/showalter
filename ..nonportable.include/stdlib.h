#ifndef _STDLIB_H_
#define _STDLIB_H_

#ifndef __NP_NOHOST
#include_next <stdlib.h>
#else

#include <sys/types.h>

#ifndef NULL
#define NULL ((void *)0)
#endif

#define EXIT_FAILURE    1
#define EXIT_SUCCESS    0
#define RAND_MAX        0x7fffffff

#ifndef _SIZE_T_DECLARED
typedef unsigned long size_t;
#define _SIZE_T_DECLARED
#endif

#ifndef _WCHAR_T_DECLARED
typedef int wchar_t;
#define _WCHAR_T_DECLARED
#endif

typedef struct {
	int quot;
	int rem;
} div_t;

typedef struct {
	long quot;
	long rem;
} ldiv_t;

void abort(void) __attribute__((noreturn));
int abs(int);
int atexit(void (*)(void));
double atof(const char *);
int atoi(const char *);
long atol(const char *);
void *bsearch(const void *, const void *, size_t, size_t,
	      int (*)(const void *, const void *));
void *calloc(size_t, size_t);
div_t div(int, int);
void exit(int) __attribute__((noreturn));
void free(void *);
char *getenv(const char *);
void *reallocarray(void *ptr, size_t nmemb, size_t size);
long labs(long);
ldiv_t ldiv(long, long);
void *malloc(size_t);
int mblen(const char *, size_t);
size_t mbstowcs(wchar_t *, const char *, size_t);
int mbtowc(wchar_t *, const char *, size_t);
void qsort(void *, size_t, size_t, int (*)(const void *, const void *));
int rand(void);
void srand(unsigned int);
void *realloc(void *, size_t);
double strtod(const char *, char **);
long strtol(const char *, char **, int);
unsigned long strtoul(const char *, char **, int);
int system(const char *);
size_t wcstombs(char *, const wchar_t *, size_t);
int wctomb(char *, wchar_t);

/* 4.4BSD extensions */
char *mktemp(char *);
int mkstemp(char *);
int putenv(char *);
int setenv(const char *, const char *, int);
int unsetenv(const char *);
long random(void);
void srandom(unsigned int);

#endif				/* __NP_NOHOST */

#endif				/* _STDLIB_H_ */
