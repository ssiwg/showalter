#ifndef _STDDEF_H_
#define _STDDEF_H_

#ifndef _PTRDIFF_T_DECLARED
#ifdef __PTRDIFF_TYPE__
typedef __PTRDIFF_TYPE__ ptrdiff_t;
#else
typedef long ptrdiff_t;
#endif
#define _PTRDIFF_T_DECLARED
#endif

#ifndef _SIZE_T_DECLARED
#ifdef __SIZE_TYPE__
typedef __SIZE_TYPE__ size_t;
#else
typedef unsigned long size_t;
#endif
#define _SIZE_T_DECLARED
#endif

#ifndef _WCHAR_T_DECLARED
#ifdef __WCHAR_TYPE__
typedef __WCHAR_TYPE__ wchar_t;
#else
typedef int wchar_t;
#endif
#define _WCHAR_T_DECLARED
#endif

#ifndef _WINT_T_DECLARED
#ifdef __WINT_TYPE__
typedef __WINT_TYPE__ wint_t;
#else
typedef unsigned int wint_t;
#endif
#define _WINT_T_DECLARED
#endif

#ifndef NULL
#ifdef __cplusplus
#define NULL 0
#else
#define NULL ((void *)0)
#endif
#endif

#ifndef offsetof
#ifdef __compiler_offsetof
#define offsetof(type, member) __compiler_offsetof(type, member)
#else
#define offsetof(type, member) ((size_t)(uintptr_t)&(((type *)0)->member))
#endif
#endif

#if defined(__STDC_VERSION__) && __STDC_VERSION__ >= 201112L
#ifndef __cplusplus
typedef struct {
	long long __max_align_ll
	    __attribute__((__aligned__(__alignof__(long long))));
	long double __max_align_ld
	    __attribute__((__aligned__(__alignof__(long double))));
} max_align_t;
#endif
#endif

#endif				/* !_STDDEF_H_ */
