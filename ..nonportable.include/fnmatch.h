#ifndef _FNMATCH_H_
#define _FNMATCH_H_

/* Return value when pattern does not match string */
#define FNM_NOMATCH     1

/* Flags for fnmatch() */
#define FNM_NOESCAPE    0x01	/* disable backslash escaping */
#define FNM_PATHNAME    0x02	/* slash must be matched by slash */
#define FNM_PERIOD      0x04	/* period must be matched by period */
#define FNM_LEADING_DIR 0x08	/* ignore /... after a match */
#define FNM_CASEFOLD    0x10	/* case-insensitive match */
#define FNM_IGNORECASE  FNM_CASEFOLD

int fnmatch(const char *, const char *, int);

#endif				/* _FNMATCH_H_ */
