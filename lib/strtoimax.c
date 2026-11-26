#include <stddef.h>
#include <stdint.h>

intmax_t strtoimax(const char *nptr, char **endptr, int base)
{
	const char *s = nptr;
	int neg = 0;
	uintmax_t acc = 0;
	int any = 0;

	if(nptr == NULL) {
		if(endptr)
			*endptr = NULL;
		return 0;
	}
	while(*s == ' ' || *s == '\t' || *s == '\n' ||
	      *s == '\r' || *s == '\f' || *s == '\v')
		s++;
	if(*s == '-') {
		neg = 1;
		s++;
	} else if(*s == '+') {
		s++;
	}
	if((base == 0 || base == 16) &&
	   s[0] == '0' && (s[1] == 'x' || s[1] == 'X')) {
		base = 16;
		s += 2;
	} else if(base == 0 && s[0] == '0') {
		base = 8;
		s++;
	} else if(base == 0) {
		base = 10;
	}
	if(base < 2 || base > 36) {
		if(endptr)
			*endptr = (char *) nptr;
		return 0;
	}
	while(*s != '\0') {
		int d;

		if(*s >= '0' && *s <= '9')
			d = *s - '0';
		else if(*s >= 'a' && *s <= 'z')
			d = *s - 'a' + 10;
		else if(*s >= 'A' && *s <= 'Z')
			d = *s - 'A' + 10;
		else
			break;
		if(d >= base)
			break;
		any = 1;
		acc = acc * (uintmax_t) base + (uintmax_t) d;
		s++;
	}
	if(endptr)
		*endptr = (char *) (any ? s : nptr);
	if(!any)
		return 0;
	return neg ? -(intmax_t) acc : (intmax_t) acc;
}
