/*
 * Userland stdlib routines for xv6 (qsort, bsearch, conversions, rng).
 */

#include <sys/signal.h>
#include <sys/types.h>
#include <errno.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>

static unsigned int rand_state = 1;

static void swap_bytes(uchar *a, uchar *b, size_t size)
{
	uchar tmp;

	while(size-- > 0) {
		tmp = *a;
		*a++ = *b;
		*b++ = tmp;
	}
}

/*
 * In-place quicksort with median-of-three pivot and insertion sort
 * fallback on small partitions to avoid deep recursion.
 */
static void
qsort_range(uchar *lo, uchar *hi, size_t size,
	    int (*compar)(const void *, const void *))
{
	uchar *i, *j, *piv;

	while(lo < hi) {
		if((size_t) (hi - lo) <= 8u * size) {
			for(i = lo + size; i <= hi; i += size) {
				for(j = i; j > lo &&
				    compar(j - size, j) > 0; j -= size)
					swap_bytes(j - size, j, size);
			}
			break;
		}

		piv = lo + (((size_t) ((hi - lo) / size)) / 2u) * size;
		if(compar(lo, piv) > 0)
			swap_bytes(lo, piv, size);
		if(compar(lo, hi) > 0)
			swap_bytes(lo, hi, size);
		if(compar(piv, hi) > 0)
			swap_bytes(piv, hi, size);

		i = lo;
		j = hi;
		for(;;) {
			while(compar(i, piv) < 0)
				i += size;
			while(compar(j, piv) > 0)
				j -= size;
			if(i >= j)
				break;
			swap_bytes(i, j, size);
			if(piv == i)
				piv = j;
			else if(piv == j)
				piv = i;
			i += size;
			j -= size;
		}

		if(j - lo < hi - i) {
			if(lo < j)
				qsort_range(lo, j, size, compar);
			lo = i;
		} else {
			if(i < hi)
				qsort_range(i, hi, size, compar);
			hi = j;
		}
	}
}

void
qsort(void *base, size_t nmemb, size_t size,
      int (*compar)(const void *, const void *))
{

	if(base == NULL || compar == NULL || nmemb < 2 || size == 0)
		return;
	qsort_range((uchar *) base, (uchar *) base + (nmemb - 1) * size,
		    size, compar);
}

void *bsearch(const void *key, const void *base, size_t nmemb, size_t size,
	      int (*compar)(const void *, const void *))
{
	size_t lo, hi, mid;
	const uchar *p;
	int cmp;

	if(key == NULL || base == NULL || compar == NULL ||
	   nmemb == 0 || size == 0)
		return (NULL);

	lo = 0;
	hi = nmemb;
	while(lo < hi) {
		mid = lo + (hi - lo) / 2;
		p = (const uchar *) base + mid * size;
		cmp = compar(key, p);
		if(cmp == 0)
			return ((void *) p);
		if(cmp < 0)
			hi = mid;
		else
			lo = mid + 1;
	}
	return (NULL);
}

int abs(int j)
{

	return ((j < 0) ? -j : j);
}

long labs(long j)
{

	return ((j < 0L) ? -j : j);
}

static int is_space(char c)
{

	return (c == ' ' || c == '\t' || c == '\n' ||
		c == '\r' || c == '\f' || c == '\v');
}

static int digit_val(char c, int base)
{
	int v;

	if(c >= '0' && c <= '9')
		v = c - '0';
	else if(c >= 'a' && c <= 'z')
		v = 10 + (c - 'a');
	else if(c >= 'A' && c <= 'Z')
		v = 10 + (c - 'A');
	else
		return (-1);

	return ((v < base) ? v : -1);
}

