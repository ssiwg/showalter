#include <sys/types.h>
#include <sys/stat.h>
#include <sys/fcntl.h>
#include <sys/machdep.h>
#include <sys/vm.h>
#include <unistd.h>
#include <stdarg.h>

extern uint64 sys_sbrk(int, int);
extern void exit(int) __attribute__((noreturn));
extern int exec(const char *, char **);

//
// wrapper so that it's meh if main() does not call exit().
//
void start(int argc, char **argv)
{
        int r;
        extern int main(int argc, char **argv);
        r = main(argc, argv);
        exit(r);
}

char *strcpy(char *s, const char *t)
{
        char *os;

        os = s;
        while((*s++ = *t++) != 0);
        return os;
}

int strcmp(const char *p, const char *q)
{
        while(*p && *p == *q)
                p++, q++;
        return (uchar) * p - (uchar) * q;
}

uint strlen(const char *s)
{
        int n;

        for(n = 0; s[n]; n++);
        return n;
}

void *memset(void *dst, int c, uint n)
{
        char *cdst = (char *) dst;
        uint i;
        for(i = 0; i < n; i++) {
                cdst[i] = c;
        }
        return dst;
}

char *gets(char *buf, int max)
{
        int i, cc;
        char c;

        for(i = 0; i + 1 < max;) {
                cc = read(0, &c, 1);
                if(cc < 1)
                        break;
                buf[i++] = c;
                if(c == '\n' || c == '\r')
                        break;
        }
        buf[i] = '\0';
        return buf;
}

int stat(const char *n, struct stat *st)
{
        int fd;
        int r;

        fd = open(n, O_RDONLY);
        if(fd < 0)
                return -1;
        r = fstat(fd, st);
        close(fd);
        return r;
}

int atoi(const char *s)
{
        int n;

        n = 0;
        while('0' <= *s && *s <= '9')
                n = n * 10 + *s++ - '0';
        return n;
}

void *memmove(void *vdst, const void *vsrc, int n)
{
        char *dst;
        const char *src;

        dst = vdst;
        src = vsrc;
        if(src > dst) {
                while(n-- > 0)
                        *dst++ = *src++;
        } else {
                dst += n;
                src += n;
                while(n-- > 0)
                        *--dst = *--src;
        }
        return vdst;
}

int memcmp(const void *s1, const void *s2, uint n)
{
        const char *p1 = s1, *p2 = s2;
        while(n-- > 0) {
                if(*p1 != *p2) {
                        return *p1 - *p2;
                }
                p1++;
                p2++;
        }
        return 0;
}

void *memcpy(void *dst, const void *src, uint n)
{
        return memmove(dst, src, n);
}

void *sbrk(int n)
{
        return (void *) (uint64) sys_sbrk(n, SBRK_EAGER);
}

void *sbrklazy(int n)
{
        return (void *) (uint64) sys_sbrk(n, SBRK_LAZY);
}

void _exit(int status)
{
        exit(status);
        for(;;);
}

pid_t vfork(void)
{
        return fork();
}

int creat(const char *path, mode_t mode)
{
        return open(path, O_WRONLY | O_CREAT | O_TRUNC, mode);
}

int execv(const char *path, char *const argv[])
{
        return exec(path, (char **) argv);
}

int execl(const char *path, const char *arg0, ...)
{
        const char *argv[64];
        va_list ap;
        int i = 0;

        argv[i++] = arg0;
        va_start(ap, arg0);
        while(i < 63) {
                char *arg = va_arg(ap, char *);
                argv[i++] = arg;
                if(!arg)
                        break;
        }
        va_end(ap);
        argv[63] = 0;
        return execv(path, (char *const *) argv);
}

unsigned int sleep(unsigned int seconds)
{
        for(unsigned int i = 0; i < seconds; i++) {
                pause();
        }
        return 0;
}
