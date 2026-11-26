#ifndef _STRING_H_
#define _STRING_H_

#include <sys/types.h>

#ifndef NULL
#define NULL ((void *)0)
#endif

#ifndef _SIZE_T_DECLARED
typedef unsigned long size_t;
#define _SIZE_T_DECLARED
#endif

void *memchr(const void *, int, size_t);
int memcmp(const void *, const void *, uint);
void *memcpy(void *, const void *, uint);
void *memmove(void *, const void *, int);
void *memset(void *, int, uint);
char *strcat(char *, const char *);
char *strchr(const char *, int);
int strcmp(const char *, const char *);
char *strcpy(char *, const char *);
size_t strcspn(const char *, const char *);
char *strdup(const char *);
char *strsignal(int);
size_t strlcat(char *, const char *, size_t);
size_t strlcpy(char *, const char *, size_t);
uint strlen(const char *);
char *strncat(char *, const char *, uint);
int strncmp(const char *, const char *, uint);
char *strncpy(char *, const char *, uint);
char *strpbrk(const char *, const char *);
char *strrchr(const char *, int);
char *strsep(char **, const char *);
size_t strspn(const char *, const char *);
char *strstr(const char *, const char *);
char *strtok(char *, const char *);
char *strtok_r(char *, const char *, char **);
char *strerror(int);

#endif				/* _STRING_H_ */
