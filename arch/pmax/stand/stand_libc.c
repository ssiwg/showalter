/*
- stand_libc.c - Minimal freestanding C library shims for arch/pmax/stand.
 */

#include <sys/types.h>
#include <stddef.h>
#include <stdarg.h>

extern void prom_putc(char c);
extern void prom_puts(const char *s);
extern void prom_puthex64(uint64 val);

#ifndef uint
typedef unsigned int uint;
#endif


typedef struct __sFILE {
        int _fd;
        int _flags;

} FILE;

FILE __sF[3] = {
        { 0, 0 },
        { 1, 0 },
        { 2, 0 }
};

int errno = 0;


static unsigned char stand_heap[65536];
static size_t stand_heap_off = 0;


void *
malloc(size_t sz)
{
        void *p;
        size_t aligned;


        if (sz == 0)
                sz = 1;
        aligned = (sz + 7U) & ~7U;
        if (stand_heap_off + aligned > sizeof(stand_heap))
                return NULL;

        p = &stand_heap[stand_heap_off];
        stand_heap_off += aligned;
        return p;
}


void *
realloc(void *ptr, size_t sz)
{
        void *n = malloc(sz);

        if (!n)
                return NULL;
        if (ptr && sz > 0) {
                const unsigned char *s = (const unsigned char *)ptr;
                unsigned char *d = (unsigned char *)n;
                size_t i;
                for (i = 0; i < sz; i++)
                        d[i] = s[i];
        }
        return n;
}

void
free(void *ptr)
{
        (void)ptr;
}

void *

memcpy(void *dst, const void *src, size_t n)
{
        unsigned char *d = (unsigned char *)dst;
        const unsigned char *s = (const unsigned char *)src;
        size_t i;


        for (i = 0; i < n; i++)
                d[i] = s[i];
        return dst;
}

void *
memset(void *dst, int c, uint n)
{
        unsigned char *d = (unsigned char *)dst;
        uint i;


        for (i = 0; i < n; i++)
                d[i] = (unsigned char)c;
        return dst;
}

uint
strlen(const char *s)
{
        uint n = 0;

        if (!s)
                return 0U;
        while (s[n] != '\0')
                n++;

        return n;
}

int
isatty(int fd)
{
        return (fd >= 0 && fd <= 2) ? 1 : 0;
}

int
__srget(FILE *fp)
{
        (void)fp;
        return -1;
}

size_t
fread(void *ptr, size_t size, size_t nmemb, FILE *fp)

{
        (void)ptr;
        (void)size;
        (void)nmemb;
        (void)fp;
        return 0;
}

size_t
fwrite(const void *ptr, size_t size, size_t nmemb, FILE *fp)
{
        const char *buf = (const char *)ptr;
        size_t total = size * nmemb;
        size_t i;


        (void)fp;
        if (!buf || total == 0)
                return 0;
        for (i = 0; i < total; i++)
                prom_putc(buf[i]);
        return nmemb;
}

int
fprintf(FILE *fp, const char *fmt, ...)
{
        va_list ap;
        int count = 0;

        (void)fp;
        if (!fmt)
                return 0;

        va_start(ap, fmt);

        while (*fmt) {
                if (*fmt == '%' && fmt[1] == 's') {
                        const char *s = va_arg(ap, const char *);
                        if (!s)

                                s = "(null)";
                        prom_puts(s);
                        fmt += 2;
                        count++;
                        continue;
                }
                prom_putc(*fmt++);
                count++;
        }
        va_end(ap);

        return count;

}


void
exit(int status)
{
        (void)status;
        prom_puts("\n[stand] exit\n");
        for (;;)
                ;
}
