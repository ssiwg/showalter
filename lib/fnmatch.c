#include "sys/types.h"
#include <fnmatch.h>
#include <unistd.h>

static char fold_char(char c, int flags)
{
	if((flags & FNM_CASEFOLD) && c >= 'A' && c <= 'Z')
		return (char) (c + ('a' - 'A'));
	return c;
}

static int char_eq(char a, char b, int flags)
{
	return fold_char(a, flags) == fold_char(b, flags);
}

static int match_bracket(const char **pp, char ch, int flags)
{
	const char *p = *pp;
	int negate = 0;
	int matched = 0;

	if(*p == '!' || *p == '^') {
		negate = 1;
		p++;
	}

	if(*p == ']') {
		if(char_eq(ch, ']', flags))
			matched = 1;
		p++;
	}

	while(*p && *p != ']') {
		if(!(flags & FNM_NOESCAPE) && *p == '\\' && p[1])
			p++;

		if(p[1] == '-' && p[2] && p[2] != ']') {
			char lo = fold_char(p[0], flags);
			char hi = fold_char(p[2], flags);
			char fc = fold_char(ch, flags);
			if(lo > hi) {
				char tmp = lo;
				lo = hi;
				hi = tmp;
			}
			if(fc >= lo && fc <= hi)
				matched = 1;
			p += 3;
		} else {
			if(char_eq(ch, *p, flags))
				matched = 1;
			p++;
		}
	}

	if(*p != ']')
		return -1;

	*pp = p + 1;
	return negate ? !matched : matched;
}

static int
fnmatch_rec(const char *pat, const char *str, int flags, int at_start)
{
	while(*pat) {
		if(*pat == '*') {
			while(*pat == '*')
				pat++;
			if((flags & FNM_PERIOD) && at_start && *str == '.')
				return FNM_NOMATCH;
			if((flags & FNM_PATHNAME) && *str == '/')
				return FNM_NOMATCH;

			for(;;) {
				if(fnmatch_rec(pat, str, flags, 0) == 0)
					return 0;
				if(*str == '\0')
					break;
				if((flags & FNM_PATHNAME) && *str == '/')
					break;
				str++;
			}
			return FNM_NOMATCH;
		}

		if(*str == '\0')
			return FNM_NOMATCH;

		if((flags & FNM_PERIOD) && at_start && *str == '.') {
			if(!
			   (!(flags & FNM_NOESCAPE) && *pat == '\\'
			    && pat[1] == '.')) {
				if(*pat != '.')
					return FNM_NOMATCH;
			}
		}

		if(*pat == '?') {
			if((flags & FNM_PATHNAME) && *str == '/')
				return FNM_NOMATCH;
			pat++;
			str++;
			at_start = 0;
			continue;
		}

		if(*pat == '[') {
			const char *after = pat + 1;
			int br;
			if((flags & FNM_PATHNAME) && *str == '/')
				return FNM_NOMATCH;
			br = match_bracket(&after, *str, flags);
			if(br > 0) {
				pat = after;
				str++;
				at_start = 0;
				continue;
			} else if(br == 0) {
				return FNM_NOMATCH;
			}
		}

		if(!(flags & FNM_NOESCAPE) && *pat == '\\') {
			if(pat[1] == '\0')
				return FNM_NOMATCH;
			pat++;
		}

		if(!char_eq(*pat, *str, flags))
			return FNM_NOMATCH;

		at_start = (*str == '/');
		pat++;
		str++;
	}

	if(*str == '\0')
		return 0;

	if((flags & FNM_LEADING_DIR) && *str == '/')
		return 0;

	return FNM_NOMATCH;
}

int fnmatch(const char *pattern, const char *string, int flags)
{
	if(pattern == 0 || string == 0)
		return FNM_NOMATCH;
	return fnmatch_rec(pattern, string, flags, 1);
}
