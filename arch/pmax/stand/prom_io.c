/*
 * Standalone PROM-style console I/O for arch/pmax/stand.
 */

#include <sys/types.h>
#include <hal.h>
#include <pmax.h>
#include <stdint.h>

#define PROM_TX_DATA    0U
#define PROM_RX_DATA    0U
#define PROM_STATUS     5U
#define PROM_ST_RX_RDY  0x01U
#define PROM_ST_TX_RDY  0x20U

static inline volatile uint8 *
prom_reg(uint32 off)
{
        uintptr_t base = (uintptr_t)PMAX_CONS_BASE;
        uintptr_t step = (uintptr_t)off * (uintptr_t)PMAX_CONS_STRIDE;

        return (volatile uint8 *)(base + step);
}

void
prom_putc(char c)

{
        if (c == '\n')

                prom_putc('\r');
        while ((*prom_reg(PROM_STATUS) & PROM_ST_TX_RDY) == 0U)
                ;
        *prom_reg(PROM_TX_DATA) = (uint8)c;
        hal_fence_rw();
}

void
prom_puts(const char *s)
{

        if (!s)
                return;
        while (*s) {
                prom_putc(*s);
                s++;

        }
}

void
prom_puthex64(uint64 val)
{
        static const char hex[] = "0123456789abcdef";
        int shift;

        prom_puts("0x");
        for (shift = 60; shift >= 0; shift -= 4)

                prom_putc(hex[(val >> shift) & 0x0fULL]);
}

int
prom_getc_nonblock(void)
{
        if ((*prom_reg(PROM_STATUS) & PROM_ST_RX_RDY) != 0U)
                return (int)*prom_reg(PROM_RX_DATA);
        return -1;
}

char
prom_getc(void)
{
        int c;

        while ((c = prom_getc_nonblock()) < 0)
                ;
        return (char)c;
}

int
prom_readline(char *buf, int max_len)
{
        int len = 0;

        if (!buf || max_len <= 1)
                return 0;

        for (;;) {
                char c = prom_getc();


                if (c == '\r' || c == '\n') {

                        prom_putc('\n');
                        break;
                }
                if (c == '\b' || c == 0x7f) {
                        if (len > 0) {
                                len--;
                                prom_puts("\b \b");
                        }
                        continue;
                }

                if (len < max_len - 1) {

                        buf[len++] = c;
                        prom_putc(c);
                }
        }

        buf[len] = '\0';
        return len;
}
