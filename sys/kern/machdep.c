#include <sys/types.h>
#include <sys/param.h>
#include <sys/memlayout.h>
#include <sys/machdep.h>
#include <sys/defs.h>
#include <stdint.h>

void main(void);
extern volatile int hal_uart_ready;
extern void start_dump_hex(uint64 x);

__attribute__ ((aligned (16))) char stack0[4096 * NCPU];
