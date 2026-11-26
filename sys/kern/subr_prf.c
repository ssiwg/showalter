/*-
 * Formatted console output and kernel message buffer --
 * printf, vprintf, log, panic, prfinit.
 */

#include <stdarg.h>

#include <sys/types.h>
#include <sys/param.h>
#include <sys/spinlock.h>
#include <sys/sleeplock.h>
#include <sys/fs.h>
#include <sys/file.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/systm.h>
#include <sys/defs.h>
#include <sys/proc.h>

#ifndef MSGBUFSIZE
#define	MSGBUFSIZE	4096
#endif

#ifndef MSG_MAGIC
#define	MSG_MAGIC	0x063062
#endif

/*
 * Circular kernel message buffer modeled after 4.4BSD <sys/msgbuf.h>.
 */
struct msgbuf {
	volatile uint32	msg_magic;
	volatile int32	msg_bufx;	/* write index */
	volatile int32	msg_bufr;	/* read index */
	volatile int32	msg_size;
	char		msg_bufc[MSGBUFSIZE];
};

volatile int panicking = 0;		/* non-zero while formatting panic */
volatile int panicked = 0;		/* non-zero once halt/spin begins */

static struct msgbuf kmsgbuf = {
	.msg_magic = MSG_MAGIC,
	.msg_bufx = 0,
	.msg_bufr = 0,
	.msg_size = MSGBUFSIZE,
};

/*
 * Lock to serialize console and message buffer output.
 */
static struct {
	struct spinlock lock;
	int initialized;
} pr;

static const char digits[] = "0123456789abcdef";

static void msgbuf_putc(int);
static void prf_putc(int);
static void prf_puts(const char *);
static void prf_putint(long long, int, int);
static void prf_putptr(uint64);
static void prf_putbits(uint32, const char *);
static void vprf_unlocked(const char *, va_list);
static int prf_emit(const char *, const char *, const char *, va_list);

static void
msgbuf_putc(int c)
{
	int next;

	if (kmsgbuf.msg_magic != MSG_MAGIC) {
		kmsgbuf.msg_magic = MSG_MAGIC;
		kmsgbuf.msg_size = MSGBUFSIZE;
		kmsgbuf.msg_bufx = 0;
		kmsgbuf.msg_bufr = 0;
	}

	kmsgbuf.msg_bufc[kmsgbuf.msg_bufx] = (char)c;
	next = (kmsgbuf.msg_bufx + 1) % kmsgbuf.msg_size;
	if (next == kmsgbuf.msg_bufr)
		kmsgbuf.msg_bufr = (kmsgbuf.msg_bufr + 1) % kmsgbuf.msg_size;
	kmsgbuf.msg_bufx = next;
}

static void
prf_putc(int c)
{

	msgbuf_putc(c);
	if (panicked == 0)
		consputc(c);
}

static void
prf_puts(const char *s)
{

	if (s == NULL)
		s = "(null)";
	for (; *s != '\0'; s++)
		prf_putc((uchar)*s);
}

static void
prf_putint(long long xx, int base, int sign)
{
	char buf[65];
	unsigned long long x;
	int i;

	if (base < 2 || base > 16)
		base = 10;

	if (sign != 0 && xx < 0) {
		sign = 1;
		x = (unsigned long long)(-(xx + 1)) + 1ULL;
	} else {
		sign = 0;
		x = (unsigned long long)xx;
	}

	i = 0;
	do {
		buf[i++] = digits[x % (unsigned long long)base];
	} while ((x /= (unsigned long long)base) != 0);

	if (sign != 0)
		buf[i++] = '-';

	while (--i >= 0)
		prf_putc(buf[i]);
}

static void
prf_putptr(uint64 x)
{
	uint i;

	prf_putc('0');
	prf_putc('x');
	for (i = 0; i < (sizeof(uint64) * 2); i++, x <<= 4)
		prf_putc(digits[x >> (sizeof(uint64) * 8 - 4)]);
}

/*
 * 4.4BSD-style bitmask formatter (%b):
 * bitfmt starts with a single byte giving the numeric base (e.g. "\020"
 * for base 16 / octal 020, "\010" for base 8), followed by pairs of:
 *   <1-based bit index> <NUL-terminated flag name>
 * terminated by a NUL bit index.
 */
static void
prf_putbits(uint32 val, const char *bitfmt)
{
	int base, bit, any;
	const char *p;

	if (bitfmt == NULL || *bitfmt == '\0') {
		prf_putint((long long)val, 16, 0);
		return;
	}

	base = (uchar)*bitfmt++;
	if (base != 8 && base != 10 && base != 16)
		base = 16;

	prf_putint((long long)val, base, 0);

	any = 0;
	p = bitfmt;
	while (*p != '\0') {
		bit = (uchar)*p++;
		if (bit >= 1 && bit <= 32 && (val & (1U << (bit - 1))) != 0) {
			prf_putc(any == 0 ? '<' : ',');
			any = 1;
			while (*p != '\0') {
				prf_putc((uchar)*p);
				p++;
			}
		} else {
			while (*p != '\0')
				p++;
		}
		if (*p == '\0')
			p++;
	}

	if (any != 0)
		prf_putc('>');
}

