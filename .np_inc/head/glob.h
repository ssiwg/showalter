#ifndef _GLOB_H_
#define _GLOB_H_

#include <sys/types.h>

#ifndef _SIZE_T_DECLARED
typedef unsigned long size_t;
#define _SIZE_T_DECLARED
#endif

typedef struct {
	size_t gl_pathc;	/* count of total paths so far */
	size_t gl_matchc;	/* count of paths matching pattern */
	size_t gl_offs;		/* reserved at beginning of gl_pathv */
	int gl_flags;		/* copy of flags parameter */
	char **gl_pathv;	/* list of paths matching pattern */
	int (*gl_errfunc)(const char *, int);
} glob_t;

/* Flags */
#define GLOB_APPEND    0x0001	/* append to output from previous call */
#define GLOB_DOOFFS    0x0002	/* use gl_offs */
#define GLOB_ERR       0x0004	/* return on error */
#define GLOB_MARK      0x0008	/* append '/' to matching directories */
#define GLOB_NOCHECK   0x0010	/* return pattern itself if nothing matches */
#define GLOB_NOSORT    0x0020	/* do not sort returned paths */
#define GLOB_NOESCAPE  0x0040	/* backslash does not quote metacharacters */
#define GLOB_TILDE     0x0080	/* expand leading '~' using HOME */
#define GLOB_BRACE     0x0100	/* expand {a,b} alternatives */
#define GLOB_NOMAGIC   0x0200	/* return pattern if no magic chars */
#define GLOB_QUOTE     0x0400	/* backslash quotes metacharacters */
#define GLOB_MAGCHAR   0x0800	/* pattern had metacharacters (output in gl_flags) */

/* Error return values */
#define GLOB_NOSPACE   (-1)	/* memory allocation failed */
#define GLOB_ABORTED   (-2)	/* read error / gl_errfunc returned non-zero */
#define GLOB_NOMATCH   (-3)	/* pattern does not match any pathname */
#define GLOB_ABEND     GLOB_ABORTED

int glob(const char *__restrict, int,
	 int (*)(const char *, int), glob_t * __restrict);
void globfree(glob_t *);

#endif				/* _GLOB_H_ */