unsigned long strtoul(const char *nptr, char **endptr, int base)
{
	const char *s = nptr;
	unsigned long acc = 0;
	int neg = 0;
	int any = 0;
	int v;

	if(s == NULL) {
		if(endptr != NULL)
			*endptr = NULL;
		return (0UL);
	}

	while(is_space(*s))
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
		s += 1;
	} else if(base == 0) {
		base = 10;
	}

	if(base < 2 || base > 36) {
		if(endptr != NULL)
			*endptr = (char *) nptr;
		return (0UL);
	}

	while((v = digit_val(*s, base)) >= 0) {
		acc = acc * (unsigned long) base + (unsigned long) v;
		any = 1;
		s++;
	}

	if(endptr != NULL)
		*endptr = (char *) (any ? s : nptr);

	return (neg ? (unsigned long) (-(long) acc) : acc);
}

long strtol(const char *nptr, char **endptr, int base)
{
	const char *s = nptr;
	unsigned long acc = 0;
	int neg = 0;
	int any = 0;
	int v;

	if(s == NULL) {
		if(endptr != NULL)
			*endptr = NULL;
		return (0L);
	}

	while(is_space(*s))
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
		s += 1;
	} else if(base == 0) {
		base = 10;
	}

	if(base < 2 || base > 36) {
		if(endptr != NULL)
			*endptr = (char *) nptr;
		return (0L);
	}

	while((v = digit_val(*s, base)) >= 0) {
		acc = acc * (unsigned long) base + (unsigned long) v;
		any = 1;
		s++;
	}

	if(endptr != NULL)
		*endptr = (char *) (any ? s : nptr);

	return (neg ? -(long) acc : (long) acc);
}

void srand(unsigned int seed)
{

	rand_state = (seed != 0) ? seed : 1u;
}

int rand(void)
{

	rand_state = rand_state * 1103515245u + 12345u;
	return ((int) ((rand_state >> 1) & 0x7fffffffu));
}

void *calloc(size_t nmemb, size_t size)
{
	size_t total;
	void *p;

	if(nmemb == 0 || size == 0)
		return (NULL);
	total = nmemb * size;
	if(total / size != nmemb)
		return (NULL);
	p = malloc(total);
	if(p != NULL)
		memset(p, 0, total);
	return (p);
}

void *realloc(void *ptr, size_t size)
{
	void *nptr;

	if(ptr == NULL)
		return (malloc(size));
	if(size == 0) {
		free(ptr);
		return (NULL);
	}
	nptr = malloc(size);
	if(nptr == NULL)
		return (NULL);
	memmove(nptr, ptr, size);
	free(ptr);
	return (nptr);
}

void abort(void)
{
	kill(getpid(), SIGABRT);
	exit(128 + SIGABRT);
	for(;;);
}

long atol(const char *s)
{
	long n = 0;
	int neg = 0;

	if(s == 0)
		return 0;
	while(*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r')
		s++;
	if(*s == '-') {
		neg = 1;
		s++;
	} else if(*s == '+') {
		s++;
	}
	while('0' <= *s && *s <= '9') {
		n = n * 10 + (*s - '0');
		s++;
	}
	return neg ? -n : n;
}

double atof(const char *s)
{
	double int_part = 0.0;
	double frac_part = 0.0;
	double scale = 0.1;
	int sign = 1;

	if(!s)
		return 0.0;
	while(*s == ' ' || *s == '\t' || *s == '\n' || *s == '\r')
		s++;
	if(*s == '-') {
		sign = -1;
		s++;
	} else if(*s == '+') {
		s++;
	}
	while(*s >= '0' && *s <= '9') {
		int_part = int_part * 10.0 + (double) (*s - '0');
		s++;
	}
	if(*s == '.') {
		s++;
		while(*s >= '0' && *s <= '9') {
			frac_part += (double) (*s - '0') * scale;
			scale *= 0.1;
			s++;
		}
	}
	return (double) sign *(int_part + frac_part);
}

void *reallocarray(void *ptr, size_t nmemb, size_t size)
{
	if(nmemb != 0 && size > (size_t) -1 / nmemb) {
		errno = ENOMEM;
		return NULL;
	}
	return realloc(ptr, nmemb * size);
}
