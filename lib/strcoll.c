#include <string.h>

#ifndef _WCHAR_T_DECLARED
typedef __WCHAR_TYPE__ wchar_t;
#define _WCHAR_T_DECLARED
#endif

int strcoll(const char *s1, const char *s2)
{
	return strcmp(s1, s2);
}

int wcscoll(const wchar_t *s1, const wchar_t *s2)
{
	while(*s1 != 0 && *s1 == *s2) {
		s1++;
		s2++;
	}
	if(*s1 < *s2)
		return -1;
	if(*s1 > *s2)
		return 1;
	return 0;
}
