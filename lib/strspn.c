#include <stddef.h>

size_t strspn(const char *s, const char *accept)
{
	const char *p, *a;

	for(p = s; *p != '\0'; p++) {
		for(a = accept; *a != '\0'; a++) {
			if(*p == *a)
				break;
		}
		if(*a == '\0')
			break;
	}
	return (size_t) (p - s);
}

size_t strcspn(const char *s, const char *reject)
{
	const char *p, *r;

	for(p = s; *p != '\0'; p++) {
		for(r = reject; *r != '\0'; r++) {
			if(*p == *r)
				return (size_t) (p - s);
		}
	}
	return (size_t) (p - s);
}

char *strtok(char *str, const char *delim)
{
	static char *save = NULL;
	char *start;

	if(str != NULL)
		save = str;
	if(save == NULL || *save == '\0')
		return NULL;

	save += strspn(save, delim);
	if(*save == '\0') {
		save = NULL;
		return NULL;
	}
	start = save;
	save += strcspn(save, delim);
	if(*save != '\0') {
		*save = '\0';
		save++;
	} else {
		save = NULL;
	}
	return start;
}