static void
vprf_unlocked(const char *fmt, va_list ap)
{
	int i, cx, c0, c1, c2;

	for (i = 0; (cx = (uchar)fmt[i]) != 0; i++) {
		if (cx != '%') {
			prf_putc(cx);
			continue;
		}
		i++;
		c0 = (uchar)fmt[i + 0];
		c1 = (c0 != 0) ? (uchar)fmt[i + 1] : 0;
		c2 = (c1 != 0) ? (uchar)fmt[i + 2] : 0;

		if (c0 == 'd') {
			prf_putint(va_arg(ap, int), 10, 1);
		} else if (c0 == 'l' && c1 == 'd') {
			prf_putint((long long)va_arg(ap, int64), 10, 1);
			i += 1;
		} else if (c0 == 'l' && c1 == 'l' && c2 == 'd') {
			prf_putint(va_arg(ap, long long), 10, 1);
			i += 2;
		} else if (c0 == 'u') {
			prf_putint(va_arg(ap, uint32), 10, 0);
		} else if (c0 == 'l' && c1 == 'u') {
			prf_putint(va_arg(ap, uint64), 10, 0);
			i += 1;
		} else if (c0 == 'l' && c1 == 'l' && c2 == 'u') {
			prf_putint(va_arg(ap, unsigned long long), 10, 0);
			i += 2;
		} else if (c0 == 'o') {
			prf_putint(va_arg(ap, uint32), 8, 0);
		} else if (c0 == 'x') {
			prf_putint(va_arg(ap, uint32), 16, 0);
		} else if (c0 == 'l' && c1 == 'x') {
			prf_putint(va_arg(ap, uint64), 16, 0);
			i += 1;
		} else if (c0 == 'l' && c1 == 'l' && c2 == 'x') {
			prf_putint(va_arg(ap, unsigned long long), 16, 0);
			i += 2;
		} else if (c0 == 'b') {
			uint32 bval = va_arg(ap, uint32);
			const char *bfmt = va_arg(ap, const char *);
			prf_putbits(bval, bfmt);
		} else if (c0 == 'p') {
			prf_putptr(va_arg(ap, uint64));
		} else if (c0 == 'c') {
			prf_putc((uint)va_arg(ap, int));
		} else if (c0 == 's') {
			prf_puts(va_arg(ap, const char *));
		} else if (c0 == '%') {
			prf_putc('%');
		} else if (c0 == 0) {
			break;
		} else {
			/* Print unknown % sequence to draw attention. */
			prf_putc('%');
			prf_putc(c0);
		}
	}
}

static int
prf_emit(const char *subsys, const char *code, const char *fmt, va_list ap)
{
	int dolock;

	dolock = (pr.initialized != 0 && panicking == 0 && holding(&pr.lock) == 0);
	if (dolock)
		acquire(&pr.lock);

	if (subsys != NULL && subsys[0] != '\0') {
		prf_puts(subsys);
		if (code != NULL && code[0] != '\0') {
			prf_putc(':');
			prf_putc(' ');
			prf_puts(code);
			prf_putc(':');
		}
		prf_putc(' ');
	}

	vprf_unlocked(fmt, ap);

	if (dolock)
		release(&pr.lock);

	return (0);
}

/*
 * Format and write a message with an existing va_list.
 */
int
vprintf(const char *fmt, va_list ap)
{

	return (prf_emit(NULL, NULL, fmt, ap));
}

/*
 * Format and write a plain message to the kernel console and msgbuf.
 */
int
printf(const char *fmt, ...)
{
	va_list ap;
	int r;

	va_start(ap, fmt);
	r = prf_emit(NULL, NULL, fmt, ap);
	va_end(ap);
	return (r);
}

/*
 * Subsystem and status/error code dispatcher for kernel diagnostics.
 * Formats as "subsys: code: <message>" when both are provided.
 */
int
log(const char *subsys, const char *code, const char *fmt, ...)
{
	va_list ap;
	int r;

	va_start(ap, fmt);
	r = prf_emit(subsys, code, fmt, ap);
	va_end(ap);
	return (r);
}

/*
 * Halt the system after emitting a panic message.
 * Guards against recursive panics if a trap occurs while already panicking.
 */
void
panic(const char *s)
{

	if (__sync_lock_test_and_set(&panicking, 1) != 0) {
		for (;;)
			;
	}

	log("kern", "panic", "%s\n", s);
	panicked = 1;		/* freeze uart output from other harts */
	for (;;)
		;
}

/*
 * Initialize the console output lock and message buffer.
 */
void
prfinit(void)
{

	initlock(&pr.lock, "pr");
	pr.initialized = 1;
	kmsgbuf.msg_magic = MSG_MAGIC;
	kmsgbuf.msg_bufx = 0;
	kmsgbuf.msg_bufr = 0;
	kmsgbuf.msg_size = MSGBUFSIZE;
}
