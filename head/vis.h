#ifndef _VIS_H_
#define _VIS_H_

#include <sys/types.h>

#define VIS_OCTAL   0x01
#define VIS_CSTYLE  0x02
#define VIS_SP      0x04
#define VIS_TAB     0x08
#define VIS_NL      0x10
#define VIS_WHITE   (VIS_SP | VIS_TAB | VIS_NL)
#define VIS_SAFE    0x20
#define VIS_NOSLASH 0x40
#define VIS_HTTP1808 0x80
#define VIS_GLOB    0x1000
#define VIS_MIMESTYLE 0x2000
#define VIS_HTTPSTYLE 0x4000
#define VIS_NOESCAPE 0x8000

#define UNVIS_VALID     1
#define UNVIS_VALIDPUSH 2
#define UNVIS_NOCHAR    3
#define UNVIS_SYNBAD    (-1)
#define UNVIS_ERROR     (-2)

char *vis(char *, int, int, int);
char *nvis(char *, size_t, int, int, int);
int strvis(char *, const char *, int);
int strnvis(char *, size_t, const char *, int);
int stravis(char **, const char *, int);
int unvis(char *, int, int *, int);
int strunvis(char *, const char *);
int strnunvis(char *, size_t, const char *);

#endif				/* _VIS_H_ */
