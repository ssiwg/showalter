#ifndef _WCHAR_H_
#define _WCHAR_H_

#include <stddef.h>
#include <stdio.h>
#include <sys/types.h>

#ifndef _WINT_T_DECLARED
#define _WINT_T_DECLARED
#ifdef __WINT_TYPE__
typedef __WINT_TYPE__ wint_t;
#else
typedef unsigned int wint_t;
#endif
#endif

typedef int wchar_t;

typedef struct {
	int state;
} mbstate_t;

#ifndef WEOF
#define WEOF ((wint_t)-1)
#endif

#ifndef WCHAR_MIN
#define WCHAR_MIN (-2147483647 - 1)
#endif

#ifndef WCHAR_MAX
#define WCHAR_MAX 2147483647
#endif

size_t mbrtowc(wchar_t *restrict, const char *restrict, size_t,
	       mbstate_t * restrict);
size_t wcrtomb(char *restrict, wchar_t, mbstate_t * restrict);
int mbsinit(const mbstate_t *);
size_t mbsrtowcs(wchar_t *restrict, const char **restrict, size_t,
		 mbstate_t * restrict);
size_t wcsrtombs(char *restrict, const wchar_t **restrict, size_t,
		 mbstate_t * restrict);

int wcwidth(wchar_t);
int wcswidth(const wchar_t *, size_t);

size_t wcslen(const wchar_t *);
wchar_t *wcscpy(wchar_t *restrict, const wchar_t *restrict);
wchar_t *wcsncpy(wchar_t *restrict, const wchar_t *restrict, size_t);
int wcscmp(const wchar_t *, const wchar_t *);
int wcsncmp(const wchar_t *, const wchar_t *, size_t);
wchar_t *wcschr(const wchar_t *, wchar_t);
wchar_t *wcsrchr(const wchar_t *, wchar_t);
wchar_t *wmemset(wchar_t *, wchar_t, size_t);
wchar_t *wmemcpy(wchar_t *restrict, const wchar_t *restrict, size_t);
wchar_t *wmemmove(wchar_t *, const wchar_t *, size_t);
int wmemcmp(const wchar_t *, const wchar_t *, size_t);

#endif				/* !_WCHAR_H_ */
