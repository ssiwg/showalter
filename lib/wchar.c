#include <errno.h>
#include <wchar.h>

int mbsinit(const mbstate_t *ps)
{
	return (ps == NULL || ps->state == 0);
}

size_t
mbrtowc(wchar_t *restrict pwc, const char *restrict s, size_t n,
	mbstate_t *restrict ps)
{
	unsigned char uc;

	if(ps != NULL)
		ps->state = 0;

	if(s == NULL)
		return (0);

	if(n == 0)
		return ((size_t) -2);

	uc = (unsigned char) *s;
	if(pwc != NULL)
		*pwc = (wchar_t) uc;

	return (uc == 0 ? 0 : 1);
}

size_t wcrtomb(char *restrict s, wchar_t wc, mbstate_t *restrict ps)
{
	if(ps != NULL)
		ps->state = 0;

	if(s == NULL)
		return (1);

	if((unsigned int) wc > 0377U) {
		errno = EILSEQ;
		return ((size_t) -1);
	}

	*s = (char) (unsigned char) wc;
	return (1);
}

size_t
mbsrtowcs(wchar_t *restrict dst, const char **restrict src, size_t len,
	  mbstate_t *restrict ps)
{
	size_t count = 0;
	const char *s = *src;

	if(ps != NULL)
		ps->state = 0;

	if(dst == NULL) {
		while(*s != '\0') {
			s++;
			count++;
		}
		return (count);
	}

	while(count < len) {
		unsigned char uc = (unsigned char) *s++;
		dst[count] = (wchar_t) uc;
		if(uc == 0) {
			*src = NULL;
			return (count);
		}
		count++;
	}

	*src = s;
	return (count);
}

size_t
wcsrtombs(char *restrict dst, const wchar_t **restrict src, size_t len,
	  mbstate_t *restrict ps)
{
	size_t count = 0;
	const wchar_t *ws = *src;

	if(ps != NULL)
		ps->state = 0;

	if(dst == NULL) {
		while(*ws != L'\0') {
			if((unsigned int) *ws > 0377U) {
				errno = EILSEQ;
				return ((size_t) -1);
			}
			ws++;
			count++;
		}
		return (count);
	}

	while(count < len) {
		wchar_t wc = *ws++;
		if((unsigned int) wc > 0377U) {
			errno = EILSEQ;
			return ((size_t) -1);
		}
		dst[count] = (char) (unsigned char) wc;
		if(wc == L'\0') {
			*src = NULL;
			return (count);
		}
		count++;
	}

	*src = ws;
	return (count);
}

int wcwidth(wchar_t wc)
{
	if(wc == L'\0')
		return (0);
	if((unsigned int) wc < 32 || (wc >= 0177 && wc < 0240))
		return (-1);
	return (1);
}

int wcswidth(const wchar_t *pwcs, size_t n)
{
	size_t i;
	int total = 0, w;

	if(pwcs == NULL)
		return (0);

	for(i = 0; i < n && pwcs[i] != L'\0'; i++) {
		w = wcwidth(pwcs[i]);
		if(w < 0)
			return (-1);
		total += w;
	}
	return (total);
}

size_t wcslen(const wchar_t *s)
{
	size_t len = 0;

	while(s[len] != L'\0')
		len++;
	return (len);
}

wchar_t *wcscpy(wchar_t *restrict dst, const wchar_t *restrict src)
{
	wchar_t *d = dst;

	while((*d++ = *src++) != L'\0');
	return (dst);
}

wchar_t *wcsncpy(wchar_t *restrict dst, const wchar_t *restrict src, size_t n)
{
	size_t i = 0;

	while(i < n && src[i] != L'\0') {
		dst[i] = src[i];
		i++;
	}
	while(i < n) {
		dst[i] = L'\0';
		i++;
	}
	return (dst);
}

int wcscmp(const wchar_t *s1, const wchar_t *s2)
{
	while(*s1 != L'\0' && *s1 == *s2) {
		s1++;
		s2++;
	}
	if(*s1 == *s2)
		return (0);
	return (*s1 < *s2 ? -1 : 1);
}

int wcsncmp(const wchar_t *s1, const wchar_t *s2, size_t n)
{
	size_t i = 0;

	while(i < n && s1[i] != L'\0' && s1[i] == s2[i])
		i++;
	if(i == n)
		return (0);
	if(s1[i] == s2[i])
		return (0);
	return (s1[i] < s2[i] ? -1 : 1);
}

wchar_t *wcschr(const wchar_t *s, wchar_t c)
{
	for(;; s++) {
		if(*s == c)
			return ((wchar_t *) s);
		if(*s == L'\0')
			return (NULL);
	}
}

wchar_t *wcsrchr(const wchar_t *s, wchar_t c)
{
	const wchar_t *last = NULL;

	for(;; s++) {
		if(*s == c)
			last = s;
		if(*s == L'\0')
			return ((wchar_t *) last);
	}
}

wchar_t *wmemset(wchar_t *s, wchar_t c, size_t n)
{
	size_t i;

	for(i = 0; i < n; i++)
		s[i] = c;
	return (s);
}

wchar_t *wmemcpy(wchar_t *restrict dst, const wchar_t *restrict src, size_t n)
{
	size_t i;

	for(i = 0; i < n; i++)
		dst[i] = src[i];
	return (dst);
}

wchar_t *wmemmove(wchar_t *dst, const wchar_t *src, size_t n)
{
	size_t i;

	if(dst < src) {
		for(i = 0; i < n; i++)
			dst[i] = src[i];
	} else if(dst > src) {
		for(i = n; i > 0; i--)
			dst[i - 1] = src[i - 1];
	}
	return (dst);
}

int wmemcmp(const wchar_t *s1, const wchar_t *s2, size_t n)
{
	size_t i;

	for(i = 0; i < n; i++) {
		if(s1[i] != s2[i])
			return (s1[i] < s2[i] ? -1 : 1);
	}
	return (0);
}
